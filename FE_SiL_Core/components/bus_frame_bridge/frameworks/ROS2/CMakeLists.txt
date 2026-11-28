# bus_frame_bridge / frameworks/ROS2
# NOTE: written from the FE_SiL_Core notes, not from your real file. Copy the include
# paths and install rules from an existing frameworks/ROS2/CMakeLists.txt and add the
# SilKit lines marked NEW.
cmake_minimum_required(VERSION 3.16)
project(bus_frame_bridge LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)
find_package(std_srvs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(ros2_interfaces REQUIRED)
find_package(SilKit REQUIRED CONFIG)          # NEW: pass -DSilKit_DIR=<install>/lib/cmake/SilKit if not found

set(FE_SIL_CORE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../..)   # FE_SiL_Core/

add_executable(bus_frame_bridge
    ROS2_node.cpp
    ../../component.cpp)

target_include_directories(bus_frame_bridge PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../..                    # component.h
    ${FE_SIL_CORE_ROOT}/core                             # Core_Component.h ... (path inferred)
    ${FE_SIL_CORE_ROOT}/core/frameworks/ROS2             # Core_ROS2.h (path inferred)
    ${FE_SIL_CORE_ROOT}/core/frameworks/SILKIT           # NEW: SilKit_Endpoint.h, connectors/*Connector.h
    ${FE_SIL_CORE_ROOT}/core/interfaces)                 # NEW: BusFrame.h

ament_target_dependencies(bus_frame_bridge rclcpp rclcpp_lifecycle std_srvs std_msgs ros2_interfaces)
target_link_libraries(bus_frame_bridge SilKit::SilKit)  # NEW

install(TARGETS bus_frame_bridge DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})
ament_package()
