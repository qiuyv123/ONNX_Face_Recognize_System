# Face_reco 项目 Linux 编译指南

## 快速开始

在 Linux 系统上，只需运行以下命令即可编译：

```bash
# 1. 赋予脚本执行权限
chmod +x build_linux.sh

# 2. 编译 Release 版本
./build_linux.sh

# 或编译 Debug 版本
./build_linux.sh Debug

# 清理后重新编译
./build_linux.sh Release clean
```

## 系统要求

| 组件 | 最低版本 | 推荐版本 |
|------|----------|----------|
| 操作系统 | Ubuntu 20.04 | Ubuntu 22.04 LTS |
| CMake | 3.16 | 3.22+ |
| GCC | 9 | 11+ |
| Qt | 6.4 | 6.8+ |
| C++ 标准 | C++17 | C++17 |

## 依赖项安装

### Ubuntu/Debian 系统

```bash
# 更新包列表
sudo apt update

# 安装基础开发工具
sudo apt install -y build-essential cmake git pkg-config

# 安装 Qt6 开发包
sudo apt install -y qt6-base-dev qt6-declarative-dev qt6-quick-dev qt6-svg-dev qt6-tools-dev

# 安装其他依赖
sudo apt install -y libboost-system-dev libyaml-cpp-dev libopencv-dev libsqlite3-dev

# 安装测试框架
sudo apt install -y libgtest-dev libgmock-dev
```

### Fedora 系统

```bash
sudo dnf install -y gcc gcc-c++ cmake git pkg-config
sudo dnf install -y qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtquick-devel qt6-qtsvg-devel
sudo dnf install -y boost-devel yaml-cpp-devel opencv-devel sqlite-devel
sudo dnf install -y gtest-devel gmock-devel
```

## vcpkg 安装（可选但推荐）

使用 vcpkg 可以更轻松地管理 C++ 依赖：

```bash
# 克隆 vcpkg
cd ~
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg

# 初始化 vcpkg
./bootstrap-vcpkg.sh

# 设置环境变量（添加到 ~/.bashrc）
echo 'export VCPKG_ROOT=$HOME/vcpkg' >> ~/.bashrc
echo 'export PATH=$VCPKG_ROOT:$PATH' >> ~/.bashrc
source ~/.bashrc

# 安装项目依赖
vcpkg install boost-system yaml-cpp opencv[core,dnn,jpeg,png] gtest sqlite3
```

## ONNX Runtime 安装

### 方法 1: 使用 vcpkg（推荐）

```bash
# CPU 版本
vcpkg install onnxruntime

# GPU 版本（需要 CUDA）
vcpkg install onnxruntime-gpu
```

### 方法 2: 手动安装

```bash
# 下载 Linux 版本
wget https://github.com/microsoft/onnxruntime/releases/download/v1.23.2/onnxruntime-linux-x64-gpu-1.23.2.tgz

# 解压
tar -xzf onnxruntime-linux-x64-gpu-1.23.2.tgz
sudo mv onnxruntime-linux-x64-gpu-1.23.2 /usr/local/onnxruntime

# 设置环境变量
echo 'export ORT_ROOT=/usr/local/onnxruntime' >> ~/.bashrc
echo 'export LD_LIBRARY_PATH=$ORT_ROOT/lib:$LD_LIBRARY_PATH' >> ~/.bashrc
source ~/.bashrc
```

## 使用 CMakePresets 编译

项目提供了 `CMakePresets.json`，可以简化 CMake 配置：

```bash
# 配置项目
cmake --preset=linux-gcc

# 编译项目
cmake --build --preset=linux-gcc

# 或使用 Ninja（更快）
cmake --preset=linux-gcc-ninja
cmake --build --preset=linux-gcc-ninja
```

## 手动编译

如果不想使用预设配置，可以手动配置：

```bash
# 创建构建目录
mkdir -p build/linux
cd build/linux

# 配置 CMake
cmake -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake \
      -DCMAKE_PREFIX_PATH=$HOME/Qt/6.8.3/gcc_64 \
      -DORT_ROOT=/usr/local/onnxruntime \
      -DCMAKE_BUILD_TYPE=Release \
      ../..

# 编译
cmake --build . -j$(nproc)
```

## 运行程序

```bash
# 设置库路径
export LD_LIBRARY_PATH=$ORT_ROOT/lib:$LD_LIBRARY_PATH

# 运行
./build/linux-gcc/bin/appFace_reco
```

## 环境变量

| 变量名 | 说明 | 默认值 |
|--------|------|--------|
| `VCPKG_ROOT` | vcpkg 安装路径 | `$HOME/vcpkg` |
| `ORT_ROOT` | ONNX Runtime 路径 | `/usr/local/onnxruntime` |
| `QT_PATH` | Qt 安装路径 | `$HOME/Qt/6.8.3/gcc_64` |
| `CMAKE_PREFIX_PATH` | CMake 查找包的路径 | 同 `QT_PATH` |

## 常见问题

### 1. Qt 找不到

```bash
# 设置 Qt 路径
export CMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64

# 或者使用 CMake 参数
cmake -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64 ...
```

### 2. ONNX Runtime 找不到

```bash
# 设置环境变量
export ORT_ROOT=/path/to/onnxruntime

# 或者使用 CMake 参数
cmake -DORT_ROOT=/path/to/onnxruntime ...
```

### 3. 缺少共享库

```bash
# 检查缺失的库
ldd build/linux-gcc/bin/appFace_reco

# 添加库路径
export LD_LIBRARY_PATH=/path/to/libs:$LD_LIBRARY_PATH
```

### 4. QML 导入错误

```bash
# 设置 QML 导入路径
export QML2_IMPORT_PATH=/path/to/Qt/6.8.3/gcc_64/qml
```

### 5. 编译时内存不足

```bash
# 减少并行编译的任务数
cmake --build . -j2
```

## 项目结构

```
Face_reco/
├── CMakeLists.txt          # 主 CMake 配置
├── CMakePresets.json       # CMake 预设配置
├── build_linux.sh          # Linux 编译脚本
├── LINUX_BUILD.md          # 本文件
├── vcpkg.json              # vcpkg 依赖配置
├── common/
│   ├── include/            # 头文件
│   ├── src/                # 源文件
│   └── qml/                # QML 界面文件
├── test/                   # 测试代码
├── config/                 # 配置文件
└── models/                 # 模型文件
```

## 调试版本

编译调试版本以便调试：

```bash
./build_linux.sh Debug
```

使用 GDB 调试：

```bash
gdb ./build/linux-gcc/bin/appFace_reco
```

## 性能优化

编译 Release 版本时启用优化：

```bash
# 使用 Release 模式（默认 -O2）
./build_linux.sh Release

# 使用 RelWithDebInfo（带调试信息的优化版本）
./build_linux.sh RelWithDebInfo
```

## 安装

```bash
# 安装到系统目录
cd build/linux-gcc
sudo cmake --install . --prefix /opt/face_reco

# 运行安装的版本
/opt/face_reco/bin/appFace_reco
