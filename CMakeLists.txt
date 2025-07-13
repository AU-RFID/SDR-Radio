# Intialization
cmake_minimum_required(VERSION 3.8)
project(SDRRadio)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_BUILD_TYPE "Release")

set(Boost_DIR "C:/local/boost_1_88_0/stage/lib/cmake/Boost-1.88.0")
set(UHD_LIBRARIES "C:/Program Files/UHD/lib/uhd.lib")

include_directories("C:/Program Files (x86)/kfr/include")
include_directories("C:/Program Files/UHD/include")
include_directories(${Boost_INCLUDE_DIR})

find_package(Boost CONFIG REQUIRED COMPONENTS thread)
find_package(KFR CONFIG REQUIRED)

add_executable(SDRRadio src/SDRRadio.cpp)

message(STATUS "Boost libs linked: ${Boost_LIBRARIES}")

target_compile_options(SDRRadio PRIVATE /bigobj)
target_link_libraries(SDRRadio PRIVATE
    ${UHD_LIBRARIES}
    ${Boost_LIBRARIES}
    kfr 
    kfr_dsp
)

# KFR

#add_subdirectory(kfr kfr-build-dir)
#target_link_libraries(SDRRadio PUBLIC
#    kfr
#    kfr_dsp
#    kfr_dft
#    kfr_io
#)