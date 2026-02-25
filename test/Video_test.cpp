
#include "Camera.h"
#include "Config_Loader.h"
#include "Inference.h"
#include "VideoStreamCreater.h"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/opencv.hpp"
#include "gtest/gtest.h"

TEST(VideoTest, Video_read_test) {
  Camera test_camera(1, "philips", "local", "left_below", true);

  cv::VideoCapture stream;
  stream.open(test_camera.id);

  ASSERT_TRUE(stream.isOpened()) << "无法打开摄像头: " << test_camera.id;

  cv::Mat frame;
  cv::namedWindow("Camera result", cv::WINDOW_AUTOSIZE);

  while (true) {

    bool is_success = stream.read(frame);
    if (!is_success || frame.empty()) {
      std::cout << "视频流中断或结束" << std::endl;
      break;
    }
    cv::imshow("Camera result", frame);
    if (cv::waitKey(30) >= 0) {
      break;
    }
  }
  // 销毁窗口
  cv::destroyWindow("Camera result");
}

TEST(VideoTest, SCRFD_Video_test) {
  // --- 1. 准备阶段 ---
  Camera test_camera(1, "philips", "local", "left_below", true);
  std::vector<Camera> test_list;
  test_list.emplace_back(test_camera);

  // 准备一个线程安全的队列，专门把推理结果传给主线程显示
  QueueWithLock<InferenceResult> ui_display_queue(10);

  // 创建采集线程和线程池
  std::vector<std::unique_ptr<ThreadCapture>> thread_list =
      VideoStreamCreater::capture_create(test_list);
  Thread_pool threads(thread_list);

  // --- 2. 定义推理逻辑 (子线程：只计算，不显示) ---
  auto inference = [&](ThreadCapture *cap) {
    cv::Mat current_frame;
    InferenceResult result;

    // 【核心修正】循环从队列取图，只要队列有图，这里就会一直运行
    while (cap->_frame_queue.try_pop(current_frame)) {

      // 此时 current_frame 是独占的副本，放心用

      // A. 活体检测
      bool is_real = ModelRunner::liveness_detect(current_frame);
      if (!is_real)
        spdlog::warn("Fake face detected on Cam {}!", cap->id);

      // B. 人脸检测
      std::vector<SCRFD::FaceInfo> faces =
          ModelRunner::SCRFD_get_face(current_frame);

      // C. 画框 (安全保护：只有非空才画)
      if (!faces.empty()) {
        // 使用 faces[0] 前必须确保 size > 0，否则直接崩
        cv::rectangle(current_frame, faces[0].rect, cv::Scalar(0, 255, 0), 2);
      }

      // D. 打包发货给主线程
      result.image = current_frame;
      result.id = cap->id;
      ui_display_queue.push(result);
    }
  };

  // --- 3. 启动引擎 ---
  spdlog::info("Starting threads...");
  threads.creat_pool(thread_list, inference);

  // --- 4. 主线程循环 (UI 显示保活) ---
  spdlog::info("Waiting for frames...");
  InferenceResult res;

  while (true) {
    // 尝试从 UI 队列取图
    if (ui_display_queue.try_pop(res)) {
      // 收到图了！在这里显示绝对没问题
      std::string win_name = "Camera_" + std::to_string(res.id);
      cv::imshow(win_name, res.image);

      // 按 ESC 退出整个测试
      if (cv::waitKey(1) == 27) {
        break;
      }
    } else {
      // 队列空了就休息 1 毫秒，避免 CPU 100%
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  }

  cv::destroyAllWindows();
}

TEST(ThreadTest, VIdeostream) {
  Camera test_camera(1, "philips", "local", "left_below", true);
  std::vector<std::unique_ptr<ThreadCapture>> thread_list;
  thread_list.emplace_back(std::make_unique<ThreadCapture>(test_camera));

  ThreadCapture *raw_ptr = thread_list[0].get();
  thread_list[0]->start();

  cv::Mat output;
  bool window_created = false;

  while (1) {
    // 尝试从队列中获取帧
    if (thread_list[0]->_frame_queue.try_pop(output)) {
      // 只有在成功获取到帧时才显示
      if (!window_created) {
        cv::namedWindow("Test Window", cv::WINDOW_AUTOSIZE);
        window_created = true;
      }
      cv::imshow("Test Window", output);
    }

    // 【关键点】waitKey(1) 用于刷新 OpenCV 窗口并处理事件
    // 如果按下 ESC (ASCII 27)，退出循环
    if (cv::waitKey(1) == 27) {
      break;
    }
  }

  // 清理
  thread_list[0]->stop();
  thread_list.clear();
}

TEST(ThreadTest, Run_Inference) {

  Camera test_camera(1, "philips", "local", "left_below", true);
  std::vector<std::unique_ptr<ThreadCapture>> thread_list;
  thread_list.emplace_back(std::make_unique<ThreadCapture>(test_camera));

  ThreadCapture *raw_ptr = thread_list[0].get();
  thread_list[0]->start();

  std::this_thread::sleep_for(std::chrono::milliseconds(1000));

  std::function<void(ThreadCapture *)> inference = [](ThreadCapture *ptr) {
    while (1) {
      spdlog::info("Start Inference");
      ModelRunner::StartInference(ptr);
    }
  };

  Thread_pool pool(thread_list);
  pool.creat_pool(thread_list, inference);

  cv::Mat output;
  bool window_created = false;
  while (1) {
    if (thread_list[0]->_frame_queue.try_pop(output)) {
      // 只有在成功获取到帧时才显示
      if (!window_created) {
        cv::namedWindow("Test Window", cv::WINDOW_AUTOSIZE);
        window_created = true;
      }
      cv::imshow("Test Window", output);
    }

    // 【关键点】waitKey(1) 用于刷新 OpenCV 窗口并处理事件
    // 如果按下 ESC (ASCII 27)，退出循环
    if (cv::waitKey(1) == 27) {
      break;
    }
  }
  thread_list[0]->stop();
  thread_list.clear();
}

TEST(Thread, S_video_read) {
  Camera test_camera(1, "philips", "local", "left_below", true);
  ThreadCapture thread(test_camera);
  thread.start();

  spdlog::info("Press 'q' to quit");

  while (true) {
    cv::Mat frame;

    // 阻塞等待新帧
    if (!thread._frame_queue.try_pop(frame)) {
      spdlog::error("Failed to fetch frame");
      break;
    }

    if (frame.empty()) {
      continue;
    }

    cv::imshow("Camera " + std::to_string(test_camera.id), frame);

    int key = cv::waitKey(1); // 等待 1ms
    if (key == 'q' || key == 'Q' || key == 27) {
      break;
    }
  }

  thread.stop();
  cv::destroyAllWindows();
}