#include "VideoStreamCreater.h"
#include "spdlog/spdlog.h"
#include <boost/asio.hpp>
#include <boost/asio/thread_pool.hpp>
void ThreadCapture::get_frame() {
  cv::VideoCapture camera(_camera.id);

  if (!camera.isOpened()) {
    spdlog::error("Fail to creat VideoCapture: open camera {} failed.",
                  _camera.name);
  }

  camera >> frame;

  if (frame.empty()) {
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
      thread_list.emplace_back(ThreadCapture(camera));

    } else {

      spdlog::error("Can't decteted camera {},failed to creat Read thread");
    }
  }

  return thread_list;
}

void Thread_pool::creat_pool(std::vector<ThreadCapture> &thread_list) {
  boost::asio::thread_pool pool(thread_list.size() + 2);

  for (auto &thread : thread_list) {

    ThreadCapture *ptr = &thread;

    boost::asio::post(pool, [ptr]() {
      ptr->get_frame();
      return;
    });
  }

  // 这里添加推理逻辑
}
