# Intialization
cmake_minimum_required(VERSION 3.8)
project(SDRRadio)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)

set(BOOST_ROOT "C:/local/boost_1_88_0")
set(UHD_ROOT "C:/Program Files/UHD")

include_directories("C:/Program Files (x86)/kfr/include")
include_directories("C:/Program Files/UHD/include")
include_directories(${Boost_INCLUDE_DIR})

find_package(Boost REQUIRED COMPONENTS system date_time)
find_package(KFR CONFIG REQUIRED)

add_executable(SDRRadio src/SDRRadio.cpp)




# target_include_directories(SDRRadio PRIVATE
#     "${UHD_ROOT}/include"
#     "${BOOST_ROOT}"
# )
target_compile_options(SDRRadio PRIVATE /bigobj)
target_link_libraries(SDRRadio PRIVATE
    "${UHD_ROOT}/lib/uhd.lib"
    Boost::system
    Boost::date_time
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