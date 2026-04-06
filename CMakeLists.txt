cmake_minimum_required(VERSION 3.16)

# 跨平台 Qt 路径配置
# 优先级：CMake 参数 > 环境变量 > 默认路径
if(NOT CMAKE_PREFIX_PATH)
    set(_qt_prefix_candidates "")
    if(DEFINED ENV{QT_ROOT})
        list(APPEND _qt_prefix_candidates "$ENV{QT_ROOT}")
    endif()
    if(WIN32)
        list(APPEND _qt_prefix_candidates "$ENV{HOME}/Qt/6.8.3/msvc2022_64")
    else()
        list(APPEND _qt_prefix_candidates
            "$ENV{HOME}/Qt/6.8.3/gcc_64"
            "$ENV{HOME}/Qt/6.8.3/gcc_arm64"
            "/usr/lib/aarch64-linux-gnu/cmake"
            "/usr/lib/cmake"
            "/usr/local/lib/cmake")
    endif()

    foreach(_qt_prefix IN LISTS _qt_prefix_candidates)
        if(_qt_prefix AND EXISTS "${_qt_prefix}")
            list(APPEND CMAKE_PREFIX_PATH "${_qt_prefix}")
        endif()
    endforeach()
endif()

project(Face_reco VERSION 0.1 LANGUAGES CXX)
include(CTest)
option(FACE_RECO_BUILD_TESTS "Build Face_reco tests" ON)
enable_testing()
# 平台特定编译选项
if(MSVC)
    add_compile_options(/Zc:__cplusplus /utf-8)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- 1. 基础配置 ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# --- 2. 路径定义 ---
set(COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common")
set(SRC_DIR "${COMMON_DIR}/src")
set(INCLUDE_DIR "${COMMON_DIR}/include")

# ONNX Runtime 路径配置 - 支持跨平台
# 优先级：CMake 参数 (ORT_ROOT) > 环境变量 (ORT_ROOT) > 默认路径
if(NOT DEFINED ORT_ROOT)
    if(DEFINED ENV{ORT_ROOT})
        set(ORT_ROOT "$ENV{ORT_ROOT}")
    elseif(WIN32)
        set(ORT_ROOT "F:/tools/CppTool/Other_Libs/onnxruntime-win-x64-gpu-1.23.2")
    else()
        set(ORT_ROOT "/usr/local/onnxruntime")
    endif()
endif()

# 检查 ONNX Runtime 头文件
if(NOT EXISTS "${ORT_ROOT}/include/onnxruntime_cxx_api.h")
    if(NOT EXISTS "${ORT_ROOT}/include/onnxruntime/core/session/onnxruntime_cxx_api.h")
        message(WARNING "ORT Header not found at ${ORT_ROOT}. Please set ORT_ROOT environment variable.")
    endif()
endif()

set(ORT_CUDA_ROOT "${ORT_ROOT}")

# --- 3. 查找依赖包 ---
# 关键：这里必须包含 Gui 和 Core，否则 QImage 报错
find_package(Qt6 6.4 REQUIRED COMPONENTS Quick Gui Core)
find_package(Boost REQUIRED COMPONENTS system)
find_package(yaml-cpp REQUIRED)
find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    videoio
    dnn
    calib3d
    highgui
)

find_package(unofficial-sqlite3 CONFIG QUIET)
if(unofficial-sqlite3_FOUND)
    set(FACE_RECO_SQLITE_TARGET unofficial::sqlite3::sqlite3)
else()
    find_package(SQLite3 REQUIRED)
    set(FACE_RECO_SQLITE_TARGET SQLite::SQLite3)
endif()

# --- 3.1 查找 ONNX Runtime ---
find_path(ONNXRUNTIME_INCLUDE_DIR 
    NAMES onnxruntime_cxx_api.h
    PATHS ${ORT_ROOT}/include
    PATH_SUFFIXES onnxruntime
)

# 尝试多个可能的库文件名
find_library(ONNXRUNTIME_LIBRARY
    NAMES onnxruntime onnxruntime_gpu
    PATHS ${ORT_ROOT}/lib
    PATH_SUFFIXES lib lib64
)

if(NOT ONNXRUNTIME_INCLUDE_DIR)
    message(FATAL_ERROR "ONNX Runtime header not found! Set ORT_ROOT environment variable or pass -DORT_ROOT=... to cmake.")
endif()

if(NOT ONNXRUNTIME_LIBRARY)
    message(FATAL_ERROR "ONNX Runtime library not found! Set ORT_ROOT environment variable or pass -DORT_ROOT=... to cmake.")
endif()

message(STATUS "ONNX Runtime found at: ${ORT_ROOT}")

# --- 4. 定义核心静态库 (FaceRecoCore) ---
# 所有的业务逻辑、算法、相机控制都放在这里编译
add_library(FaceRecoCore STATIC
    "${SRC_DIR}/Config_Loader.cpp"
    
    "${SRC_DIR}/Algorithm/FaceEngine.cpp"
    "${SRC_DIR}/Algorithm/SCRFD.cpp"
    "${SRC_DIR}/Algorithm/w600k_mbf.cpp"
    "${SRC_DIR}/Algorithm/2d106det.cpp"
    "${SRC_DIR}/Algorithm/MiniFASNetV2.cpp"
    "${SRC_DIR}/Algorithm/ModelRunner.cpp"

    "${SRC_DIR}/VideoStream/Cameras.cpp"
    "${SRC_DIR}/VideoStream/VideoStreamCreater.cpp"
    "${SRC_DIR}/Qt/Videostream.cpp"
    "${SRC_DIR}/Web/FaceUploader.cpp"

    "${SRC_DIR}/DataBase/RecordSQLite.cpp"
    # 如果你把 FaceRecoBackend 写成了 .cpp，也要加在这里
    # "${SRC_DIR}/FaceRecoBackend.cpp" 
)

# 核心库的头文件路径
target_include_directories(FaceRecoCore PUBLIC
    ${INCLUDE_DIR}
    "${INCLUDE_DIR}/Algorithm"
    "${INCLUDE_DIR}/VideoStream"
    "${INCLUDE_DIR}/Web"
    "${INCLUDE_DIR}/Database"
    "${INCLUDE_DIR}/Qt"
    ${OpenCV_INCLUDE_DIRS}
    ${ONNXRUNTIME_INCLUDE_DIR}
)

# 核心库依赖的第三方库
target_link_libraries(FaceRecoCore PUBLIC
    Qt6::Core
    Qt6::Gui    
    Qt6::Quick  # 算法里如果用了 QImage，这里必须链接 Gui
    yaml-cpp::yaml-cpp
    ${OpenCV_LIBS}
    ${ONNXRUNTIME_LIBRARY}
    Boost::boost Boost::system
    ${FACE_RECO_SQLITE_TARGET}
)

# --- 5. 定义可执行文件 (appFace_reco) ---
# Executable 只包含 main.cpp (入口)，不要重复包含上面的 cpp 文件！

# Windows 需要 .rc 文件，Linux 不需要
if(WIN32)
    set(APP_RESOURCES "config/icon/app.rc")
else()
    set(APP_RESOURCES "")
endif()

qt_add_executable(appFace_reco
    MANUAL_FINALIZATION
    "${INCLUDE_DIR}/Qt/FaceRecoBackend.h"
    "${SRC_DIR}/main.cpp"
    ${APP_RESOURCES}
)

# 添加 QML 模块
qt_add_qml_module(appFace_reco
    URI Face_reco
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES 
     "common/qml/Main.qml"
     "common/qml/components/NavButton.qml"
     "common/qml/components/VideoMonitor.qml"
     "common/qml/components/Selector.qml"
)

# --- 6. 链接可执行文件 ---
target_include_directories(appFace_reco PRIVATE ${INCLUDE_DIR} "${INCLUDE_DIR}/Qt")

target_link_libraries(appFace_reco PRIVATE
    FaceRecoCore  # <--- 必须链接你上面定义的库！
    Qt6::Core
    Qt6::Quick    # QML 引擎
    Qt6::Gui      # QImage 依赖
)

# --- 7. 安装与收尾 ---

# Linux 下设置 RPATH，避免运行时找不到库
if(UNIX AND NOT APPLE)
    set_target_properties(appFace_reco PROPERTIES
        INSTALL_RPATH "$ORIGIN/../lib"
        BUILD_WITH_INSTALL_RPATH FALSE
    )
endif()

install(TARGETS appFace_reco
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
)

qt_finalize_executable(appFace_reco)

if(FACE_RECO_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test")
    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        find_package(GTest QUIET)
    endif()
    if(NOT GTest_FOUND)
        message(WARNING "GTest not found, skip building tests")
    else()
        enable_testing()
        add_subdirectory(test)
    endif()
endif()
