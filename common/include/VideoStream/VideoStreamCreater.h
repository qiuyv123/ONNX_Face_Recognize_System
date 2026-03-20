#pragma once

#include "Camera.h"
#include "Config_Loader.h"
#include "Inference.h"
#include <condition_variable>
#include <mutex>
#include <queue>
#include <string_view>
#include <vector>

#include "spdlog/spdlog.h"
#include <boost/asio.hpp>
#include <boost/asio/thread_pool.hpp>
#include <opencv2/core.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/videoio.hpp>

template <typename T> constexpr std::string_view type_name() {
  return "unknown";
}
template <> constexpr std::string_view type_name<cv::Mat>() {
  return "cv::Mat";
}
template <> constexpr std::string_view type_name<std::vector<float>>() {
  return "std::vector<float>";
}
template <> constexpr std::string_view type_name<Info_from_SCRFD>() {
  return "Info_from_SCRFD";
}

template <typename T> class QueueWithLock {

public:
  QueueWithLock(size_t size) : _max_size(size) {}

  // 生产者调用：放入数据
  void push(const T &value) {
    std::unique_lock<std::mutex> lock(_mutex);

    if (_queue.size() >= _max_size) {
      // spdlog::warn("QueueWithLock: {} Queue is full, waiting for space...",
      //  type_name<T>());
    }

    // 【关键点】：如果队列已满，这里会卡住，直到有消费者腾出空位
    _not_full.wait(lock, [this]() { return _queue.size() < _max_size; });

    _queue.push(value);
  }

  bool try_push(T value) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (_queue.size() >= _max_size) {
      return false;
    }
    _queue.push(std::move(value));
    _not_empty.notify_one();
    return true;
  }

  bool try_pop(T &value) {
    std::unique_lock<std::mutex> lock(_mutex);

    // 使用 while 循环来处理虚假唤醒
    while (_queue.empty()) {
      return false;
    }

    // 队列现在肯定非空
    value = std::move(_queue.front());
    _queue.pop();

    _not_full.notify_one();
    // spdlog::info("Success to get frame form queue!");
    return true;
  }

  void pop(T &item) {
    std::unique_lock<std::mutex> lock(_mutex);

    // 如果队列为空，等待
    _not_empty.wait(lock, [this]() { return !_queue.empty(); });

    item = _queue.front();
    _queue.pop();
    _not_full.notify_one(); // 通知生产者：有空位了
  }

  // 检查是否为空
  bool empty() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _queue.empty();
  }

  void clear() {
    std::lock_guard<std::mutex> lock(_mutex);
    std::queue<T> empty_queue;
    std::swap(_queue, empty_queue); // 用 swap 清空队列，比 pop() 循环更高效

    // 队列清空后，肯定有空位了，必须唤醒所有可能卡在 push() 的生产者
    _not_full.notify_all();
  }

  bool _is_stopped;
  friend class ThreadCapture;
  friend class VideoThreadCapture;

private:
  std::queue<T> _queue;
  std::mutex _mutex;
  std::condition_variable _not_full;
  std::condition_variable _not_empty;

  size_t _max_size;
};

class ThreadCapture {
public:
  ThreadCapture(Camera &cam, size_t size = 10)
      : _camera(cam), _frame_queue(size), _display_queue(size),
        _faceinfo_queue(10), _feature_queue(10) {
    start();
  }

  ~ThreadCapture() {
    stop(); // 析构时确保线程退出
    if (_thread.joinable()) {
      _thread.join();
    }
  }

  void start() {
    if (_running)
      return; // 防止重复启动

    _running = true;
    _frame_queue._is_stopped = false;

    // 关键：成员函数作为线程入口，必须传递 this 指针
    _thread = std::thread(&ThreadCapture::renew_frame, this);
  }

  // 优雅停止线程
  void stop() {
    if (!_running)
      return;

    _running = false;
    _frame_queue._is_stopped = true;
    _frame_queue._not_full.notify_all(); // 唤醒可能阻塞在 wait() 的线程

    clear_queue();
    if (_thread.joinable()) {
      _thread.join();
    }
  }

  // 获取线程是否正在运行
  bool is_running() const { return _running; }

  cv::Mat get_frame();

  void renew_frame();

  bool fetch_latest_frame(cv::Mat &output_frame) {
    spdlog::info("Start fetch_latest_frame");
    return _frame_queue.try_pop(output_frame);
  }

  void clear_queue() {
    _feature_queue.clear();
    _faceinfo_queue.clear();
    _frame_queue.clear();
    _display_queue.clear();
  }

  cv::Mat _frame;

  Camera _camera;

  cv::VideoCapture _cap;

  int id = _camera.id;

  bool stream_status = false;

  std::thread _thread; // 管理线程生命周期
  std::atomic<bool> _running = false;

  QueueWithLock<std::vector<float>> _feature_queue;
  QueueWithLock<Info_from_SCRFD> _faceinfo_queue;
  QueueWithLock<cv::Mat> _frame_queue;
  QueueWithLock<cv::Mat> _display_queue;
};

class VideoThreadCapture {
public:
  VideoThreadCapture(std::string &video_road, size_t size = 10)
      : _video_road(video_road), _frame_queue(size), _display_queue(size),
        _faceinfo_queue(10), _feature_queue(10) {
    start();
  }

  ~VideoThreadCapture() {
    stop(); // 析构时确保线程退出
    if (_thread.joinable()) {
      _thread.join();
    }
  }

  void start() {
    if (_running)
      return; // 防止重复启动

    _running = true;
    _frame_queue._is_stopped = false;

    _thread = std::thread(&VideoThreadCapture::renew_frame, this);
  }

  void stop() {
    if (!_running)
      return;

    _running = false;
    _frame_queue._is_stopped = true;
    _frame_queue._not_full.notify_all();

    clear_queue(); // 唤醒可能阻塞在 wait() 的线程
  }

  // 获取线程是否正在运行
  bool is_running() const { return _running; }

  cv::Mat get_frame();

  void renew_frame();

  bool fetch_latest_frame(cv::Mat &output_frame) {
    spdlog::info("Start fetch_latest_frame");
    return _frame_queue.try_pop(output_frame);
  }

  void clear_queue() {
    _feature_queue.clear();
    _faceinfo_queue.clear();
    _frame_queue.clear();
    _display_queue.clear();
  }

  cv::Mat _frame;

  cv::VideoCapture _cap;

  bool stream_status = false;

  std::thread _thread; // 管理线程生命周期
  std::atomic<bool> _running = false;

  std::string video_name;
  std::string _video_road;

  QueueWithLock<std::vector<float>> _feature_queue;
  QueueWithLock<Info_from_SCRFD> _faceinfo_queue;
  QueueWithLock<cv::Mat> _frame_queue;
  QueueWithLock<cv::Mat> _display_queue;
};

class VideoStreamCreater {
public:
  static std::vector<std::unique_ptr<ThreadCapture>>
  capture_create(std::vector<Camera> &camera_list);

  static std::vector<std::shared_ptr<VideoThreadCapture>>
  video_capture_create(std::string &video_source_road);
};

class Thread_pool {
public:
  Thread_pool(std::vector<ThreadCapture *> &thread_list) {}
  Thread_pool(std::vector<VideoThreadCapture *> &thread_list) {}
  ~Thread_pool() {
    if (m_pool) {
      m_pool->stop();
      m_pool->join(); // 确保所有任务完成
    }
  }

  Thread_pool(ThreadCapture *&thread) {}
  Thread_pool(VideoThreadCapture *&thread) {}

  void creat_pool(std::vector<ThreadCapture *> &thread_list,
                  std::function<void(ThreadCapture *)> logic_func);

  void creat_pool(std::vector<ThreadCapture *> &thread_list,
                  std::function<void(ThreadCapture *)> frame_func,
                  std::function<void(ThreadCapture *)> extract_func);

  void creat_pool(ThreadCapture *&thread,
                  std::function<void(ThreadCapture *)> frame_func,
                  std::function<void(ThreadCapture *)> extract_func);

  void creat_pool(VideoThreadCapture *&video_thread,
                  std::function<void(VideoThreadCapture *)> frame_func,
                  std::function<void(VideoThreadCapture *)> extract_func);

  void destroy_pool() {
    keep_running.store(false);
    if (m_pool) {
      m_pool->stop();
      m_pool->join();
      m_pool.reset();
    }
  }

private:
  std::unique_ptr<boost::asio::thread_pool> m_pool;
  std::atomic<bool> keep_running{false};
};
