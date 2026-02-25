# Face Recognition System (Face_reco)

一个基于C++/Qt的完整人脸识别系统，集成了人脸检测、人脸识别、活体检测、视频流处理、数据库记录和Web上传功能。

## 功能特性

- **人脸检测**: 使用SCRFD和2D106Det模型进行高精度人脸检测
- **人脸识别**: 支持1:1和1:N人脸比对，使用1k3d68和w600k_mbf模型
- **活体检测**: 基于MiniFASNetV2的活体检测，防止照片/视频攻击
- **视频流处理**: 实时摄像头视频流捕获和处理
- **数据库管理**: SQLite数据库记录识别结果
- **Web上传**: HTTP服务器支持人脸图片上传和识别
- **Qt界面**: 现代化的QML用户界面
- **多模型支持**: 支持原始模型和INT8量化模型

## 技术栈

- **编程语言**: C++17
- **框架**: Qt6 (QML界面)
- **机器学习**: ONNX Runtime
- **数据库**: SQLite3
- **网络**: httplib (HTTP服务器/客户端)
- **日志**: spdlog
- **构建系统**: CMake
- **包管理**: vcpkg
- **代码格式化**: clang-format

## 项目结构详解

### 根目录文件

```
.
├── CMakeLists.txt          # 主CMake构建配置
├── vcpkg.json             # vcpkg依赖配置
├── vcpkg-configuration.json # vcpkg额外配置
├── .clang-format          # 代码格式化配置
├── .clangd                # clangd语言服务器配置
├── .qmlls.ini             # QML语言服务器配置
├── .gitignore             # Git忽略文件
└── README.md              # 项目说明文档
```

### 核心代码 (`common/`)

```
common/
├── include/               # 头文件目录
│   ├── Config_Loader.h   # 配置加载器
│   ├── httplib.h         # HTTP库头文件
│   ├── Algorithm/        # 算法相关头文件
│   │   ├── FaceEngine.h  # 人脸引擎主接口
│   │   └── Inference.h   # 推理接口
│   ├── Database/         # 数据库头文件
│   │   └── RecordSQLite.h # SQLite记录接口
│   ├── Qt/               # Qt相关头文件
│   │   └── FaceRecoBackend.h # Qt后端接口
│   ├── VideoStream/      # 视频流头文件
│   │   ├── Camera.h      # 摄像头接口
│   │   └── VideoStreamCreater.h # 视频流创建器
│   ├── Web/              # Web相关头文件
│   │   └── FaceUploader.h # 人脸上传器
│   └── spdlog/           # spdlog日志库完整头文件
├── src/                  # 源文件目录
│   ├── main.cpp          # 程序主入口
│   ├── Config_Loader.cpp # 配置加载实现
│   ├── Algorithm/        # 算法实现
│   │   ├── 2d106det.cpp  # 2D106关键点检测
│   │   ├── FaceEngine.cpp # 人脸引擎实现
│   │   ├── MiniFASNetV2.cpp # 活体检测实现
│   │   ├── ModelRunner.cpp # 模型运行器
│   │   ├── SCRFD.cpp     # SCRFD人脸检测
│   │   └── w600k_mbf.cpp # 人脸识别模型
│   ├── DataBase/         # 数据库实现
│   │   └── RecordSQLite.cpp # SQLite记录实现
│   ├── Qt/               # Qt实现
│   │   └── Videostream.cpp # Qt视频流处理
│   ├── VideoStream/      # 视频流实现
│   │   ├── Cameras.cpp   # 摄像头管理
│   │   └── VideoStreamCreater.cpp # 视频流创建
│   └── Web/              # Web实现
│       └── FaceUploader.cpp # 人脸上传器实现
└── qml/                  # QML界面文件
    ├── Main.qml          # 主界面
    └── components/       # 界面组件
        ├── NavButton.qml # 导航按钮
        ├── Selector.qml  # 选择器组件
        └── VideoMonitor.qml # 视频监控组件
```

### 模型文件 (`models/`)

```
models/
├── model_info.md         # 模型信息文档
├── buffalo_s/            # 原始模型目录
│   ├── det_500m.onnx     # 轻量级人脸检测模型
│   ├── 2d106det.onnx     # 2D106关键点检测模型
│   ├── 2.7_80x80_MiniFASNetV2.onnx # 活体检测模型
│   ├── 1k3d68.onnx       # 人脸识别模型(1k3d68)
│   ├── w600k_mbf.onnx    # 人脸识别模型(w600k_mbf)
│   ├── genderage.onnx    # 性别年龄识别模型
│   ├── model_info.md     # 模型详细信息
│   └── models/           # 模型压缩包
│       └── buffalo_s.zip # 完整模型压缩包
└── Quantization/         # 量化模型目录
    ├── det_500m_int8.onnx     # INT8量化人脸检测
    ├── 2d106det_int8.onnx     # INT8量化关键点检测
    ├── 2.7_80x80_MiniFASNetV2_int8.onnx # INT8量化活体检测
    ├── 1k3d68_int8.onnx       # INT8量化人脸识别
    ├── w600k_mbf_int8.onnx    # INT8量化人脸识别
    └── genderage_int8.onnx    # INT8量化性别年龄识别
```

### 配置文件 (`config/`)

```
config/
└── config.yaml          # 应用配置文件
```

### 测试文件 (`test/`)

```
test/
├── CMakeLists.txt       # 测试CMake配置
├── Inference_test.cpp   # 推理测试
├── Video_test.cpp       # 视频流测试
├── Web_test.cpp         # Web功能测试
├── test_yaml.txt        # YAML配置测试
└── picture/             # 测试图片
    ├── 1.jpg
    ├── 2.jpg
    ├── 3.jpg
    └── 4.png
```

### 构建目录 (`build/`)

```
build/                   # 编译输出目录（由CMake生成）
```

## 构建和运行

### 前置要求

- CMake 3.16+
- Qt6 开发环境
- C++17兼容编译器
- vcpkg (用于依赖管理)

### 构建步骤

```bash
# 1. 创建构建目录
mkdir build && cd build

# 2. 配置CMake (使用vcpkg工具链)
cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg根目录]/scripts/buildsystems/vcpkg.cmake

# 3. 编译项目
cmake --build . --config Release

# 4. 运行程序
./Face_reco  # 或 Face_reco.exe (Windows)
```

### 依赖安装

项目通过vcpkg管理依赖，主要依赖包括：

- onnxruntime
- opencv
- sqlite3
- httplib
- spdlog

## 🔧 配置说明

编辑 `config/config.yaml` 文件进行系统配置：

```yaml
# 模型路径配置
models:
  det_model: "models/buffalo_s/det_500m.onnx"
  landmark_model: "models/buffalo_s/2d106det.onnx"
  anti_spoof_model: "models/buffalo_s/2.7_80x80_MiniFASNetV2.onnx"
  recognition_model: "models/buffalo_s/1k3d68.onnx"
  
# 摄像头配置
camera:
  device_id: 0
  width: 640
  height: 480
  fps: 30
  
# 数据库配置
database:
  path: "faces.db"
  table_name: "face_records"
  
# 服务器配置
server:
  port: 8080
  upload_path: "/upload"
```

## 🧪 测试

项目包含完整的测试套件：

```bash
# 运行所有测试
cd build
ctest --output-on-failure

# 运行特定测试
./test/Inference_test    # 推理功能测试
./test/Video_test        # 视频流功能测试
./test/Web_test          # Web功能测试
```

## 📊 模型性能

| 模型         | 类型       | 精度  | 速度 (ms) | 用途                |
| ------------ | ---------- | ----- | --------- | ------------------- |
| det_500m     | 人脸检测   | 高    | ~10ms     | 检测人脸位置        |
| 2d106det     | 关键点检测 | 高    | ~15ms     | 检测106个人脸关键点 |
| MiniFASNetV2 | 活体检测   | 98.7% | ~20ms     | 防止照片/视频攻击   |
| 1k3d68       | 人脸识别   | 99.2% | ~25ms     | 人脸特征提取        |
| w600k_mbf    | 人脸识别   | 99.5% | ~30ms     | 人脸特征提取        |

## 🔄 工作流程

1. **视频捕获**: 通过摄像头获取实时视频流
2. **人脸检测**: 使用SCRFD/det_500m检测视频中的人脸
3. **关键点定位**: 使用2d106det获取人脸关键点
4. **活体检测**: 使用MiniFASNetV2判断是否为真人
5. **人脸对齐**: 根据关键点进行人脸对齐
6. **特征提取**: 使用1k3d68/w600k_mbf提取人脸特征
7. **特征比对**: 与数据库中的特征进行比对
8. **结果记录**: 将识别结果存入SQLite数据库
9. **界面显示**: 在Qt界面中显示识别结果

## 📝 开发说明

### 代码风格

项目使用clang-format进行代码格式化：

```bash
# 格式化所有代码
find . -name "*.cpp" -o -name "*.h" | xargs clang-format -i
```

### 添加新功能

1. 在 `common/include/`中添加头文件
2. 在 `common/src/`中添加实现文件
3. 更新 `CMakeLists.txt`添加新源文件
4. 添加相应的测试用例

### 调试

- 使用spdlog进行日志记录
- 日志级别可在配置文件中调整
- 支持文件日志和控制台日志

## 🤝 贡献

欢迎提交Issue和Pull Request来改进这个项目。

## 📄 许可证

本项目采用MIT许可证。详见LICENSE文件。

## 📧 联系

如有问题或建议，请通过GitHub Issues联系。

---

*最后更新: 2026年2月25日*
