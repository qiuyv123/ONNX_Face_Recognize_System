# test/CMakeLists.txt

# 1. 添加测试执行文件
add_executable(Inference_test
    Inference_test.cpp
)

add_executable(VideoStream_test
    Video_test.cpp
)

add_executable(Web_test
    Web_test.cpp
)

# 2. 链接逻辑库和 Gtest
target_link_libraries(Inference_test PRIVATE
    FaceRecoCore # 你的业务逻辑
    GTest::gtest
    GTest::gtest_main
)

target_link_libraries(VideoStream_test PRIVATE
    FaceRecoCore # 你的业务逻辑
    GTest::gtest
    GTest::gtest_main
)

target_link_libraries(Web_test PRIVATE
    FaceRecoCore # 你的业务逻辑
    GTest::gtest
    GTest::gtest_main
)

# 3. 关键：让 VS Code 发现测试
include(GoogleTest)
gtest_discover_tests(Inference_test)
gtest_discover_tests(VideoStream_test)
gtest_discover_tests(Web_test)