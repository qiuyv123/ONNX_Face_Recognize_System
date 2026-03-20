#include "FaceRecoBackend.h"

void FaceRecoBackend::Stream_FaceReco(ThreadCapture *cap) {

  std::this_thread::sleep_for(std::chrono::milliseconds(1000));

  std::function<void(ThreadCapture *)> frameinference = [](ThreadCapture *ptr) {
    while (ptr->_running) {

      if (!ptr->_running)
        break;

      ModelRunner::FrameInference(ptr);
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    spdlog::info("FrameInference thread loop exited.");
  };

  std::function<void(ThreadCapture *)> featureinference =
      [this](ThreadCapture *ptr) {
        while (ptr->_running) {

          if (!ptr->_running)
            break;

          ModelRunner::FeatureInference(ptr);
          std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        spdlog::info("FeatureInference thread loop exited.");
      };

  Thread_pool pool(cap);
  pool.creat_pool(cap, frameinference, featureinference);

  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  while (_isRunning && cap->_running) {
    cv::Mat frame;

    if (cap->_display_queue.try_pop(frame)) {
      if (frame.empty()) {
        spdlog::warn(
            "Caught an empty frame before cvtColor! Skipping display.");
        continue;
      }

      cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

      // --- 构造 QImage ---
      QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
                 frame.step, QImage::Format_RGB888);

      _provider->updateImage(img.copy());

      emit frameReady();
    } else {
      // 如果队列空了，稍微睡一下，防止 CPU 100% 占用
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
  }
  pool.destroy_pool();
  spdlog::info("Backend::Stream_FaceReco:the thread pool is destoryed");
}

void FaceRecoBackend::Stream_Normalcamera(ThreadCapture *cap) {
  cv::Mat frame;

  while (_isRunning && cap->_running) {
    cap->_cap.read(frame);

    if (frame.empty()) {
      continue;
    }

    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

    // --- 构造 QImage ---
    QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
               frame.step, QImage::Format_RGB888);

    _provider->updateImage(img.copy());

    emit cameraReady();
  }
  cap->stop();
}

void FaceRecoBackend::Upload_Face(int userId, const QString userName) {

  bool expected = false;
  if (!_UploadisBusy.compare_exchange_strong(expected, true)) {
    spdlog::warn("Upload already in progress, ignoring click.");
    return;
  }

  struct BusyGuard {
    std::atomic<bool> &busy;
    ~BusyGuard() { busy.store(false); } // 析构函数中自动恢复为 false
  } guard{_UploadisBusy};
  cv::Mat img;

  if (!_cap->_cap.grab()) {
    spdlog::error("Failed to grab frame");
    return;
  }

  _cap->_cap.retrieve(img);

  if (img.empty()) {
    spdlog::error("Retrieved image is empty");
    return;
  }

  std::vector<SCRFD::FaceInfo> faceinfo = ModelRunner::SCRFD_get_face(img);

  if (faceinfo.empty()) {
    spdlog::error("No face detected in the image.");
    return; // 提前退出，避免后续访问 [0]
  }

  if (faceinfo[0].score < 0.5) {
    spdlog::error("No face");
    spdlog::error("Upload failed");
  } else {
    std::string nameStr = userName.toStdString();
    FaceVector facevector =
        ModelRunner::ExtractUserFeature(img, userId, nameStr, faceinfo[0]);

    _uploader.configure("localhost", 8000, "", false);

    if (_uploader.upload_single(facevector)) {
      spdlog::info("Upload success for User: {} (ID: {})", nameStr, userId);
    } else {
      spdlog::error("Upload failed for User: {}", nameStr);
    }
  }
}

void FaceRecoBackend::Compare_Face() {

  bool expected = false;
  if (!_UploadisBusy.compare_exchange_strong(expected, true)) {
    spdlog::warn("Upload already in progress, ignoring click.");
    return;
  }

  struct BusyGuard {
    std::atomic<bool> &busy;
    ~BusyGuard() { busy.store(false); } // 析构函数中自动恢复为 false
  } guard{_UploadisBusy};
  cv::Mat img;

  if (!_cap->_cap.grab()) {
    spdlog::error("Failed to grab frame");
    return;
  }

  _cap->_cap.retrieve(img);

  if (img.empty()) {
    spdlog::error("Retrieved image is empty");
    return;
  }

  std::vector<SCRFD::FaceInfo> faceinfo = ModelRunner::SCRFD_get_face(img);

  if (faceinfo.empty()) {
    spdlog::error("No face detected in the image.");
    return; // 提前退出，避免后续访问 [0]
  }

  FaceVector facevector =
      ModelRunner::ExtractUserFeature(img, 1, "qiuyv", faceinfo[0]);

  _uploader.configure("localhost", 8000, "", false);
  _user = _uploader.accept_client_result(facevector);
  emit userChanged();
}

void FaceRecoBackend::Video_Stream_FaceReco(VideoThreadCapture *video_cap) {

  std::function<void(VideoThreadCapture *)> frameinference =
      [](VideoThreadCapture *ptr) {
        while (ptr->_running) {
          if (!ptr->_running)
            break;

          ModelRunner::FrameInference_Video(ptr);
          // 恢复这个 5ms！它其实是你整个视频流的“节拍器”
          std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        spdlog::info("Inference thread loop exited.");
      };

  std::function<void(VideoThreadCapture *)> featureinference =
      [](VideoThreadCapture *ptr) {
        while (ptr->_running) {
          if (!ptr->_running)
            break;

          ModelRunner::FeatureInference_Video(ptr);
          // 如果这里是为了降低特征提取频率（比如每秒提取 3 次），保留 300ms
          // 是可以的
          std::this_thread::sleep_for(std::chrono::milliseconds(300));
        }
        spdlog::info("Feature inference thread loop exited.");
      };

  Thread_pool pool(video_cap);
  pool.creat_pool(video_cap, frameinference, featureinference);

  cv::Mat output;
  bool window_created = false;

  while (_isRunning && video_cap->_running) {
    cv::Mat frame;

    if (video_cap->_display_queue.try_pop(frame)) {
      if (frame.empty()) {
        spdlog::warn(
            "Caught an empty frame before cvtColor! Skipping display.");
        continue;
      }

      cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

      // --- 构造 QImage ---
      QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
                 frame.step, QImage::Format_RGB888);

      if (_provider != nullptr) {
        _provider->updateImage(img.copy());
        emit videoframeReady();
      } else {
        // 打印警告并跳过，绝不崩溃！
        spdlog::error(
            "⚠️ _provider is nullptr! The UI is not ready to receive images.");
        // std::this_thread::sleep_for(std::chrono::milliseconds(100)); //
        // 可以稍微睡一下等 UI 准备好
      }
    } else {
      // 如果队列空了，稍微睡一下，防止 CPU 100% 占用
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
  }
  pool.destroy_pool();
  spdlog::info("Backend::Stream_FaceReco:the thread pool is destoryed");

  video_cap->stop();
  pool.destroy_pool();
  spdlog::info("Backend::Stream_Video:the thread pool is destoryed");
}

void FaceRecoBackend::processRecognitionResult(int userId, std::string userName,
                                               double confidence) {
  QString currentTime =
      QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

  // 2. 准备其他数据
  QString camId = QString::number(this->_cap->_camera.id); // 转换相机 ID
  QString loc = QString::fromStdString(this->_cap->_camera.location);
  QString name = QString::fromStdString(userName);

  QString status = (confidence > 0.8) ? "Access Granted" : "Access Denied";

  QString score = QString::number(confidence * 100, 'f', 2) + "%";
}