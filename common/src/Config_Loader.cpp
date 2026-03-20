#include "Config_Loader.h"
#include "Camera.h"
#include <filesystem>

namespace fs = std::filesystem;
std::vector<Camera> ConfigLoader::yaml_camera_praser(std::string yaml_path) {
  std::vector<Camera> cameras_list;

  YAML::Node config = YAML::LoadFile(yaml_path);

  if (config["cameras"] && config["cameras"].IsSequence()) {

    for (size_t i = 0; i < config["cameras"].size(); i++) {
      YAML::Node item = config["cameras"][i];

      int id = item["id"].as<int>();
      std::string name = item["name"].as<std::string>();
      std::string ip = item["ip"].as<std::string>();
      std::string location = item["location"].as<std::string>();
      std::string status_ = item["status"].as<std::string>();

      bool status;

      if (status_ == "online") {
        status = true;
      } else {
        status = false;
      }

      cameras_list.emplace_back(Camera(id, name, ip, location, status));
    }

    spdlog::info("ConfigLoader : success prase {} Camera from "
                 "yaml",
                 cameras_list.size());
    return cameras_list;
  } else {
    throw std::runtime_error("Fail to prase config or Format error!");
  }
}

std::map<std::string, std::map<int, ModelInfo>>
ConfigLoader::yaml_model_praser(std::string yaml_path) {
  std::map<std::string, std::map<int, ModelInfo>> model_list;
  try {
    YAML::Node config = YAML::LoadFile(yaml_path);

    int list_index = 0;
    int model_index = 0;

    if (config["models_path"]) {
      for (YAML::const_iterator group_it = config["models_path"].begin();
           group_it != config["models_path"].end(); ++group_it) {
        std::map<int, ModelInfo> current_group_map; // 创建当前组的 map
        int model_index = 0;

        std::string group_name = group_it->first.as<std::string>();
        // 获取该组下的模型列表节点
        YAML::Node model_map_node = group_it->second;
        for (YAML::const_iterator model_it = model_map_node.begin();
             model_it != model_map_node.end(); ++model_it) {

          // 使用内层迭代器 model_it 获取数据
          std::string name =
              model_it->first.as<std::string>(); // Key: "det_500m"
          std::string path =
              model_it->second.as<std::string>(); // Value: "models/..."

          ModelInfo modelinfo(name, path);
          // modelinfo.show_modelinfo(); // 可选：打印调试

          // 存入当前组的 map
          current_group_map[model_index] = modelinfo;
          model_index++;
        }
        model_list[group_name] = current_group_map;
      }

      return model_list;
    }
  } catch (const std::exception &e) {
    std::cerr << "解析失败: " << e.what() << std::endl;
  }
}

std::vector<std::string> Utils::get_video_file_name(const std::string &path) {
  std::vector<std::string> filenames;

  try {
    // 检查路径是否存在且为目录
    if (!fs::exists(path) || !fs::is_directory(path)) {
      std::cerr << "无效的路径: " << path << std::endl;
      return filenames;
    }

    // 遍历目录
    for (const auto &entry : fs::directory_iterator(path)) {
      if (entry.is_regular_file()) { // 只获取文件，排除子文件夹
        // entry.path().filename() 返回 path 对象，需转为 string
        filenames.push_back(entry.path().filename().string());
      }
    }
  } catch (const fs::filesystem_error &e) {
    std::cerr << "文件系统错误: " << e.what() << std::endl;
  }

  return filenames;
}

std::vector<std::string> Utils::get_video_file(const std::string &path) {
  std::vector<std::string> filenames;

  try {
    // 检查路径是否存在且为目录
    if (!fs::exists(path) || !fs::is_directory(path)) {
      std::cerr << "无效的路径: " << path << std::endl;
      return filenames;
    }

    // 遍历目录
    for (const auto &entry : fs::directory_iterator(path)) {
      if (entry.is_regular_file()) { // 只获取文件，排除子文件夹
        // entry.path().filename() 返回 path 对象，需转为 string
        filenames.push_back(entry.path().string());
      }
    }
  } catch (const fs::filesystem_error &e) {
    std::cerr << "文件系统错误: " << e.what() << std::endl;
  }

  return filenames;
}
/*int main() {
  ConfigLoader praser = ConfigLoader();

  std::vector<Camera> camera_list =
      praser.yaml_camera_praser("config/config.yaml");

  for (auto i : camera_list) {
    i.show_status();
  }

  return 0;
}*/
