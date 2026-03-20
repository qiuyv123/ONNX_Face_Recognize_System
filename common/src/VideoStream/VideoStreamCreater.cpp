#include "VideoStreamCreater.h"
#include "spdlog/spdlog.h"
#include <functional>

cv::Mat ThreadCapture::get_frame() {

  if (!_cap.isOpened()) {
    spdlog::error("Fail to creat VideoCapture: open camera {} failed.",
                  _camera.name);
  }

  _cap.read(_frame);

  if (_frame.empty()) {
    spdlog::warn("The camera name :{}, its frame is empty.", _camera.name);
  }

  return _frame;
}

void ThreadCapture::renew_frame() {
  bool is_opened = false;

  // 1. 【核心修复】：加入 3 次重试机制，给 Windows 驱动喘息的时间
  for (int i = 0; i < 3; ++i) {
    // 改回 cv::CAP_ANY（让 OpenCV 自动选择最合适的后端，通常是 MSMF）
    // 因为多线程安全问题已解决，用默认后端兼容性最好！
    _cap.open(_camera.id, cv::CAP_ANY);

    if (_cap.isOpened()) {
      is_opened = true;
      break; // 成功打开，跳出重试循环
    }

    spdlog::warn("摄像头 {} 被占用或尚未就绪，等待 500ms 后重试... ({}/3)",
                 _camera.name, i + 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }

  if (!is_opened) {
    spdlog::error("Camera {} open failed after retries", _camera.name);
    _running = false;
    return;
  }

  spdlog::info("Camera {} opened successfully", _camera.name);
  while (_running) {
    this->get_frame();

    if (_frame.empty()) {

      spdlog::error("The camera {} can't get frame!", _camera.name);

      _running = false;
      break;
    } else {
      // spdlog::info("The frame size {} x {}", _frame.cols, _frame.rows);
      this->_frame_queue.try_push(_frame);
    }
  }
  _cap.release();
  spdlog::info("Camera {} capture thread stopped", _camera.id);
}

cv::Mat VideoThreadCapture::get_frame() {

  if (!_cap.isOpened()) {
    spdlog::error("Fail to creat VideoCapture: open video file {} failed.",
                  _video_road);
  }

  _cap.read(_frame);

  if (_frame.empty()) {
    spdlog::warn("The video file :{}, its frame is empty.", _video_road);
  }

  return _frame;
}

void VideoThreadCapture::renew_frame() {
  _cap.open(_video_road);

  if (!_cap.isOpened()) {
    spdlog::error("Video file {} open failed", _video_road);
    _running = false;
    return;
  }

  double fps = _cap.get(cv::CAP_PROP_FPS);
  if (fps <= 1.0 || fps > 240.0) {
    fps = 25.0;
  }
  const auto frame_interval =
      std::chrono::milliseconds(static_cast<int>(1000.0 / fps));

  spdlog::info("Video file {} opened successfully", _video_road);
  while (_running) {
    this->get_frame();

    if (_frame.empty()) {

      spdlog::info("Video file {} playback finished", _video_road);
      // 读取失败，短暂休眠避免 CPU 空转
      _running = false;
      break;
    } else {
      // spdlog::info("The frame size {} x {}", _frame.cols, _frame.rows);
      this->_frame_queue.try_push(_frame);
      std::this_thread::sleep_for(frame_interval);
    }
  }

  spdlog::info("Video file {} capture thread stopped", _video_road);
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

static std::vector<std::unique_ptr<VideoThreadCapture>>
video_capture_create(std::vector<std::string> &video_list) {

  std::vector<std::unique_ptr<VideoThreadCapture>> video_thread_list;
  video_thread_list.reserve(video_list.size());

  for (auto &video : video_list) {
    video_thread_list.emplace_back(std::make_unique<VideoThreadCapture>(video));
    spdlog::info("Success read video {}");
  }

  return video_thread_list;
}

void Thread_pool::creat_pool(
    std::vector<ThreadCapture *> &thread_list,
    std::function<void(ThreadCapture *)> inference_func) {
  m_pool = std::make_unique<boost::asio::thread_pool>(thread_list.size() + 3);

  for (auto &thread : thread_list) {
    ThreadCapture *raw_ptr = thread;

    boost::asio::post(*m_pool, [raw_ptr, inference_func]() {
      inference_func(raw_ptr);
      spdlog::info("Inference Thread running in thread pool!");
    });

    boost::asio::post(*m_pool, [raw_ptr, inference_func]() {
      inference_func(raw_ptr);
      spdlog::info("Inference Thread running in thread pool!");
    });
  }
}

void Thread_pool::creat_pool(
    std::vector<ThreadCapture *> &thread_list,
    std::function<void(ThreadCapture *)> frame_func,
    std::function<void(ThreadCapture *)> extract_func) {
  size_t pool_size = 6;
  m_pool = std::make_unique<boost::asio::thread_pool>(pool_size);

  for (auto &thread : thread_list) {
    ThreadCapture *raw_ptr = thread;

    boost::asio::post(*m_pool, [raw_ptr, frame_func]() {
      frame_func(raw_ptr);
      spdlog::info("Inference Thread running in thread pool!");
    });

    for (int i = 0; i < 2; i++) {
      boost::asio::post(*m_pool, [raw_ptr, extract_func]() {
        extract_func(raw_ptr);
        spdlog::info("extract feature Thread running in thread pool!");
      });
    }
  }
}

void Thread_pool::creat_pool(
    ThreadCapture *&thread, std::function<void(ThreadCapture *)> frame_func,
    std::function<void(ThreadCapture *)> extract_func) {
  size_t pool_size = 6;
  m_pool = std::make_unique<boost::asio::thread_pool>(pool_size);

  ThreadCapture *raw_ptr = thread;

  boost::asio::post(*m_pool, [raw_ptr, frame_func]() {
    frame_func(raw_ptr);
    spdlog::info("Inference Thread running in thread pool!");
  });

  for (int i = 0; i < 2; i++) {
    boost::asio::post(*m_pool, [raw_ptr, extract_func]() {
      extract_func(raw_ptr);
      spdlog::info("extract feature Thread running in thread pool!");
    });
  }
}

void Thread_pool::creat_pool(
    VideoThreadCapture *&thread,
    std::function<void(VideoThreadCapture *)> frame_func,
    std::function<void(VideoThreadCapture *)> extract_func) {
  size_t pool_size = 6;
  m_pool = std::make_unique<boost::asio::thread_pool>(pool_size);

  VideoThreadCapture *raw_ptr = thread;

  boost::asio::post(*m_pool, [raw_ptr, frame_func]() {
    frame_func(raw_ptr);
    spdlog::info("Inference Thread running in thread pool!");
  });

  for (int i = 0; i < 2; i++) {
    boost::asio::post(*m_pool, [raw_ptr, extract_func]() {
      extract_func(raw_ptr);
      spdlog::info("extract feature Thread running in thread pool!");
    });
  }
}

std::vector<std::shared_ptr<VideoThreadCapture>>
VideoStreamCreater::video_capture_create(std::string &video_source_road) {

  std::vector<std::string> video_name_list =
      Utils::get_video_file_name(video_source_road);

  std::vector<std::string> video_road_list =
      Utils::get_video_file(video_source_road);

  std::vector<std::shared_ptr<VideoThreadCapture>> video_thread_list;

  size_t count = video_road_list.size();

  video_thread_list.reserve(count);
  for (size_t i = 0; i < count; ++i) {
    auto capture = std::make_shared<VideoThreadCapture>(video_road_list[i]);

    capture->video_name = video_name_list[i];

    capture->_video_road = video_road_list[i];

    // 3. 移入 vector 中
    video_thread_list.emplace_back(std::move(capture));
  }

  return video_thread_list;
}
