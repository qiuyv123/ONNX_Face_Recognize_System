#include "Inference.h"

Ort::Value MiniFASNetV2::Preprocess(const cv::Mat &frame) {}

void MiniFASNetV2::Postprocess(std::vector<Ort::Value> &output_tensor) {}

std::vector<SCRFD::FaceInfo>
Postprocess_SCRFD::process(std::vector<Ort::Value> &output_tensors,
                           float scale_x, float scale_y) {
  std::vector<FaceInfo> candidates;

  // 1. 遍历三个步长 (每一个步长有 3 个 Tensor: Score, Box, Kps)
  for (int i = 0; i < _strides.size(); ++i) {
    int stride = _strides[i];

    // 根据你的 Netron 图，索引对应关系（需根据实际名称排序确认）
    // 假设：0,1,2 是 Score; 3,4,5 是 Box; 6,7,8 是 Kps
    const float *score_ptr = output_tensors[i].GetTensorMutableData<float>();
    const float *bbox_ptr = output_tensors[i + 3].GetTensorMutableData<float>();
    const float *kps_ptr = output_tensors[i + 6].GetTensorMutableData<float>();

    // 获取当前层级的点数 (如 12800)
    auto shape = output_tensors[i].GetTensorTypeAndShapeInfo().GetShape();
    int num_anchors = static_cast<int>(shape[0]);

    // 2. 生成网格并解码坐标
    Postprocess_SCRFD::decode_stride_data(candidates, score_ptr, bbox_ptr,
                                          kps_ptr, stride, num_anchors);
  }

  // 3. 执行 NMS 过滤重叠框
  std::vector<FaceInfo> results;
  Postprocess_SCRFD::perform_nms(candidates, results);

  // 4. 将坐标映射回原图尺寸
  for (auto &face : results) {
    face.rect.x /= scale_x;
    face.rect.y /= scale_y;
    face.rect.width /= scale_x;
    face.rect.height /= scale_y;
    for (auto &pt : face.landmarks) {
      pt.x /= scale_x;
      pt.y /= scale_y;
    }
  }

  return results;
}

void Postprocess_SCRFD::perform_nms(std::vector<SCRFD::FaceInfo> &input,
                                    std::vector<SCRFD::FaceInfo> &output) {
  std::vector<cv::Rect> bboxes;
  std::vector<float> score;

  for (auto &face : input) {
    bboxes.push_back(face.rect);
    score.push_back(face.score);
  }

  std::vector<int> indcies;

  cv::dnn::NMSBoxes(bboxes, score, _conf_threshold, _nms_threshold, indcies);

  for (int idx : indcies) {
    output.push_back(input[idx]);
  }
}

void Postprocess_SCRFD::decode_stride_data(
    std::vector<SCRFD::FaceInfo> &candidates, const float *score_ptr,
    const float *bbox_ptr, const float *kps_ptr, int stride, int num_anchors) {
  int num_grid_x = 640 / stride;

  for (int i = 0; i < num_anchors; ++i) {
    float score = score_ptr[i];
    if (score < _conf_threshold)
      continue;

    int idx = i / 2;
    int grid_y = idx / num_grid_x;
    int grid_x = idx % num_grid_x;

    FaceInfo face;
    face.score = score;

    // 解码检测框 (距离解码)
    float x = grid_x * stride;
    float y = grid_y * stride;

    float d_left = bbox_ptr[i * 4 + 0] * stride;
    float d_top = bbox_ptr[i * 4 + 1] * stride;
    float d_right = bbox_ptr[i * 4 + 2] * stride;
    float d_bottom = bbox_ptr[i * 4 + 3] * stride;

    for (int k = 0; k < 5; ++k) {
      float kx = x + kps_ptr[i * 10 + k * 2] * stride;
      float ky = y + kps_ptr[i * 10 + k * 2 + 1] * stride;
      face.landmarks.push_back(cv::Point2f(kx, ky));
    }

    candidates.push_back(face);
  }
}
// 非极大值抑制检测