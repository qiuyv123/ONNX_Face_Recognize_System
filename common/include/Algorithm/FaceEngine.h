#pragma once
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "spdlog/spdlog.h"

#include <onnxruntime_cxx_api.h>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>

class onnx_engine_base {
public:
  onnx_engine_base(const std::string &model_name) : _model_name(model_name) {};

  void show_name();

  std::string print_shape(const std::vector<std::int64_t> &Dimension_vector);

  int calculate_product(const std::vector<std::int64_t> &Dimension_vector);

  Ort::Value mat_to_tensor(cv::Mat &frame,
                           const std::vector<std::int64_t> &shape);

  void get_input_Introspection();

  void get_output_Introspection();

  std::vector<Ort::Value> RunInference(const cv::Mat &frame, int64_t height = 0,
                                       int64_t width = 0);

protected:
  static Ort::Env &GetEnv() {
    static Ort::Env env(static_cast<OrtLoggingLevel>(ORT_LOGGING_LEVEL_ERROR),
                        "Global_Engine");
    return env;
  }

  void init_model(
      const std::string &model_path, int num_threads = 2,
      std::function<void(Ort::SessionOptions &)> custom_config = nullptr) {
    session_options.SetInterOpNumThreads(2);

    if (custom_config) {
      custom_config(session_options);
    }

    if (!modelinfo_has_showed) {
      get_input_Introspection();
      get_output_Introspection();
      modelinfo_has_showed = true;
    }

    spdlog::info("The {} model is init successful!", _model_name);
  }

  // 加载会话对象
  void load_session(std::string &model_name, std::string &model_path) {
    std::filesystem::path path(model_path);

    if (!std::filesystem::exists(path)) {
      spdlog::error("Model path does not exist: {}", model_path);
      throw std::runtime_error("Model path does not exist: " + model_path);
    }

    session_options.SetIntraOpNumThreads(4);
    std::basic_string<ORTCHAR_T> model_file = path.native();

    try {
      spdlog::info("Attempting to create session on CPU..."); // 加个日志
      session = std::make_unique<Ort::Session>(GetEnv(), model_file.c_str(),
                                               session_options);
      spdlog::info("Session created successfully."); // 加个日志
    } catch (const Ort::Exception &e) {
      spdlog::error("ONNX Runtime Exception: {}", e.what());
      throw;
    }
  }

  // 预处理
  virtual Ort::Value Preprocess(const cv::Mat &frame, int64_t height = 0,
                                int64_t width = 0) {
    this->_origin_h = frame.rows;
    this->_origin_w = frame.cols;

    this->_target_h = height;
    this->_target_w = width;

    bool not_assigned = (height == 0 || width == 0);
    bool dynamic_shape = (input_shapes[2] <= 0 || input_shapes[3] <= 0);

    if (not_assigned) {
      _target_h = frame.rows;
      _target_w = frame.cols; // 模型输入不做要求,按照帧的尺寸进行约束
    } else {
      if (dynamic_shape) {
        input_shapes[2] = _target_h;
        input_shapes[3] = _target_w;
      } else {
        _target_h = input_shapes[2];
        _target_w = input_shapes[3];
      }
    }

    // 这里可能模型的输入不做要求,获取不到尺寸,所以得先判断是否要约束一下

    // 参数说明：
    // frame: 输入原图
    // 1.0/255.0: 归一化缩放系数 (像素值 * 系数)
    // Size(target_w, _target_h): 缩放大小
    // Scalar(0,0,0): 均值 (若模型需要减均值可在此设置)
    // true: 是否交换 R 和 B 通道 (OpenCV 是 BGR，模型通常要 RGB)
    // false: 是否进行剪裁
    try {

      if (frame.empty()) {
        spdlog::warn("Received an empty frame, skipping inference.");
        Ort::Value null_tensor(nullptr);
        return null_tensor; // 或者
      } else {
        cv::dnn::blobFromImage(
            frame, _cvt_frame, 1.0 / 255.0,
            cv::Size(_target_w, _target_h), // 使用修正后的 size
            cv::Scalar(0, 0, 0),
            true,   // SwapRB: BGR -> RGB
            false); // Crop
      }
    } catch (const cv::Exception &e) {
      // 如果这里还错，e.what() 会告诉你到底是尺寸问题还是类型问题
      spdlog::error("OpenCV dnn error: {}", e.what());
      throw;
    }

    return mat_to_tensor(_cvt_frame, input_shapes);
  };

  // 让子类能访问 session，如果需要的话
  Ort::AllocatorWithDefaultOptions allocator;
  std::vector<std::string> input_names{}; // 存放所有输入节点的名称
  std::vector<std::int64_t> input_shapes{};

  std::vector<std::string> output_names{};

  cv::Mat _cvt_frame;

  Ort::SessionOptions session_options;
  std::unique_ptr<Ort::Session> session;

  int64_t _target_h;
  int64_t _target_w;
  int64_t _origin_h;
  int64_t _origin_w;

private:
  std::string _model_name;
  bool modelinfo_has_showed = false;
};
