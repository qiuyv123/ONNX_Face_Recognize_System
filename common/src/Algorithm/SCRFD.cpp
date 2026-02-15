#include "Inference.h"

std::vector<SCRFD::FaceInfo>
SCRFD::PostProcess(std::vector<Ort::Value> &output_tensors,
                   float conf_threshold, float nms_threshold) {
  _candidates.clear();
  _conf_threshold = conf_threshold;
  _nms_threshold = nms_threshold;
  _strides = {8, 16, 32};

  // 1. 遍历三个步长 (每一个步长有 3 个 Tensor: Score, Box, Kps)
  for (int i = 0; i < _strides.size(); ++i) {
    int stride = _strides[i];

    const float *score_ptr = output_tensors[i].GetTensorMutableData<float>();
    const float *bbox_ptr = output_tensors[i + 3].GetTensorMutableData<float>();
    const float *kps_ptr = output_tensors[i + 6].GetTensorMutableData<float>();

    // 获取当前层级的点数 (如 12800)
    auto shape = output_tensors[i].GetTensorTypeAndShapeInfo().GetShape();
    int num_anchors = static_cast<int>(shape[0]);

    // 2. 生成网格并解码坐标
    SCRFD::decode_stride_data(_candidates, score_ptr, bbox_ptr, kps_ptr, stride,
                              num_anchors);
  }
  return _candidates;
}

void SCRFD::perform_nms(std::vector<SCRFD::FaceInfo> &input,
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

void SCRFD::decode_stride_data(std::vector<SCRFD::FaceInfo> &candidates,
                               const float *score_ptr, const float *bbox_ptr,
                               const float *kps_ptr, int stride,
                               int num_anchors) {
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

    float scale_y = (float)_origin_h / (float)_target_h;
    float scale_x = (float)_origin_w / (float)_target_w;

    auto creat_real_rect = [=](float dl, float dt, float dr, float db) {
      float x1 = (x - dl) * scale_x;
      float y1 = (y - dt) * scale_y;
      float x2 = (x + dr) * scale_x;
      float y2 = (y + db) * scale_y;
      return cv::Rect2f(cv::Point2f(x1, y1), cv::Point2f(x2, y2));
    };

    face.rect = creat_real_rect(d_left, d_top, d_right, d_bottom);

    for (int k = 0; k < 5; ++k) {
      float net_x = x + kps_ptr[i * 10 + k * 2] * stride;
      float net_y = y + kps_ptr[i * 10 + k * 2 + 1] * stride;

      // 2. 【核心修复】映射回原图坐标
      // 必须乘上对应的缩放系数！
      float real_x = net_x * scale_x;
      float real_y = net_y * scale_y;

      face.landmarks.push_back(cv::Point2f(real_x, real_y));
    }

    _candidates.push_back(face);
  }
}
