#include <string>
#include <iostream>
#include <vector>

class Camera{
public:
  int id;
  std::string name;
  Camera(int id, std::string name, std::string ip, std::string location,bool status) {}

  void show_status() {}


  bool check_status(){}
private:
  
  std::string ip;
  std::string location;
  bool status;
};

class Camera_Utils {
  std::vector<Camera> prase_yaml_data(std::string yaml_path) {}


  
  
  };