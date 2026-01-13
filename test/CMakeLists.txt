
add_executable(yaml_prase_test
    ${SRC_DIR}/Config_Loader.cpp
    ${SRC_DIR}/Algorithm/Cameras.cpp
)

# 2. 告诉编译器去哪里找头文件 (Config_Loader.h 在 common/include 里)
# 这一步非常重要，否则编译器会报 "Config_Loader.h: No such file or directory"
target_include_directories(yaml_prase_test PRIVATE
    ${INCLUDE_DIR}
    "${INCLUDE_DIR}/Algorithm"
)

# 3. 链接库文件
# 就像你说的，因为 Config_Loader 用到了 yaml-cpp，所以必须链接它
target_link_libraries(yaml_prase_test PRIVATE
    yaml-cpp::yaml-cpp
)