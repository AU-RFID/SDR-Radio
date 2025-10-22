cmake_minimum_required(VERSION 3.8)
project(SDRRadio)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_BUILD_TYPE "Release")

set(Boost_DIR "C:/local/boost_1_88_0/stage/lib/cmake/Boost-1.88.0")
set(UHD_LIBRARIES "C:/Program Files/UHD/lib/uhd.lib")

include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories("C:/Program Files/UHD/include")
include_directories(${Boost_INCLUDE_DIR})

find_package(Boost CONFIG REQUIRED COMPONENTS thread)

add_executable(
    SDRRadio 
    src/sdr_radio.cc
    src/audio.cc
    src/device.cc
    src/filter.cc)

message(STATUS "Boost libs linked: ${Boost_LIBRARIES}")
target_compile_options(SDRRadio PRIVATE /bigobj)
target_link_libraries(SDRRadio PRIVATE
    ${UHD_LIBRARIES}
    ${Boost_LIBRARIES}

)