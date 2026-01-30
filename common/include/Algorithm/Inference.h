#include "FaceEngine.h"

#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>

class MiniFASNetV2 : public onnx_engine_base {
public:
  struct Liveness_result {
    float score;
    float photo_attack;
    float display_device_attack;
  };

  MiniFASNetV2(std::string name, std::string path) : onnx_engine_base(name) {
    load_session(name, path);

    if (session == nullptr) {
      throw std::runtime_error(
          "Critical: Session pointer is null after load_session");
    }

    init_model(path);
  }

  Liveness_result Postprocess(std::vector<Ort::Value> &output_tensors);
};

class SCRFD : public onnx_engine_base {
public:
  struct FaceInfo {
    cv::Rect2f rect;
    float score;
    std::vector<cv::Point2f> landmarks;
  };

  SCRFD(std::string name, std::string path) : onnx_engine_base(name) {
    onnx_engine_base::load_session(name, path);

    if (session == nullptr) {
      throw std::runtime_error(
          "Critical: Session pointer is null after load_session");
    }

    onnx_engine_base::init_model(path);
  }

  std::vector<FaceInfo> PostProcess(std::vector<Ort::Value> &output_tensors,
                                    float conf_threshold = 0.0f,
                                    float nms_threshold = 0.45f);

  void perform_nms(std::vector<SCRFD::FaceInfo> &input,
                   std::vector<SCRFD::FaceInfo> &output);

private:
  std::vector<FaceInfo> results;

  void decode_stride_data(std::vector<SCRFD::FaceInfo> &candidates,
                          const float *score_ptr, const float *bbox_ptr,
                          const float *kps_ptr, int stride, int num_anchors);

  std::vector<Ort::Value> output_tensor;

  std::vector<SCRFD::FaceInfo> _candidates;
  float _nms_threshold;
  float _conf_threshold;
  std::vector<int> _strides;
};

class FeatureDet : public onnx_engine_base {
public:
  FeatureDet(std::string name, std::string path) : onnx_engine_base(name) {
    onnx_engine_base::load_session(name, path);

    if (session == nullptr) {
      throw std::runtime_error(
          "Critical: Session pointer is null after load_session");
    }
    onnx_engine_base::init_model(path);
  }

  std::vector<std::vector<cv::Point2f>> Postprocess(cv::Mat &frame);

private:
  std::vector<cv::Point2f> Features;
  std::vector<std::vector<cv::Point2f>> All_Features;
};

class RunModel {
  void Run_SCRFD(cv::Mat &frame) {}
};