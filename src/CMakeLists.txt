cmake_minimum_required(VERSION 3.15)
# libirc API库
project(irc)
file(GLOB CPP_FILES "*.cpp") 
add_library(${PROJECT_NAME} STATIC ${CPP_FILES})