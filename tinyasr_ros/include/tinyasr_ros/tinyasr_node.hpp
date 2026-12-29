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

#ifndef TINYASR_ROS__TINYASR_NODE_HPP
#define TINYASR_ROS__TINYASR_NODE_HPP

#include <memory>

#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_srvs/srv/empty.hpp>

#include "audio_common_msgs/msg/transcription.hpp"
#include "audio_common_msgs/srv/set_init_prompt.hpp"
#include "audio_common_msgs/srv/set_language.hpp"
#include "tinyasr_ros/tinyasr_base_node.hpp"

namespace tinyasr_ros {

/**
 * @class TinyASRNode
 * @brief A ROS 2 node that extends TinyASRBaseNode to handle transcription
 * functionality.
 */
class TinyASRNode : public TinyASRBaseNode {

public:
  /**
   * @brief Constructs a TinyASRNode instance.
   */
  TinyASRNode();

  /**
   * @brief Activates ROS 2 interfaces such as publishers, subscriptions, and
   * services.
   */
  void activate_ros_interfaces() override;

  /**
   * @brief Deactivates ROS 2 interfaces by resetting and clearing publishers,
   * subscriptions, and services.
   */
  void deactivate_ros_interfaces() override;

private:
  /// Publisher for transcription messages.
  rclcpp::Publisher<audio_common_msgs::msg::Transcription>::SharedPtr
      publisher_;

  /// Subscription for voice activity detection (VAD) data.
  rclcpp::Subscription<std_msgs::msg::Float32MultiArray>::SharedPtr
      subscription_;

  /// Service for setting the initial transcription prompt.
  rclcpp::Service<audio_common_msgs::srv::SetInitPrompt>::SharedPtr
      set_init_prompt_service_;

  /// Service for resetting the initial transcription prompt.
  rclcpp::Service<std_srvs::srv::Empty>::SharedPtr reset_init_prompt_service_;

  /// Service for setting the transcription language.
  rclcpp::Service<audio_common_msgs::srv::SetLanguage>::SharedPtr
      set_language_service_;

  /**
   * @brief Callback for processing voice activity detection (VAD) messages.
   *
   * @param msg A shared pointer to the received Float32MultiArray message.
   */
  void vad_callback(const std_msgs::msg::Float32MultiArray::SharedPtr msg);

  /**
   * @brief Callback for the SetInitPrompt service.
   *
   * @param request Shared pointer to the request containing the initial prompt
   * text.
   * @param response Shared pointer to the response indicating success.
   */
  void set_init_prompt_service_callback(
      const std::shared_ptr<audio_common_msgs::srv::SetInitPrompt::Request>
          request,
      std::shared_ptr<audio_common_msgs::srv::SetInitPrompt::Response>
          response);

  /**
   * @brief Callback for the ResetInitPrompt service.
   *
   * @param request Shared pointer to the Empty request (unused).
   * @param response Shared pointer to the Empty response (unused).
   */
  void reset_init_prompt_service_callback(
      const std::shared_ptr<std_srvs::srv::Empty::Request> request,
      std::shared_ptr<std_srvs::srv::Empty::Response> response);

  /**
   * @brief Callback for the SetLanguage service.
   *
   * @param request Shared pointer to the request containing the language.
   * @param response Shared pointer to the response indicating success.
   */
  void set_language_service_callback(
      const std::shared_ptr<audio_common_msgs::srv::SetLanguage::Request>
          request,
      std::shared_ptr<audio_common_msgs::srv::SetLanguage::Response>
          response);
};

} // namespace tinyasr_ros

#endif // TINYASR_ROS__TINYASR_NODE_HPP
