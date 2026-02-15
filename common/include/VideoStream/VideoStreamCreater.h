#include <condition_variable>
#include <mutex>
#include <queue>
#include <vector>

#include "Camera.h"

#include "spdlog/spdlog.h"
#include <boost/asio.hpp>
#include <boost/asio/thread_pool.hpp>
#include <opencv2/core.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/videoio.hpp>

class ThreadCapture {
public:
  ThreadCapture(Camera &cam, size_t size = 10)
      : _camera(cam), _frame_queue(size) {}

  cv::Mat get_frame();

  void renew_frame();

  bool fetch_latest_frame(cv::Mat &output_frame) {
    return _frame_queue.pop(output_frame);
  }
  cv::Mat _frame;

  Camera &_camera;

  int id = _camera.id;

  bool stream_status = false;

  // 任务队列
  struct Latest_Frame_queue {
    std::queue<cv::Mat> q;
    std::mutex m;
    std::condition_variable cdn_var;
    size_t max_size;
    bool is_stopped = false;

    Latest_Frame_queue(size_t size) : max_size(size) {}

    void push(const cv::Mat &frame) {
      std::lock_guard<std::mutex> lock(m);

      if (is_stopped)
        return;

      if (q.size() >= max_size) {
        q.pop();
        spdlog::info("The task queue is full,the old frame drop");
      }

      q.push(frame);

      cdn_var.notify_one();
    }

    bool pop(cv::Mat &frame) {

      std::unique_lock<std::mutex> lock(m);
      cdn_var.wait(lock, [this]() { return !q.empty() || is_stopped; });

      if (is_stopped && q.empty()) {
        return false; // 收到停止信号且没数据了，返回失败
      }

      frame = q.front();
      q.pop();
      return true;
    }
  };

  Latest_Frame_queue _frame_queue;
};

class VideoStreamCreater {
public:
  static std::vector<std::unique_ptr<ThreadCapture>>
  capture_create(std::vector<Camera> &camera_list);
};

class Thread_pool {
public:
  Thread_pool(std::vector<std::unique_ptr<ThreadCapture>> &thread_list,
              size_t queue_max_size) {}

  void creat_pool(std::vector<std::unique_ptr<ThreadCapture>> &thread_list,
                  std::function<void(ThreadCapture *)> logic_func);

private:
  std::unique_ptr<boost::asio::thread_pool> m_pool;
  std::atomic<bool> keep_running{true};
};

template <typename T> class QueueWithLock {
public:
  QueueWithLock() {}

  // 生产者调用：放入数据
  void push(const T &value) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_queue.push(value);
  }

  // 消费者调用：取出数据 (如果队列空了，返回 false)
  bool try_pop(T &value) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_queue.empty()) {
      return false;
    }
    value = std::move(m_queue.front());
    m_queue.pop();
    return true;
  }

  // 检查是否为空
  bool empty() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_queue.empty();
  }

private:
  std::queue<T> m_queue;
  std::mutex m_mutex;
  std::condition_variable m_cond;
};