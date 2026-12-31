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

#ifndef TINYASR_ROS__TINYASR_NODE_HPP
#define TINYASR_ROS__TINYASR_NODE_HPP

#include <memory>

#include <std_srvs/srv/empty.hpp>

#include "audio_common_msgs/msg/audio_stamped.hpp"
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
  rclcpp::Subscription<audio_common_msgs::msg::AudioStamped>::SharedPtr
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
   * @param msg A shared pointer to the received AudioStamped message.
   */
  void vad_callback(const audio_common_msgs::msg::AudioStamped::SharedPtr msg);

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
      std::shared_ptr<audio_common_msgs::srv::SetLanguage::Response> response);
};

} // namespace tinyasr_ros

#endif // TINYASR_ROS__TINYASR_NODE_HPP
