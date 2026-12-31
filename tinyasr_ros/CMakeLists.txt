# Copyright (c) 2026 Miguel Ángel González Santamarta
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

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
find_package(audio_common_dsp REQUIRED)
find_package(tinyasr_vendor REQUIRED)
find_package(huggingface_hub_cpp REQUIRED)
find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)

include_directories(
  include
  ${tinyasr_vendor_INCLUDE_DIRS}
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
  huggingface_hub_cpp::huggingface_hub_cpp
  ZLIB::ZLIB
  Threads::Threads
  ${CMAKE_DL_LIBS}
  m
  ${std_msgs_TARGETS}
  ${std_srvs_TARGETS}
  ${audio_common_msgs_TARGETS}
  audio_common_dsp::audio_common_dsp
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
  huggingface_hub_cpp::huggingface_hub_cpp
  ZLIB::ZLIB
  Threads::Threads
  ${CMAKE_DL_LIBS}
  m
  ${std_msgs_TARGETS}
  ${std_srvs_TARGETS}
  ${audio_common_msgs_TARGETS}
  audio_common_dsp::audio_common_dsp
)

# Export dependencies
ament_export_dependencies(tinyasr_vendor)

# Install
install(TARGETS
  tinyasr_node
  DESTINATION lib/${PROJECT_NAME}
)

install(TARGETS
  tinyasr_server_node
  DESTINATION lib/${PROJECT_NAME}
)

# TEST
if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_json
    test/test_json.cpp)
  target_include_directories(test_json PRIVATE include)
endif()

ament_package()
