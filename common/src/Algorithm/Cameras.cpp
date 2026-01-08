#include "common\include\Algorithm\Camera.h"
#include <iostream>

void Camera::show_status() {
  std::cout << "id:" << this->id << ",name :" << this->name << std::endl;
}