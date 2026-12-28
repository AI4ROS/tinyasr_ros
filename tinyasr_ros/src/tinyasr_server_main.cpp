// Copyright (c) 2026 Miguel Ángel González Santamarta
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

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
