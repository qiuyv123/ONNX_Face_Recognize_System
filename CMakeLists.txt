cmake_minimum_required(VERSION 3.16)

set(CMAKE_PREFIX_PATH "F:/IDE/QT/6.8.3/msvc2022_64" ${CMAKE_PREFIX_PATH})

project(Face_reco VERSION 0.1 LANGUAGES CXX)
enable_testing()

if(MSVC)
    add_compile_options(/Zc:__cplusplus)
endif()

# --- 1. 基础配置 ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 开启 Qt 自动化工具 (MOC/RCC 等)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 设置 VCPKG 变量 (如果不使用 vcpkg manifest 模式)
set(VCPKG_TARGET_TRIPLET "x64-windows" CACHE STRING "" FORCE)
set(VCPKG_HOST_TRIPLET "x64-windows" CACHE STRING "" FORCE)

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# --- 2. 路径定义 (规范化路径) ---
# 建议路径都指向 common 内部，避免后续重复拼接
set(COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common")
set(MODEL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/models")

set(SRC_DIR "${COMMON_DIR}/src")
set(INCLUDE_DIR "${COMMON_DIR}/include")
set(QML_DIR "${COMMON_DIR}/qml")

# 第三方库路径
set(ORT_CUDA_ROOT "F:/tools/CppTool/Other_Libs/onnxruntime-win-x64-gpu-1.23.2")
set(ORT_ROOT "F:/tools/CppTool/Other_Libs/onnxruntime-win-x64-1.23.2")

# 检查路径有效性
if(NOT EXISTS "${ORT_ROOT}/include/onnxruntime_cxx_api.h")
    message(FATAL_ERROR "ORT can't find .h! Please check ORT_ROOT path: ${ORT_ROOT}")
endif()

if(MSVC)
    # 强制编译器使用 UTF-8 编码读取源文件
    add_compile_options(/utf-8)
    add_compile_options(/Zc:__cplusplus)
endif()

# --- 3. 查找依赖包 ---
# 合并 Qt6 查找，避免重复调用导致变量覆盖或混乱
find_package(Qt6 6.4 REQUIRED COMPONENTS Quick Gui Widgets)
find_package(Boost REQUIRED COMPONENTS system)
find_package(yaml-cpp CONFIG REQUIRED)
find_package(OpenCV REQUIRED)
find_package(GTest CONFIG REQUIRED)

# --- 4. 定义可执行文件 ---
# 在这里直接添加 WIN32 属性，避免控制台弹窗（除非你需要调试）
qt_add_executable(appFace_reco
    MANUAL_FINALIZATION # Qt6 推荐：手动结束配置，防止 QML 模块配置过早生效
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/Config_Loader.cpp
    "${SRC_DIR}/VideoStream/Cameras.cpp"
)

qt_add_qml_module(appFace_reco
    URI Face_reco
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"

    QML_FILES
    "common/qml/Main.qml"
)

add_library(FaceRecoCore STATIC
    "${SRC_DIR}/Config_Loader.cpp"
    "${SRC_DIR}/VideoStream/Cameras.cpp"
    "${SRC_DIR}/Algorithm/FaceEngine.cpp"
    "${SRC_DIR}/Algorithm/SCRFD.cpp"
    "${SRC_DIR}/Algorithm/2d106det.cpp"
    "${SRC_DIR}/Algorithm/MiniFASNetV2.cpp"
    "${SRC_DIR}/VideoStream/VideoStreamCreater.cpp"
)

target_include_directories(FaceRecoCore PUBLIC
    ${INCLUDE_DIR}
    "${INCLUDE_DIR}/Algorithm"
    "${INCLUDE_DIR}/VideoStream"
    ${OpenCV_INCLUDE_DIRS}
    "${ORT_CUDA_ROOT}/include"
)

target_link_libraries(FaceRecoCore PUBLIC
    yaml-cpp::yaml-cpp
    ${OpenCV_LIBS}
    "${ORT_CUDA_ROOT}/lib/onnxruntime.lib"
    Boost::boost Boost::system
)

# --- 6. 包含目录与链接 ---
target_include_directories(appFace_reco PRIVATE
    ${INCLUDE_DIR}
    "${INCLUDE_DIR}/Algorithm"
    "${INCLUDE_DIR}/VideoStream"
    ${OpenCV_INCLUDE_DIRS}
    "${ORT_CUDA_ROOT}/include"
)

target_link_libraries(appFace_reco PRIVATE
    Qt6::Quick
    Qt6::Gui
    Qt6::Widgets # 如果用到任何 Widget 相关的混合开发
    Boost::boost Boost::system
    yaml-cpp::yaml-cpp
    ${OpenCV_LIBS}
    "${ORT_CUDA_ROOT}/lib/onnxruntime.lib"
)

# --- 7. 系统特性设置 ---
set_target_properties(appFace_reco PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# --- 8. 安装部署 ---
include(GNUInstallDirs)
install(TARGETS appFace_reco
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Qt6 这一步非常关键，处理 QML 模块的最终链接和资源生成
qt_finalize_executable(appFace_reco)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test")
    add_subdirectory(test)
endif()