cmake_minimum_required(VERSION 3.10)
project(DocCreatorExamples)

# Find required packages
find_package(OpenCV REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Core)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/framework/src)
include_directories(${OpenCV_INCLUDE_DIRS})

# Add the fake document detection example
add_executable(fake_document_detection_example 
    fake_document_detection_example.cpp
)

# Link libraries
target_link_libraries(fake_document_detection_example 
    DocCreatorFramework
    ${OpenCV_LIBS}
)

# Set install directory
install(TARGETS fake_document_detection_example 
    RUNTIME DESTINATION bin
)