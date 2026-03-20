#!/bin/bash
#===============================================================================
# Face_reco Linux 编译脚本
# 用法：./build_linux.sh [Release|Debug|RelWithDebInfo] [clean]
#===============================================================================

set -e

# 配置参数
BUILD_TYPE="${1:-Release}"
CLEAN="${2:-}"
ORT_ROOT="${ORT_ROOT:-}"
VCPKG_ROOT="${VCPKG_ROOT:-$HOME/vcpkg}"
QT_PATH="${QT_PATH:-$HOME/Qt/6.8.3/gcc_64}"

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 检查依赖
check_dependencies() {
    log_info "检查依赖项..."
    
    local missing_deps=()
    
    # 检查 cmake
    if ! command -v cmake &> /dev/null; then
        missing_deps+=("cmake")
    fi
    
    # 检查 g++
    if ! command -v g++ &> /dev/null; then
        missing_deps+=("g++")
    fi
    
    # 检查 git
    if ! command -v git &> /dev/null; then
        missing_deps+=("git")
    fi
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        log_warning "缺少以下依赖：${missing_deps[*]}"
        log_info "在 Ubuntu/Debian 上安装：sudo apt install ${missing_deps[*]}"
        log_info "在 Fedora 上安装：sudo dnf install ${missing_deps[*]}"
    else
        log_success "基本依赖项检查通过"
    fi
    
    # 检查 vcpkg
    if [ ! -d "$VCPKG_ROOT" ]; then
        log_warning "vcpkg 未找到在 $VCPKG_ROOT"
        log_info "安装 vcpkg:"
        echo "  git clone https://github.com/Microsoft/vcpkg.git ~/vcpkg"
        echo "  cd ~/vcpkg && ./bootstrap-vcpkg.sh"
    else
        log_success "vcpkg 已找到：$VCPKG_ROOT"
    fi
    
    # 检查 Qt
    if [ ! -d "$QT_PATH" ]; then
        log_warning "Qt 未找到在 $QT_PATH"
        log_info "请设置 QT_PATH 环境变量"
    else
        log_success "Qt 已找到：$QT_PATH"
    fi
}

# 清理构建目录
clean_build() {
    log_info "清理构建目录..."
    rm -rf build/linux-gcc
    log_success "清理完成"
}

# 主构建函数
build() {
    log_info "开始构建 Face_reco (类型：$BUILD_TYPE)"
    
    # 创建构建目录
    mkdir -p build/linux-gcc
    cd build/linux-gcc
    
    # CMake 配置
    log_info "运行 CMake 配置..."
    cmake -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
          -DCMAKE_PREFIX_PATH="$QT_PATH" \
          -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
          -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
          ../..
    
    # 编译
    log_info "开始编译..."
    cmake --build . -j"$(nproc)"
    
    log_success "构建完成!"
    log_info "可执行文件位置：$(pwd)/bin/appFace_reco"
}

# 显示使用说明
show_usage() {
    echo "Face_reco Linux 编译脚本"
    echo ""
    echo "用法：$0 [BUILD_TYPE] [clean]"
    echo ""
    echo "参数:"
    echo "  BUILD_TYPE    构建类型 (默认：Release)"
    echo "                可选值：Release, Debug, RelWithDebInfo, MinSizeRel"
    echo "  clean         清理构建目录后重新构建"
    echo ""
    echo "环境变量:"
    echo "  VCPKG_ROOT    vcpkg 安装路径 (默认：\$HOME/vcpkg)"
    echo "  ORT_ROOT      ONNX Runtime 路径 (可选)"
    echo "  QT_PATH       Qt 安装路径 (默认：\$HOME/Qt/6.8.3/gcc_64)"
    echo ""
    echo "示例:"
    echo "  $0                    # 使用默认设置构建 Release 版本"
    echo "  $0 Debug              # 构建 Debug 版本"
    echo "  $0 Release clean      # 清理后构建 Release 版本"
    echo "  QT_PATH=/opt/Qt6 $0   # 指定 Qt 路径构建"
}

# 主程序
main() {
    echo "=============================================="
    echo "       Face_reco Linux Build Script"
    echo "=============================================="
    echo ""
    
    if [ "$1" = "-h" ] || [ "$1" = "--help" ]; then
        show_usage
        exit 0
    fi
    
    check_dependencies
    
    if [ "$CLEAN" = "clean" ]; then
        clean_build
    fi
    
    build
    
    echo ""
    echo "=============================================="
    log_success "构建成功完成!"
    echo "=============================================="
    echo ""
    echo "运行程序:"
    echo "  cd build/linux-gcc/bin"
    echo "  export LD_LIBRARY_PATH=\$LD_LIBRARY_PATH:/path/to/onnxruntime/lib"
    echo "  ./appFace_reco"
    echo ""
}

main "$@"
