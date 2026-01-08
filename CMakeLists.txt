cmake_minimum_required(VERSION 3.16)


set(VCPKG_TARGET_TRIPLET "x64-mingw-dynamic" CACHE STRING "" FORCE)
set(VCPKG_HOST_TRIPLET "x64-mingw-dynamic" CACHE STRING "" FORCE)

set(CMAKE_SIZEOF_VOID_P 8)

include("F:/tools/CppTool/vcpkg/scripts/buildsystems/vcpkg.cmake")

project(Face_reco VERSION 0.1 LANGUAGES CXX)



set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)


set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common/src")
set(QML_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common/qml")
set(INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common/include")
set(COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common/")

find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(Qt6 REQUIRED COMPONENTS Quick Gui)
find_package(Boost)
find_package(Boost REQUIRED COMPONENTS system) # Asio 建议配合 system 库
find_package(yaml-cpp CONFIG REQUIRED)
find_package(OpenCV REQUIRED)



qt_add_executable(appFace_reco
    ${SRC_DIR}/main.cpp
)

target_include_directories(appFace_reco PRIVATE 
    "common/include"
    ${OpenCV_INCLUDE_DIRS}
)

qt_add_qml_module(appFace_reco
    URI Face_reco
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES "common/qml/Main.qml"
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appFace_reco PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appFace_reco
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appFace_reco
    PRIVATE Qt6::Quick Qt6::Gui
    PRIVATE Boost::boost Boost::system
    PRIVATE yaml-cpp::yaml-cpp
    ${OpenCV_LIBS}
)

include(GNUInstallDirs)
install(TARGETS appFace_reco
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
