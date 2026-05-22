cmake_minimum_required(VERSION 3.20)
project(FaceLockCpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs objdetect dnn)

add_executable(facelock_cpp
    src/main.cpp
    src/face_engine.cpp
    src/http_server.cpp
    src/registry.cpp
    src/storage.cpp
    src/util.cpp
)

target_include_directories(facelock_cpp PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(facelock_cpp PRIVATE ${OpenCV_LIBS})

if (WIN32)
    target_link_libraries(facelock_cpp PRIVATE ws2_32)
endif()
