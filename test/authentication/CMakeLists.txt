cmake_minimum_required(VERSION 3.15)
# 项目名称、版本和默认使用C++语言
project(authentication_test)
set(CPP_FILES "demo.cpp")

add_executable(${PROJECT_NAME} ${CPP_FILES})
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_SOURCE_DIR}\\src\\")
target_link_libraries(${PROJECT_NAME} libssl libcrypto irc)