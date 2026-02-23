#include "Inference.h"
#include "httplib.h"

#include <nlohmann/json.hpp>

class FaceUpLoader {
public:
  FaceUpLoader();
  ~FaceUpLoader();

  void configure(const std::string &host, int port,
                 const std::string &base_path = "/api", bool use_https = false);

private:
};
