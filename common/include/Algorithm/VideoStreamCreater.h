#include <iostream>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include "Camera.h"
class ThreadCapture {
public:
  ThreadCapture(Camera &cam) : _camera(cam) {}

  void update();

  void stop();

private:
  cv::Mat frame;

  Camera &_camera;

  bool stream_status = false;
};

class VideoStreamCreater {
public:
  std::vector<ThreadCapture> capture_create(std::vector<Camera> &camera_list);
};
