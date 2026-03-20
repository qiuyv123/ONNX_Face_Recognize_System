#pragma once
#include "FaceUploader.h"
#include "Inference.h"
#include "VideoStreamCreater.h"

#include <QImage>              // 解决 "QImage" 相关报错
#include <QObject>             // 解决 "QObject: 未定义基类"
#include <QQuickImageProvider> // 解决 "QQuickImageProvider: 未定义基类"
#include <QSize>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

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

  Q_PROPERTY(QVariantList cameraList READ cameraList NOTIFY cameraListChanged)
  Q_PROPERTY(QString currentCameraId READ currentCameraId NOTIFY
                 currentCameraIdChanged)

  Q_PROPERTY(QVariantList videoList READ videoList NOTIFY videoListChanged)
  Q_PROPERTY(
      QString currentVideoId READ currentVideoId NOTIFY currentVideoIdChanged)
signals:
  void frameReady(); // 跑推理模型相机信号
  void cameraReady();
  void camerastop();
  void videoframeReady();

  void userChanged();

  void cameraListChanged();
  void currentCameraIdChanged();
  void videoListChanged();
  void currentVideoIdChanged();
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
      std::vector<std::shared_ptr<VideoThreadCapture>> video_thread_list,
      QObject *parent = nullptr)
      : QObject(parent), _provider(provider),
        _thread_list(std::move(thread_list)),
        _video_thread_list(std::move(video_thread_list)) {
    ModelRunner::Init();

    // 1. 专门为【相机】打包列表
    for (size_t i = 0; i < _thread_list.size(); ++i) {
      if (_thread_list[i]) {
        QVariantMap map;
        map["id"] = QString::number(_thread_list[i]->_camera.id);
        map["name"] = QString::fromStdString(_thread_list[i]->_camera.name);
        map["location"] = "USB Camera";
        map["active"] = true;
        _cameraList.append(map);
      }
    }
    if (!_cameraList.isEmpty()) {
      _currentCameraId = _cameraList.first().toMap()["id"].toString();
    }

    // 2. 专门为【本地视频】打包列表
    for (size_t i = 0; i < _video_thread_list.size(); ++i) {
      if (_video_thread_list[i]) {
        QVariantMap map;
        map["id"] = QString::number(i); // 直接用数组索引作为 ID
        map["name"] = QString::fromStdString(_video_thread_list[i]->video_name);
        map["location"] = "Local Video";
        map["active"] = true;
        _videoList.append(map);
      }
    }
    if (!_videoList.isEmpty()) {
      _currentVideoId = _videoList.first().toMap()["id"].toString();
    }

    spdlog::info("This camera thread name is  {} ",
                 _thread_list[0]->_camera.name);

    spdlog::info("This Video thread name is  {} ",
                 _video_thread_list[0]->video_name);

    if (!_thread_list.empty() && _thread_list[0]) {
      _cap = _thread_list[0].get();
    } else {
      _cap = nullptr;
      spdlog::warn("FaceRecoBackend initialized with empty thread list!");
    }

    if (!_video_thread_list.empty() && _video_thread_list[0]) {
      _video_cap = _video_thread_list[0].get();
    } else {
      _video_cap = nullptr;
      spdlog::warn("FaceRecoBackend initialized with empty video thread list!");
    }
  }

  void stopAllStreams() {
    if (!_isRunning) {
      return;
    }

    _isRunning = false;

    if (_FacerecoThread.joinable() || _CameraThread.joinable()) {
      if (_cap) {
        _cap->stop();
      }
    }

    if (_VideorecoThread.joinable()) {
      if (_video_cap) {
        _video_cap->stop();
      }
    }
    // 安全回收所有线程
    if (_FacerecoThread.joinable()) {
      _FacerecoThread.join();
    }
    if (_CameraThread.joinable()) {
      _CameraThread.join();
    }
    if (_VideorecoThread.joinable()) {
      _VideorecoThread.join();
    }
  }

  void pushStopImage() {
    QString stopImgPath =
        "D:/A_Qtprogram/Face_reco/common/pictures/Camera_Stop.png";
    QImage stopImg(stopImgPath);
    if (!stopImg.isNull()) {
      stopImg = stopImg.convertToFormat(QImage::Format_RGB888);
      if (_provider) {
        _provider->updateImage(stopImg);
        emit videoframeReady(); // 统一发一个信号让界面刷新即可
      }
      spdlog::info("已向前端推送 Camera_Stop 占位图");
    } else {
      spdlog::error("占位图片加载失败: {}", stopImgPath.toStdString());
    }
  }

  Q_INVOKABLE void startVideo() {
    if (_video_thread_list.empty() || !_video_thread_list[0]) {
      spdlog::error("视频流列表为空，无法启动！");
      return;
    }

    stopAllStreams();

    std::string video_path = _video_thread_list[0]->_video_road;

    _video_thread_list[0] = std::make_shared<VideoThreadCapture>(video_path);

    // 获取新的干净指针
    _video_cap = _video_thread_list[0].get();

    // 重新启动
    _video_cap->start();
    _isRunning = true;
    _VideorecoThread =
        std::thread(&FaceRecoBackend::Video_Stream_FaceReco, this, _video_cap);
  }

  Q_INVOKABLE void stopVideo() {
    stopAllStreams();
    pushStopImage();
  }

  Q_INVOKABLE void startnormalCamera() {
    if (!_cap) {
      spdlog::error("相机对象为空，无法启动！");
      return;
    }

    stopAllStreams();

    _cap->start();
    _isRunning = true;
    _CameraThread =
        std::thread(&FaceRecoBackend::Stream_Normalcamera, this, _cap);
  }

  Q_INVOKABLE void stopCamera() {
    stopAllStreams();
    pushStopImage();
  }

  Q_INVOKABLE void startCamera() {
    if (!_cap) {
      spdlog::error("相机对象为空，无法启动！");
      return;
    }

    stopAllStreams();

    _cap->start();
    _isRunning = true;
    _FacerecoThread =
        std::thread(&FaceRecoBackend::Stream_FaceReco, this, _cap);
  }

  Q_INVOKABLE void stopReco() {
    stopAllStreams();
    pushStopImage();
  }

  Q_INVOKABLE void Uploadface(int userId, QString userName) {
    std::thread(&FaceRecoBackend::Upload_Face, this, userId, userName).detach();
  }

  Q_INVOKABLE void Compareface() {
    std::thread(&FaceRecoBackend::Compare_Face, this).detach();
  }

  QVariantList cameraList() const { return _cameraList; }
  QString currentCameraId() const { return _currentCameraId; }
  QVariantList videoList() const { return _videoList; }
  QString currentVideoId() const { return _currentVideoId; }

  // 【相机专属】切换逻辑
  Q_INVOKABLE void switchCamera(QString id) {
    if (_currentCameraId == id)
      return;
    stopAllStreams();
    pushStopImage();

    _currentCameraId = id;
    emit currentCameraIdChanged();

    int camId = id.toInt();
    for (auto &cap : _thread_list) {
      if (cap && cap->_camera.id == camId) {
        _cap = cap.get();
        spdlog::info("切换到摄像头 ID: {}", camId);
        return;
      }
    }
  }

  // 【视频专属】切换逻辑
  Q_INVOKABLE void switchVideo(QString id) {
    if (_currentVideoId == id)
      return;
    stopAllStreams();
    pushStopImage();

    _currentVideoId = id;
    emit currentVideoIdChanged();

    int vidId = id.toInt();
    if (vidId >= 0 && vidId < _video_thread_list.size()) {
      _video_cap = _video_thread_list[vidId].get();
      spdlog::info("切换到本地视频 Index: {}", vidId);
    }
  }

  int userId() const { return _user._id; }
  QString userName() const { return QString::fromStdString(_user._name); }

  void processRecognitionResult(int userId, std::string userName,
                                double confidence);

  void Compare_Face();
  void Upload_Face(int userId, const QString userName);

  void Stream_FaceReco(ThreadCapture *cap);

  void Stream_Normalcamera(ThreadCapture *cap);

  void Video_Stream_FaceReco(VideoThreadCapture *video_cap);

private:
  QVariantList _cameraList;
  QString _currentCameraId;

  QVariantList _videoList;
  QString _currentVideoId;

  bool _isVideoMode = false;

  int _index = 0;

  FaceUploader _uploader;
  std::vector<QCamera> Qcameralist;

  Userresult _user;

  std::atomic<bool> _UploadisBusy{false};

  std::vector<std::unique_ptr<ThreadCapture>> _thread_list;
  std::vector<std::shared_ptr<VideoThreadCapture>> _video_thread_list;

  ThreadCapture *_cap = nullptr;
  VideoThreadCapture *_video_cap = nullptr;

  LiveImageProvider *_provider;

  std::thread _VideorecoThread;

  std::thread _FacerecoThread;
  std::thread _CameraThread;
  std::thread _FeatureThread;

  std::atomic<bool> _isRunning{false};
};

class FaceRecoParser : public QObject {
  Q_OBJECT
};