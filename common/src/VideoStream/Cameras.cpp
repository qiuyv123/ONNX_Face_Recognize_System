#include "Camera.h"
#include "spdlog/spdlog.h"
#include <iostream>


void Camera::show_name() {
  std::cout << "id:" << id << ",name :" << name << std::endl;
}

bool Camera::check_status() {
  if (this->status) {

    spdlog::info("camera {} is disabled!", this->name);

    return true;

  } else {

    spdlog::error("camera {} is disabled!", this->name);

    return false;
  }
}