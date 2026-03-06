#include "FaceRecoBackend.h"

void FaceRecoBackend::Stream_FaceReco(ThreadCapture *cap) {

  ModelRunner::Init();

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
      [](ThreadCapture *ptr) {
        while (ptr->_running) {

          if (!ptr->_running)
            break;

          ModelRunner::FeatureInference(ptr);
          std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        spdlog::info("FeatureInference thread loop exited.");
      };

  std::unique_ptr<ThreadCapture> smart_cap(cap);
  Thread_pool pool(smart_cap);
  pool.creat_pool(smart_cap, frameinference, featureinference);

  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  while (_isRunning && cap->_running) {
    cv::Mat frame;

    // 尝试获取图像，拿不到就等下一波，不要死锁
    if (cap->_display_queue.try_pop(frame)) {
      if (frame.empty()) {
        spdlog::warn("拿到空帧，跳过...");
        continue;
      }

      cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

      // --- 构造 QImage ---
      QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
                 frame.step, QImage::Format_RGB888);

      _provider->updateImage(img.copy());

      emit frameReady();

      static int count = 0;
      if (count++ % 30 == 0) {
        qDebug() << "正在发送第" << count << "帧...";
      }
    } else {
      // 如果队列空了，稍微睡一下，防止 CPU 100% 占用
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
  }

  qDebug() << "循环结束，释放摄像头";
}

void FaceRecoBackend::Stream_Normalcamera() {}
