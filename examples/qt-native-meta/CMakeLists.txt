cmake_minimum_required(VERSION 3.28)
project(qt_native_meta LANGUAGES CXX)

find_package(gcpp REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core CorePrivate)

add_executable(app main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES qtmeta.cppm)
target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(app PRIVATE gcpp::gcpp)
# Only the native version uses Qt: QMetaObjectBuilder is in Qt's private headers.
target_native_link_libraries(app PRIVATE Qt6::Core Qt6::CorePrivate)
