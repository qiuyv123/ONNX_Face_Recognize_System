#include "FaceRecoBackend.h"

void FaceRecoBackend::Camera_with_SCRFD() {

  // 尝试索引 0 (如果你是笔记本)
  cv::VideoCapture cap(1);
  cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
  cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);

  if (!cap.isOpened()) {
    qDebug() << "摄像头打开失败！";
    return;
  }

  cv::Mat frame;
  while (true) {
    // A. 读取一帧
    cap >> frame;

    if (frame.empty()) {
      spdlog::warn("⚠️ Frame is empty. Skipping...");
      continue;
    }

    // B. SCRFD 推理 (核心逻辑)
    // 这一步是同步阻塞的，必须等结果出来才会往下走
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<SCRFD::FaceInfo> faces = ModelRunner::SCRFD_get_face(frame);

    auto end = std::chrono::high_resolution_clock::now();
    double latency =
        std::chrono::duration<double, std::milli>(end - start).count();

    // C. 绘制结果
    for (const auto &face : faces) {
      // 1. 画框 (绿色)
      cv::rectangle(frame, face.rect, cv::Scalar(0, 255, 0), 2);

      // 2. 画置信度 (红色文字)
      std::string score_text = cv::format("%.2f", face.score);
      cv::putText(frame, score_text, cv::Point(face.rect.x, face.rect.y - 5),
                  cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 2);
    }

    // D. 显示性能信息
    std::string debug_info =
        cv::format("FPS: %.1f | Faces: %d | Latency: %.1f ms",
                   1000.0 / (latency + 1e-5), // 粗略估算FPS
                   (int)faces.size(), latency);
    cv::putText(frame, debug_info, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX,
                0.7, cv::Scalar(255, 255, 0), 2);

    // --- 转换颜色 (OpenCV BGR -> Qt RGB) ---
    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

    // --- 构造 QImage ---
    QImage img((const unsigned char *)frame.data, frame.cols, frame.rows,
               frame.step, QImage::Format_RGB888);

    // --- 更新图片 ---
    m_provider->updateImage(img.copy());

    // 打印一下，证明还在跑 (每30帧打一次，防止刷屏)
    static int count = 0;
    if (count++ % 30 == 0)
      qDebug() << "正在发送第" << count << "帧...";

    std::this_thread::sleep_for(std::chrono::milliseconds(30));
  }
  qDebug() << "循环结束，释放摄像头";
  cap.release();
}