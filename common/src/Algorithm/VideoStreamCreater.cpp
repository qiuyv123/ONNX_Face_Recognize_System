#include "VideoStreamCreater.h"
#include "opencv2/core.hpp"
#include "spdlog/spdlog.h"
void ThreadCapture::update() {
  cv::VideoCapture camera(_camera.id);

  if (!camera.isOpened()) {
    spdlog::error("Fail to creat VideoCapture: open camera {} failed.",
                  _camera.name);

    std::cout << "Fail to creat VideoCapture:open camera failed." << std::endl;
  }

  camera >> frame;

  if (frame.empty()) {
    std::cout << "The camera id :" << _camera.id << ", its frame is empty."
              << std::endl;

    spdlog::warn("The camera name :{}, its frame is empty.", _camera.name);
  }
}

std::vector<ThreadCapture>
VideoStreamCreater::capture_create(std::vector<Camera> &camera_list) {

  std::vector<ThreadCapture> thread_list;
  thread_list.reserve(camera_list.size());

  for (auto &camera : camera_list) {

    if (camera.check_status()) {

      spdlog::info("Decteted camera {},start creat Read thread");
      thread_list.emplace_back(camera);

    } else {

      spdlog::error("Can't decteted camera {},failed to creat Read thread");
    }
  }

  return thread_list;
}
