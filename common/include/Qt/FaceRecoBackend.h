#pragma once
#include "Inference.h"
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
  // 构造函数：告诉 Qt 我们提供的是 Image 类型
  LiveImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

  // 重写 requestImage：QML 引擎会自动调用这个
  QImage requestImage(const QString &id, QSize *size,
                      const QSize &requestedSize) override {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_currentImage;
  }

  // 自定义函数：供 Backend 线程更新图片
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

Q_OBJECT // 必须加上这个宏，才能使用信号槽
    public : explicit FaceRecoBackend(LiveImageProvider *provider,
                                      QObject *parent = nullptr)
    : QObject(parent), m_provider(provider) {}

  Q_INVOKABLE void startCamera() {
    if (m_isRunning)
      return;
    m_isRunning = true;
    m_workerThread = std::thread(&FaceRecoBackend::Camera_with_SCRFD, this);
  }

  Q_INVOKABLE void stopRecognition() {
    m_isRunning = false;
    if (m_workerThread.joinable()) {
      m_workerThread.join();
    }
  }

  void Camera_with_SCRFD();

private:
  LiveImageProvider *m_provider;
  std::thread m_workerThread;
  std::atomic<bool> m_isRunning{false};
};
