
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
  QueueWithLock<InferenceResult> ui_display_queue;

  // 创建采集线程和线程池
  std::vector<std::unique_ptr<ThreadCapture>> thread_list =
      VideoStreamCreater::capture_create(test_list);
  Thread_pool threads(thread_list, 5);

  // --- 2. 定义推理逻辑 (子线程：只计算，不显示) ---
  auto inference = [&](ThreadCapture *cap) {
    cv::Mat current_frame;
    InferenceResult result;

    // 【核心修正】循环从队列取图，只要队列有图，这里就会一直运行
    while (cap->fetch_latest_frame(current_frame)) {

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

TEST(VideoTest, Run_Inference) {

  Camera test_camera(1, "philips", "local", "left_below", true);

  QueueWithLock<InferenceResult> res_queue; // 存放推理结果队列

  std::vector<Camera> test_list;

  test_list.emplace_back(test_camera);

  std::vector<std::unique_ptr<ThreadCapture>> thread_list =
      VideoStreamCreater::capture_create(test_list);

  Thread_pool threads(thread_list,
                      5); // 根据摄像头数量创建线程列表,设定队列最大长度为5

  auto inference = [&](ThreadCapture *cap) {
    cv::Mat current_frame;
    InferenceResult result; // 初始化推理结果结构体

    while (1) {
      cap->renew_frame();

      bool is_real = ModelRunner::liveness_detect(cap->_frame);
      if (!is_real) {
        spdlog::error("Not person!");
      } // 活体检测

      std::vector<SCRFD::FaceInfo> faces =
          ModelRunner::SCRFD_get_face(cap->_frame); // 人脸分割逻辑

      current_frame = cap->_frame;
      cv::rectangle(current_frame, faces[0].rect, cv::Scalar(0, 255, 0), 2,
                    cv::LINE_8);

      cv::imshow("1", current_frame);
      cv::waitKey(1);

      continue;

      /*&*/ if (!faces.empty()) {
        auto landmarks =
            ModelRunner::get_face_featurepoint(current_frame, faces[0]);
        // 画框、画关键点等操作，直接在 current_frame 上画
        ModelRunner::draw_on(current_frame, faces, landmarks);
      }
      result.id = cap->id;
      result.image = current_frame;
      result.is_live = is_real;

      res_queue.push(result);
    }
  };

  threads.creat_pool(thread_list, inference); // 创建线程池

  InferenceResult res;
  while (true) {
    // 从全局队列取数据
    if (res_queue.try_pop(res)) {
      // 在主线程显示，绝对安全，绝对流畅
      cv::imshow(std::to_string(res.id), res.image);
      if (cv::waitKey(1) == 27)
        break;
    }
    // 稍微休息一下，避免死循环占用 100% CPU
    else {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  };
}
TEST(Thread, video_read) {
  Camera test_camera(1, "philips", "local", "left_below", true);

  ThreadCapture thread(test_camera);

  thread.start();

  cv::Mat frame;
  if (thread.fetch_latest_frame(frame)) {
    spdlog::info("Got frame: {}x{}", frame.rows, frame.cols);
    Utils::show_img(frame);
  } else {
    spdlog::error("Failed to fetch frame");
  }
}

TEST(Thread, S_video_read) {
  Camera test_camera(1, "philips", "local", "left_below", true);
  ThreadCapture thread(test_camera);
  thread.start();

  spdlog::info("Press 'q' to quit");

  while (true) {
    cv::Mat frame;

    // 阻塞等待新帧
    if (!thread.fetch_latest_frame(frame)) {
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