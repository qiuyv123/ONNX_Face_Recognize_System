#include "FaceEngine.h"

#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>

class MiniFASNetV2 : public onnx_engine_base {
public:
  MiniFASNetV2(std::string name, std::string path) : onnx_engine_base(name) {
    init_model(path);
  }

  Ort::Value Preprocess(const cv::Mat &frame);

  void Postprocess(std::vector<Ort::Value> &output_tensor);

  void draw_rect();

private:
};

class SCRFD : public onnx_engine_base {
public:
  struct FaceInfo {
    cv::Rect2f rect;
    float score;
    std::vector<cv::Point2f> landmarks;
  };

  SCRFD(std::string name, std::string path) : onnx_engine_base(name) {
    init_model(path);
  }

  void Postprocess(std::vector<Ort::Value> &output_tensor);

  void draw_rect();
};

class Postprocess_SCRFD : public SCRFD {
public:
  Postprocess_SCRFD(std::vector<Ort::Value> &output_tensors,
                    float conf_threshold = 0.5f, float nms_threshold = 0.45f)
      : _conf_threshold(conf_threshold), _nms_threshold(nms_threshold),
        SCRFD("scrfd_model", "models/scrfd_fixed.onnx") {
    // SCRFD 固定的三个步长
    _strides = {8, 16, 32};
  }

  std::vector<FaceInfo> process(std::vector<Ort::Value> &output_tensors,
                                float scale_x, float scale_y);

private:
  void perform_nms(std::vector<SCRFD::FaceInfo> &input,
                   std::vector<SCRFD::FaceInfo> &output);

  void decode_stride_data(std::vector<SCRFD::FaceInfo> &candidates,
                          const float *score_ptr, const float *bbox_ptr,
                          const float *kps_ptr, int stride, int num_anchors);

  std::vector<Ort::Value> output_tensor;

  float _nms_threshold;
  float _conf_threshold;
  std::vector<int> _strides;
};
