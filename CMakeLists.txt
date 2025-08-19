cmake_minimum_required(VERSION 3.27)
set(PROJECT_NAME ConcurrencySamples)
project(${PROJECT_NAME} VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)

set(SOURCES src/main.cpp)

add_executable(${PROJECT_NAME} ${SOURCES})