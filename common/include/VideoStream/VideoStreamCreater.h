#include <condition_variable>
#include <mutex>
#include <queue>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include "Camera.h"
#include "spdlog/spdlog.h"
class ThreadCapture {
public:
  ThreadCapture(Camera &cam) : _camera(cam) {}

  void get_frame();

private:
  cv::Mat frame;

  Camera &_camera;

  bool stream_status = false;
};

class VideoStreamCreater {
public:
  std::vector<ThreadCapture> capture_create(std::vector<Camera> &camera_list);
};

class Thread_pool {
public:
  Thread_pool(std::vector<ThreadCapture> &thread_list, size_t queue_max_size)
      : frame_queue(queue_max_size) {}

  void creat_pool(std::vector<ThreadCapture> &thread_list);

private:
  // 任务队列
  struct Latest_Frame_queue {
    std::queue<cv::Mat> q;
    std::mutex m;
    std::condition_variable cdn_var;
    size_t max_size;

    Latest_Frame_queue(size_t size) : max_size(size) {}

    void push(const cv::Mat &frame) {
      std::lock_guard<std::mutex> lock(m);

      if (q.size() >= max_size) {
        q.pop();
        spdlog::info("The task queue is full,the old frame drop");
      }

      q.push(frame);

      cdn_var.notify_one();
    }

    bool pop(cv::Mat &frame) {

      std::unique_lock<std::mutex> lock(m);
      cdn_var.wait(lock, [this]() { return !q.empty(); });
      frame = q.front();
      q.pop();
      return true;
    }
  };

  Latest_Frame_queue frame_queue;
};