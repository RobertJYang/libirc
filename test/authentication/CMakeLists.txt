cmake_minimum_required(VERSION 3.27)
# 项目名称、版本和默认使用C++语言
project(authentication_test)
file(GLOB_RECURSE CPP_FILES "*.cpp")

add_executable(${PROJECT_NAME} main.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_SOURCE_DIR}\\src\\")
target_link_libraries(${PROJECT_NAME} libssl libcrypto irc)