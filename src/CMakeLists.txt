cmake_minimum_required(VERSION 3.27)
# libirc API库
project(irc)
file(GLOB_RECURSE CPP_FILES "*.cpp")
add_library(${PROJECT_NAME} STATIC ${CPP_FILES})