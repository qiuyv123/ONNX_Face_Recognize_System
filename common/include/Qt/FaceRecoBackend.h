#pragma once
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

signals:
  void frameReady();  // 跑推理模型相机信号
  void cameraReady(); // 普通相机信号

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

    if (!_thread_list.empty() && _thread_list[0]) {
      _cap = _thread_list[0].get();
    } else {
      _cap = nullptr;
      spdlog::warn("FaceRecoBackend initialized with empty thread list!");
    }
  }

  Q_INVOKABLE void startCamera() {
    if (_isRunning)
      return;
    _isRunning = true;
    _FacerecoThread =
        std::thread(&FaceRecoBackend::Stream_FaceReco, this, _cap);
  }

  Q_INVOKABLE void stopRecognition() {
    _isRunning = false;
    if (_FacerecoThread.joinable()) {
      _FacerecoThread.join();
    }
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

  void Stream_FaceReco(ThreadCapture *cap);
  void Stream_Normalcamera();

private:
  int _index = 0;

  std::vector<QCamera> Qcameralist;

  std::vector<std::unique_ptr<ThreadCapture>> _thread_list;
  ThreadCapture *_cap = nullptr;
  LiveImageProvider *_provider;
  std::thread _FacerecoThread;
  std::atomic<bool> _isRunning{false};
};
