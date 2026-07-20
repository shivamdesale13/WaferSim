cmake_minimum_required(VERSION 3.16)
project(WaferSim CXX)

# We want a specific, modern C++ standard rather than whatever the compiler
# defaults to, so the code behaves the same on any machine that builds it.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenCV ships its own CMake config, so find_package can locate it via the
# same Homebrew install `brew list opencv` showed us.
find_package(OpenCV REQUIRED)

add_executable(wafersim
    src/main.cpp
    src/WaferGenerator.cpp
    src/SensorModel.cpp
    src/DefectDetector.cpp
)

# Give our executable the OpenCV headers and libraries it needs to compile
# and link against (cv::Mat, image write functions, etc.).
target_include_directories(wafersim PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(wafersim PRIVATE ${OpenCV_LIBS})
