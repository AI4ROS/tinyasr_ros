// Copyright (c) 2026 Miguel Ángel González Santamarta
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "tinyasr_ros/tinyasr_server_node.hpp"

using namespace tinyasr_ros;

int main(int argc, char *argv[]) {
  rclcpp::init(argc, argv);

  auto node = std::make_shared<TinyASRServerNode>();
  CallbackReturn configure_result;
  node->configure(configure_result);
  if (configure_result != CallbackReturn::SUCCESS) {
    RCLCPP_ERROR(node->get_logger(), "Failed to configure TinyASR server node");
    rclcpp::shutdown();
    return 1;
  }

  CallbackReturn activate_result;
  node->activate(activate_result);
  if (activate_result != CallbackReturn::SUCCESS) {
    RCLCPP_ERROR(node->get_logger(), "Failed to activate TinyASR server node");
    rclcpp::shutdown();
    return 1;
  }

  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node->get_node_base_interface());
  executor.spin();

  rclcpp::shutdown();
  return 0;
}
