# Copyright (c) 2026 Miguel Ángel González Santamarta
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 3.10)
project(tinyasr_ros)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(audio_common_msgs REQUIRED)
find_package(tinyasr_msgs REQUIRED)
find_package(tinyasr_vendor REQUIRED)
find_package(onnxruntime_vendor REQUIRED)
find_package(tinyasr_hfhub_vendor REQUIRED)
find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)
find_library(PORTAUDIO_LIB portaudio REQUIRED)

include_directories(
  include
  ${tinyasr_vendor_INCLUDE_DIRS}
  ${PORTAUDIO_INCLUDE_DIR}
)

# tinyasr_node
add_executable(tinyasr_node
  src/tinyasr_main.cpp
  src/tinyasr_ros/tinyasr_node.cpp
  src/tinyasr_ros/tinyasr_base_node.cpp
  src/tinyasr_ros/tinyasr.cpp
  src/tinyasr_utils/logs.cpp
  src/tinyasr_utils/download_model.cpp
)
target_link_libraries(tinyasr_node
  rclcpp::rclcpp
  rclcpp_lifecycle::rclcpp_lifecycle
  ${tinyasr_vendor_LIBRARIES}
  tinyasr_hfhub_vendor::hfhub
  ZLIB::ZLIB
  Threads::Threads
  ${CMAKE_DL_LIBS}
  m
  ${std_msgs_TARGETS}
  ${std_srvs_TARGETS}
  ${tinyasr_msgs_TARGETS}
)

# tinyasr_server_node
add_executable(tinyasr_server_node
  src/tinyasr_server_main.cpp
  src/tinyasr_ros/tinyasr_server_node.cpp
  src/tinyasr_ros/tinyasr_base_node.cpp
  src/tinyasr_ros/tinyasr.cpp
  src/tinyasr_utils/logs.cpp
  src/tinyasr_utils/download_model.cpp
)
target_link_libraries(tinyasr_server_node
  rclcpp::rclcpp
  rclcpp_action::rclcpp_action
  rclcpp_lifecycle::rclcpp_lifecycle
  ${tinyasr_vendor_LIBRARIES}
  tinyasr_hfhub_vendor::hfhub
  ZLIB::ZLIB
  Threads::Threads
  ${CMAKE_DL_LIBS}
  m
  ${std_msgs_TARGETS}
  ${std_srvs_TARGETS}
  ${tinyasr_msgs_TARGETS}
)

# silero_vad_node
add_executable(silero_vad_node
  src/silero_vad_main.cpp
  src/silero_vad/silero_vad_node.cpp
  src/silero_vad/frame_buffer.cpp
  src/silero_vad/vad_iterator.cpp
  src/silero_vad/timestamp.cpp
  src/tinyasr_utils/logs.cpp
  src/tinyasr_utils/download_model.cpp
)
target_link_libraries(silero_vad_node
  ${PORTAUDIO_LIB}
  rclcpp::rclcpp
  rclcpp_lifecycle::rclcpp_lifecycle
  onnxruntime::onnxruntime
  tinyasr_hfhub_vendor::hfhub
  ZLIB::ZLIB
  ${std_msgs_TARGETS}
  ${std_srvs_TARGETS}
  ${audio_common_msgs_TARGETS}
)

# Emit DT_RPATH instead of DT_RUNPATH so the ONNX Runtime directory chosen at
# build time (onnxruntime_vendor) is searched before LD_LIBRARY_PATH. Without
# this, another libonnxruntime.so.1 earlier in LD_LIBRARY_PATH is loaded and
# the node fails at startup with "version `VERS_1.24.3' not found".
target_link_options(silero_vad_node PRIVATE "-Wl,--disable-new-dtags")

# Export dependencies
ament_export_dependencies(tinyasr_vendor)
ament_export_dependencies(onnxruntime_vendor)

# Install
install(TARGETS
  tinyasr_node
  DESTINATION lib/${PROJECT_NAME}
)

install(TARGETS
  tinyasr_server_node
  DESTINATION lib/${PROJECT_NAME}
)

install(TARGETS
  silero_vad_node
  DESTINATION lib/${PROJECT_NAME}
)

# TEST
if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_frame_buffer
    test/test_frame_buffer.cpp
    src/silero_vad/frame_buffer.cpp)
  target_include_directories(test_frame_buffer PRIVATE include)

  ament_add_gtest(test_json
    test/test_json.cpp)
  target_include_directories(test_json PRIVATE include)

  find_package(ament_cmake_clang_format REQUIRED)
  ament_clang_format(CONFIG_FILE .clang-format)
endif()

ament_package()
