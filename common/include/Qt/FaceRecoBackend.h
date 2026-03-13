#pragma once
#include "FaceUploader.h"
#include "Inference.h"
#include "VideoStreamCreater.h"
// --- 必须包含的基础 Qt 头文件 ---
#include <QImage>              // 解决 "QImage" 相关报错
#include <QObject>             // 解决 "QObject: 未定义基类"
#include <QQuickImageProvider> // 解决 "QQuickImageProvider: 未定义基类"
#include <QSize>
#include <QString>

// --- 其他标准库 ---
#include <atomic>
#include <mutex>
#include <opencv2/opencv.hpp>
#include <thread>

// --- 定义 Image Provider ---
class LiveImageProvider : public QQuickImageProvider {

public:
  LiveImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

  // 重写 requestImage：QML 引擎会自动调用这个
  QImage requestImage(const QString &id, QSize *size,
                      const QSize &requestedSize) override {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_currentImage;
  }

  void updateImage(const QImage &image) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_currentImage = image;
  }

private:
  QImage m_currentImage;
  std::mutex m_mutex;
};

// --- 定义 Backend ---
class FaceRecoBackend : public QObject {
  Q_OBJECT
  Q_PROPERTY(int userId READ userId NOTIFY userChanged)
  Q_PROPERTY(QString userName READ userName NOTIFY userChanged)

signals:
  void frameReady(); // 跑推理模型相机信号
  void cameraReady();
  void camerastop();
  void userChanged();
  // 必须加上这个宏，才能使用信号槽
public:
  struct QCamera {

    QCamera(int id, std::string name, std::string location, bool status)
        : _id(id), _name(QString::fromStdString(name)),
          _location(QString::fromStdString(location)), _status(status) {}
    int _id = 0;
    QString _name = "init";
    QString _location = "init";
    bool _status = false;
  };

  explicit FaceRecoBackend(
      LiveImageProvider *provider,
      std::vector<std::unique_ptr<ThreadCapture>> thread_list,
      QObject *parent = nullptr)
      : QObject(parent), _provider(provider),
        _thread_list(std::move(thread_list)) {
    ModelRunner::Init();

    if (!_thread_list.empty() && _thread_list[0]) {
      _cap = _thread_list[0].get();
    } else {
      _cap = nullptr;
      spdlog::warn("FaceRecoBackend initialized with empty thread list!");
    }
  }

  Q_INVOKABLE void startCamera() {
    if (_isRunning) {
      stopCamera();
      stopReco();
    }
    _cap->start();
    _isRunning = true;
    _FacerecoThread =
        std::thread(&FaceRecoBackend::Stream_FaceReco, this, _cap);
  }

  Q_INVOKABLE void startnormalCamera() {
    if (_isRunning) {
      stopCamera();
      stopReco();
    }
    _cap->start();
    _isRunning = true;
    _CameraThread =
        std::thread(&FaceRecoBackend::Stream_Normalcamera, this, _cap);
  }

  Q_INVOKABLE void stopReco() {
    _isRunning = false;
    _cap->stop();
    if (_FacerecoThread.joinable()) {
      _FacerecoThread.join();
    }

    QString stopImgPath =
        "D:/A_Qtprogram/Face_reco/common/pictures/Camera_Stop.png";
    QImage stopImg(stopImgPath);

    if (!stopImg.isNull()) {
      // 3. 为了确保 ImageProvider 不崩，最好把它转换成和你相机流一致的格式
      // (RGB888)
      stopImg = stopImg.convertToFormat(QImage::Format_RGB888);

      // 4. 把占位图推给前端并触发刷新信号
      _provider->updateImage(stopImg);
      emit frameReady();
      spdlog::info("已向前端推送 Camera_Stop 占位图");
    } else {
      spdlog::error("占位图片加载失败，请检查路径: {}",
                    stopImgPath.toStdString());
    }
  }

  Q_INVOKABLE void stopCamera() {
    _isRunning = false;
    _cap->stop();
    if (_CameraThread.joinable()) {
      _CameraThread.join();
    }

    QString stopImgPath =
        "D:/A_Qtprogram/Face_reco/common/pictures/Camera_Stop.png";
    QImage stopImg(stopImgPath);

    if (!stopImg.isNull()) {
      // 3. 为了确保 ImageProvider 不崩，最好把它转换成和你相机流一致的格式
      // (RGB888)
      stopImg = stopImg.convertToFormat(QImage::Format_RGB888);

      // 4. 把占位图推给前端并触发刷新信号
      _provider->updateImage(stopImg);
      emit cameraReady();
      spdlog::info("已向前端推送 Camera_Stop 占位图");
    } else {
      spdlog::error("占位图片加载失败，请检查路径: {}",
                    stopImgPath.toStdString());
    }
  }

  Q_INVOKABLE void Uploadface(int userId, QString userName) {
    std::thread(&FaceRecoBackend::Upload_Face, this, userId, userName).detach();
  }

  Q_INVOKABLE void Compareface() {
    std::thread(&FaceRecoBackend::Compare_Face, this).detach();
  }

  Q_INVOKABLE void Load_CameraList(std::vector<Camera> cameralist) {
    for (auto singlecamera : cameralist) {
      Qcameralist.emplace_back(QCamera(singlecamera.id, singlecamera.name,
                                       singlecamera.location,
                                       singlecamera.status));
    }
  }

  Q_INVOKABLE void SwtichCamera(int id) {
    for (size_t i = 0; i < _thread_list.size(); i++) {
      if (_thread_list[i] && id == _thread_list[i]->_camera.id) {
        spdlog::info("FaceRecoBackend: switch camera {}", id);
        _cap = _thread_list[i].get();
        _index = i;
        return;
      }
    }
    spdlog::warn("FaceRecoBackend: The camera is not existed! {}", id);
  }

  int userId() const { return _user._id; }
  QString userName() const { return QString::fromStdString(_user._name); }

  void processRecognitionResult(int userId, std::string userName,
                                double confidence);
  void Compare_Face();
  void Upload_Face(int userId, const QString userName);
  void Stream_FaceReco(ThreadCapture *cap);
  void Stream_Normalcamera(ThreadCapture *cap);

private:
  int _index = 0;

  FaceUploader _uploader;
  std::vector<QCamera> Qcameralist;

  Userresult _user;

  std::atomic<bool> _UploadisBusy{false};
  std::vector<std::unique_ptr<ThreadCapture>> _thread_list;
  ThreadCapture *_cap = nullptr;
  LiveImageProvider *_provider;
  std::thread _FacerecoThread;
  std::thread _CameraThread;
  std::thread _FeatureThread;
  std::atomic<bool> _isRunning{false};
};

class FaceRecoParser : public QObject {
  Q_OBJECT
};