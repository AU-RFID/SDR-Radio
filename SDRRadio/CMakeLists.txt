# Intialization

cmake_minimum_required(VERSION 3.8)
project("SDRRadio")
add_executable(SDRRadio "SDRRadio.cpp" "SDRRadio.h")
target_compile_features(SDRRadio PRIVATE cxx_std_17)

# Dependencies

set(UHD_ROOT "C:/Program Files/UHD")
set(BOOST_ROOT "C:/local/boost_1_72_0")
set(BOOST_LIB "${BOOST_ROOT}/lib64-msvc-14.2")

target_include_directories(SDRRadio PRIVATE
    "${UHD_ROOT}/include"
    "${BOOST_ROOT}"
)

target_link_libraries(SDRRadio PRIVATE
    "${UHD_ROOT}/lib/uhd.lib"
    "${BOOST_LIB}/boost_system-vc142-mt-x64-1_72.lib"
    "${BOOST_LIB}/libboost_date_time-vc142-mt-x64-1_72.lib"
)