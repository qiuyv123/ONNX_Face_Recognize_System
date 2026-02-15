#include "VideoStreamCreater.h"
#include "spdlog/spdlog.h"
#include <functional>

cv::Mat ThreadCapture::get_frame() {
  cv::VideoCapture camera(_camera.id);

  if (!camera.isOpened()) {
    spdlog::error("Fail to creat VideoCapture: open camera {} failed.",
                  _camera.name);
  }

  camera.read(_frame);

  if (_frame.empty()) {
    spdlog::warn("The camera name :{}, its frame is empty.", _camera.name);
  }

  return _frame;
}

void ThreadCapture::renew_frame() {
  while (1) {
    this->get_frame();
    _frame_queue.push(_frame);
  }
}

std::vector<std::unique_ptr<ThreadCapture>>
VideoStreamCreater::capture_create(std::vector<Camera> &camera_list) {

  std::vector<std::unique_ptr<ThreadCapture>> thread_list;
  thread_list.reserve(camera_list.size());

  for (auto &camera : camera_list) {

    if (camera.check_status()) {

      thread_list.emplace_back(std::make_unique<ThreadCapture>(camera, 10));

      spdlog::info("Decteted camera {},start creat Read thread", camera.name);
    } else {

      spdlog::error("Can't decteted camera {},failed to creat Read thread",
                    camera.name);
    }
  }

  return thread_list;
}

void Thread_pool::creat_pool(
    std::vector<std::unique_ptr<ThreadCapture>> &thread_list,
    std::function<void(ThreadCapture *)> inference_func) {
  m_pool = std::make_unique<boost::asio::thread_pool>(thread_list.size() + 2);

  for (auto &thread : thread_list) {
    ThreadCapture *raw_ptr = thread.get();
    boost::asio::post(
        *m_pool, [&, raw_ptr, inference_func]() { inference_func(raw_ptr); });
  }
}
