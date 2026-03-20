#pragma once
#include "spdlog/spdlog.h"
#include "yaml-cpp/yaml.h"
#include <fstream>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

#include "Camera.h"

struct ModelInfo {

  ModelInfo() {}
  ModelInfo(std::string name, std::string path)
      : model_name(name), model_path(path) {
    spdlog::info("Model {} has been read!", name);
  }
  std::string model_name;
  std::string model_path;
  void show_modelinfo() {
    spdlog::info("From the YAML read : The model name is {},path is {}",
                 model_name, model_path);
  }
};

class ConfigLoader {
public:
  static std::vector<Camera> yaml_camera_praser(std::string yaml_path);
  static std::map<std::string, std::map<int, ModelInfo>>
  yaml_model_praser(std::string yaml_path);
};

class Utils {
public:
  static void show_img(cv::Mat &frame) {
    cv::imshow("1", frame);
    cv::waitKey(1);
  }

  static std::vector<std::string> get_video_file(const std::string &path);
  static std::vector<std::string> get_video_file_name(const std::string &path);
};

class UserData {
public:
  UserData(int id, std::string name, float face_vector)
      : _id(id), _name(name), _face_vector(face_vector) {}

private:
  int _id;
  std::string _name;
  float _face_vector;
};