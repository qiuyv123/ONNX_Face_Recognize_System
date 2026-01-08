#include <iostream>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include "Camera.h"
class ThreadCapture {
  ThreadCapture(Camera camera) {}

  void update() {}
  void read() {}

  void stop(){}
};

class VideoStreamCreater {
  std::vector<ThreadCapture> capture_create(std::vector<Camera> &camera_list) {}

  
};

