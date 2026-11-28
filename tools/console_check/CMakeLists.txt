# Builds component.cpp + SilKit_Endpoint.h without ROS2. FE_SiL_Core headers come from
# STANDIN_CORE_DIR (the stand-ins in standin_core/) unless you point it at your real core/.
cmake_minimum_required(VERSION 3.16)
project(console_check LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
find_package(SilKit REQUIRED CONFIG)
set(EXAMPLE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(STANDIN_CORE_DIR ${EXAMPLE_ROOT}/standin_core CACHE PATH "Folder with Core_Component.h etc.")
set(COMP_DIR ${EXAMPLE_ROOT}/FE_SiL_Core/components/bus_frame_bridge)
add_executable(console_check console_main.cpp stubs_check.cpp ${COMP_DIR}/component.cpp)
target_include_directories(console_check PRIVATE
    ${COMP_DIR}
    ${STANDIN_CORE_DIR}
    ${EXAMPLE_ROOT}/FE_SiL_Core/core/frameworks/SILKIT
    ${EXAMPLE_ROOT}/FE_SiL_Core/core/interfaces
    ${EXAMPLE_ROOT}/FE_SiL_Core/components/sim_gateway/platforms)
target_compile_options(console_check PRIVATE -Wall -Wextra)
target_link_libraries(console_check SilKit::SilKit)
