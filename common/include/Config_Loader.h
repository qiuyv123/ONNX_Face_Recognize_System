#include "yaml-cpp/yaml.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "Algorithm/Camera.h"

class ConfigLoader {
public:
  std::vector<Camera> yaml_camera_praser(std::string yaml_path);
  std::vector<std::map<std::string, std::string>>
  yaml_model_praser(std::string yaml_path);
};