#pragma once

#include <string>
#include <vector>

class Camera {
public:
  int id;
  std::string name;
  Camera(int id, std::string name, std::string ip, std::string location,
         bool status)
      : id(id), name(name), ip(ip), location(location), status(status) {}

  void show_name();

  bool check_status();

private:
  std::string ip;
  std::string location;
  bool status;
};

class Camera_Utils {
  std::vector<Camera> prase_yaml_data(std::string yaml_path);
};