#include "Inference.h"

Ort::Value FeatureDet::Preprocess(const cv::Mat &frame,
                                  SCRFD::FaceInfo &face_info) {
  float dst_landmarks[5][2] = {
      {38.2946f, 51.6963f}, // 左眼
      {73.5318f, 51.5014f}, // 右眼
      {56.0252f, 71.7366f}, // 鼻子
      {41.5493f, 92.3655f}, // 左嘴角
      {70.7299f, 92.2041f}  // 右嘴角
  };

  std::vector<cv::Point2f> dst_pts;
  std::vector<cv::Point2f> src_pts;

  for (int i = 0; i < 5; ++i) {
    src_pts.push_back(face_info.landmarks[i]);
    dst_pts.push_back(cv::Point2f(dst_landmarks[i][0], dst_landmarks[i][1]));
  }

  trans_mat = cv::estimateAffinePartial2D(src_pts, dst_pts);

  cv::invertAffineTransform(trans_mat, invt_mat);

  cv::warpAffine(frame, _cvt_frame, trans_mat, cv::Size(192, 192));

  return this->mat_to_tensor(_cvt_frame, input_shapes);
}

std::vector<Ort::Value> FeatureDet::RunInference(const cv::Mat &frame,
                                                 SCRFD::FaceInfo face_info) {
  input_tensor = Preprocess(frame, face_info);
  std::vector<const char *> input_names_char(input_names.size(), nullptr);

  std::transform(std::begin(input_names), std::end(input_names),
                 std::begin(input_names_char),
                 [&](const std::string &str) { return str.c_str(); });

  std::vector<const char *> output_names_char(output_names.size(), nullptr);
  std::transform(std::begin(output_names), std::end(output_names),
                 std::begin(output_names_char),
                 [&](const std::string &str) { return str.c_str(); });

  std::vector<Ort::Value> output_tensors;

  if (output_names_char.empty()) {
    spdlog::error("错误：没有定义输出节点名称！请检查 init_model 是否成功。");
    return {};
  }

  try {

    output_tensors =
        session->Run(Ort::RunOptions{nullptr}, input_names_char.data(),
                     &input_tensor, input_names_char.size(),
                     output_names_char.data(), output_names_char.size());
    std::cout << "Done!" << std::endl;

    assert(output_tensors.size() == output_names.size() &&
           output_tensors[0].IsTensor());

  } catch (const Ort::Exception &exception) {
    std::cout << "ERROR running model inference: " << exception.what()
              << std::endl;
    exit(-1);
  }
  return output_tensors;
}

std::vector<std::vector<cv::Point2f>>
FeatureDet::Postprocess(std::vector<Ort::Value> &output_tensors) {
  if (this->invt_mat.type() != CV_64F) {
    // 如果不是 double，强制转成 double，防止 ptr<double> 读错
    this->invt_mat.convertTo(this->invt_mat, CV_64F);
  }

  const float *output_ptr = output_tensors[0].GetTensorMutableData<float>();
  auto shape = output_tensors[0].GetTensorTypeAndShapeInfo().GetShape();
  int64_t batch_size = shape[0];
  if (batch_size < 0) {
    batch_size = 1;
  }
  int64_t num_features = shape[1];

  std::vector<std::vector<cv::Point2f>> batch_landmarks;

  const double *M = this->invt_mat.ptr<double>(0);

  for (int b = 0; b < batch_size; ++b) {
    std::vector<cv::Point2f> face_landmarks;

    for (int i = 0; i < num_features / 2; ++i) {
      // 获取模型直接输出的 (x, y)，这是在 192x192 坐标系下的
      float pred_x = output_ptr[b * num_features + i * 2];
      float pred_y = output_ptr[b * num_features + i * 2 + 1];

      // 6. 【核心步骤】映射回原图 (Affine Transform)
      // 公式：x_real = x*m00 + y*m01 + m02
      // 公式：y_real = x*m10 + y*m11 + m12
      float real_x = (float)(pred_x * M[0] + pred_y * M[1] + M[2]);
      float real_y = (float)(pred_x * M[3] + pred_y * M[4] + M[5]);

      face_landmarks.push_back(cv::Point2f(real_x, real_y));
    }
    batch_landmarks.push_back(face_landmarks);
  }

  return batch_landmarks;
}