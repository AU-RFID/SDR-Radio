cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("SDRRadio")

# Add source to this project's executable.
add_executable (SDRRadio "SDRRadio.cpp" "SDRRadio.h")

# Set C++ standard
if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET SDRRadio PROPERTY CXX_STANDARD 20)
endif()

# Include directories
target_include_directories(SDRRadio PRIVATE
    "C:/Program Files/UHD/include"
    "C:/local/boost_1_72_0"
)

# Library directories
link_directories(
    "C:/Program Files/UHD/lib"
    "C:/local/boost_1_72_0/lib64-msvc-14.2"
)

# Link libraries
target_link_libraries(SDRRadio PRIVATE
    "uhd.lib"
    "boost_system-vc142-mt-x64-1_72.lib"
)