#include "FaceRecoBackend.h"

#include <QDateTime>

void FaceRecoBackend::Stream_FaceReco(ThreadCapture *cap) {
  if (!cap || !_provider) {
    spdlog::error("Backend::Stream_FaceReco: invalid capture or image provider");
    return;
  }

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

      updateFaceState(ModelRunner::SCRFD_get_face(frame));
      drawRecognitionOverlay(frame);

      cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

      QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
                 frame.step, QImage::Format_RGB888);

      _provider->updateImage(img.copy());
      emit frameReady();
    } else {
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
  }

  pool.destroy_pool();
  spdlog::info("Backend::Stream_FaceReco:the thread pool is destoryed");
}

void FaceRecoBackend::Stream_Normalcamera(ThreadCapture *cap) {
  if (!cap || !_provider) {
    spdlog::error(
        "Backend::Stream_Normalcamera: invalid capture or image provider");
    return;
  }

  cv::Mat frame;

  while (_isRunning && cap->_running) {
    cap->_cap.read(frame);
    if (frame.empty()) {
      continue;
    }

    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

    QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
               frame.step, QImage::Format_RGB888);

    _provider->updateImage(img.copy());
    emit cameraReady();
  }

  cap->stop();
}

void FaceRecoBackend::Upload_Face(int userId, const QString userName) {
  if (!_cap) {
    spdlog::error("Upload_Face failed: camera capture is null");
    return;
  }

  bool expected = false;
  if (!_UploadisBusy.compare_exchange_strong(expected, true)) {
    spdlog::warn("Upload already in progress, ignoring click.");
    return;
  }

  struct BusyGuard {
    std::atomic<bool> &busy;
    ~BusyGuard() { busy.store(false); }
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
    return;
  }

  if (faceinfo[0].score < 0.5) {
    spdlog::error("No face");
    spdlog::error("Upload failed");
    return;
  }

  std::string nameStr = userName.toStdString();
  FaceVector facevector =
      ModelRunner::ExtractUserFeature(img, userId, nameStr, faceinfo[0]);

  bool uploadSuccess = false;
  {
    std::lock_guard<std::mutex> lock(_uploaderMutex);
    _uploader.configure("localhost", 8000, "", false);
    uploadSuccess = _uploader.upload_single(facevector);
  }

  if (uploadSuccess) {
    spdlog::info("Upload success for User: {} (ID: {})", nameStr, userId);
  } else {
    spdlog::error("Upload failed for User: {}", nameStr);
  }
}

void FaceRecoBackend::Compare_Face() {
  if (!_cap) {
    spdlog::error("Compare_Face failed: camera capture is null");
    return;
  }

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
    {
      std::lock_guard<std::mutex> lock(_recognitionStateMutex);
      _compareState = CompareState::NoFace;
    }
    return;
  }

  FaceVector facevector =
      ModelRunner::ExtractUserFeature(img, 1, "qiuyv", faceinfo[0]);

  bool expected = false;
  if (!_UploadisBusy.compare_exchange_strong(expected, true)) {
    spdlog::warn("Compare already in progress, ignoring click.");
    return;
  }

  enqueueCompareTask(std::move(facevector.feature_vector),
                     QString::number(_cap->_camera.id),
                     QString::fromStdString(_cap->_camera.location));
}

void FaceRecoBackend::triggerCompareForCurrentMode() {
  if (_mode == StreamMode::CameraReco) {
    if (!_cap) {
      spdlog::error("Camera compare failed: camera capture is null");
      return;
    }

    std::vector<float> feature;
    if (!_cap->_feature_queue.try_pop(feature)) {
      spdlog::warn("Camera compare skipped: no feature available");
      return;
    }

    bool expected = false;
    if (!_UploadisBusy.compare_exchange_strong(expected, true)) {
      spdlog::warn("Compare already in progress, ignoring trigger.");
      return;
    }

    enqueueCompareTask(std::move(feature), QString::number(_cap->_camera.id),
                       QString::fromStdString(_cap->_camera.location));
    return;
  }

  if (_mode != StreamMode::VideoReco) {
    return;
  }

  if (!_video_cap) {
    spdlog::error("Video compare failed: video capture is null");
    return;
  }

  std::vector<float> feature;
  if (!_video_cap->_feature_queue.try_pop(feature)) {
    spdlog::warn("Video compare skipped: no feature available");
    return;
  }

  bool expected = false;
  if (!_UploadisBusy.compare_exchange_strong(expected, true)) {
    spdlog::warn("Compare already in progress, ignoring trigger.");
    return;
  }

  enqueueCompareTask(std::move(feature), _currentVideoId,
                     QStringLiteral("Local Video"));
}

void FaceRecoBackend::Video_Stream_FaceReco(VideoThreadCapture *video_cap) {
  if (!video_cap) {
    spdlog::error("Backend::Video_Stream_FaceReco: video capture is null");
    return;
  }

  std::function<void(VideoThreadCapture *)> frameinference =
      [](VideoThreadCapture *ptr) {
        while (ptr->_running) {
          if (!ptr->_running)
            break;

          ModelRunner::FrameInference_Video(ptr);
          std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        spdlog::info("Inference thread loop exited.");
      };

  std::function<void(VideoThreadCapture *)> featureinference =
      [this](VideoThreadCapture *ptr) {
        while (ptr->_running) {
          if (!ptr->_running)
            break;

          ModelRunner::FeatureInference_Video(ptr);
          std::this_thread::sleep_for(std::chrono::milliseconds(300));
        }
        spdlog::info("Feature inference thread loop exited.");
      };

  Thread_pool pool(video_cap);
  pool.creat_pool(video_cap, frameinference, featureinference);

  while (_isRunning && video_cap->_running) {
    cv::Mat frame;

    if (video_cap->_display_queue.try_pop(frame)) {
      if (frame.empty()) {
        spdlog::warn(
            "Caught an empty frame before cvtColor! Skipping display.");
        continue;
      }

      updateFaceState(ModelRunner::SCRFD_get_face(frame));
      drawRecognitionOverlay(frame);

      cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

      QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
                 frame.step, QImage::Format_RGB888);

      if (_provider != nullptr) {
        _provider->updateImage(img.copy());
        emit videoframeReady();
      } else {
        spdlog::error(
            "_provider is nullptr! The UI is not ready to receive images.");
      }
    } else {
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
  }

  pool.destroy_pool();
  spdlog::info("Backend::Stream_FaceReco:the thread pool is destoryed");

  video_cap->stop();
  spdlog::info("Backend::Stream_Video:the video capture is stopped");
}

void FaceRecoBackend::processRecognitionResult(int userId, std::string userName,
                                               double confidence,
                                               const QString &sourceId,
                                               const QString &sourceLocation) {
  (void)userId;

  QString currentTime =
      QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

  QString camId =
      _cap ? QString::number(this->_cap->_camera.id) : QString();
  QString loc =
      _cap ? QString::fromStdString(this->_cap->_camera.location) : QString();
  QString name = QString::fromStdString(userName);

  if (!sourceId.isEmpty()) {
    camId = sourceId;
  }
  if (!sourceLocation.isEmpty()) {
    loc = sourceLocation;
  }

  QString status = (confidence > 0.8) ? "Access Granted" : "Access Denied";
  QString score = QString::number(confidence * 100, 'f', 2) + "%";

  RecognitionHistoryRecord record{
      currentTime.toStdString(), camId.toStdString(), loc.toStdString(),
      name.toStdString(),       status.toStdString(), score.toStdString()};
  appendHistoryRecord(record);

  emit faceRecognized(currentTime, camId, loc, name, status, score);
}

void FaceRecoBackend::applyCompareResult(Userresult result,
                                         const QString &sourceId,
                                         const QString &sourceLocation) {
  _user = std::move(result);
  emit userChanged();

  const bool matched = _user._id > 0;
  processRecognitionResult(_user._id, _user._name, matched ? 1.0 : 0.0,
                           sourceId, sourceLocation);
}
