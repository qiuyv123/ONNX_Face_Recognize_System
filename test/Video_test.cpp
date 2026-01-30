
#include "Camera.h"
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
