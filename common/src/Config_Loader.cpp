#include "Config_Loader.h"
#include "Algorithm/Camera.h"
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

    return cameras_list;
  } else {
    throw std::runtime_error("Fail to prase config or Format error!");
  }
}

std::map<std::string, std::string> yaml_model_parser(std::string yaml_path) {
  std::map<std::string, std::string> model_map;

  try {
    YAML::Node config = YAML::LoadFile(yaml_path);

    if (config["models_path"]) {
      for (YAML::const_iterator it = config["models_path"].begin();
           it != config["models_path"].end(); ++it) {
        // it->first 是键 (例如 buffalo_s)
        // it->second 是值 (例如 D:\...)
        std::string name = it->first.as<std::string>();
        std::string path = it->second.as<std::string>();

        model_map[name] = path;
      }
    }
  } catch (const std::exception &e) {
    std::cerr << "解析失败: " << e.what() << std::endl;
  }

  return model_map;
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
