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

#ifndef TINYASR_ROS__TINYASR_BASE_NODE_HPP
#define TINYASR_ROS__TINYASR_BASE_NODE_HPP

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_lifecycle/lifecycle_node.hpp>

#include "audio_common_msgs/msg/transcription.hpp"
#include "tinyasr_ros/tinyasr.hpp"

namespace tinyasr_ros {

/**
 * @brief Alias for the CallbackReturn type from the LifecycleNodeInterface.
 *
 * This alias is used to simplify the code and improve readability.
 */
using CallbackReturn =
    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

/**
 * @class TinyASRBaseNode
 * @brief A ROS 2 Lifecycle Node for interfacing with the tinyasr speech-to-text
 * system.
 */
class TinyASRBaseNode : public rclcpp_lifecycle::LifecycleNode {

public:
  /**
   * @brief Constructs a new TinyASRBaseNode instance.
   */
  TinyASRBaseNode();

  /**
   * @brief Configures the node during its lifecycle.
   *
   * @param state The current state of the lifecycle node.
   * @return CallbackReturn indicating success or failure.
   */
  rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
  on_configure(const rclcpp_lifecycle::State &state);

  /**
   * @brief Activates the node during its lifecycle.
   *
   * @param state The current state of the lifecycle node.
   * @return CallbackReturn indicating success or failure.
   */
  rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
  on_activate(const rclcpp_lifecycle::State &state);

  /**
   * @brief Deactivates the node during its lifecycle.
   *
   * @param state The current state of the lifecycle node.
   * @return CallbackReturn indicating success or failure.
   */
  rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
  on_deactivate(const rclcpp_lifecycle::State &state);

  /**
   * @brief Cleans up resources during its lifecycle.
   *
   * @param state The current state of the lifecycle node.
   * @return CallbackReturn indicating success or failure.
   */
  rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
  on_cleanup(const rclcpp_lifecycle::State &state);

  /**
   * @brief Shuts down the node during its lifecycle.
   *
   * @param state The current state of the lifecycle node.
   * @return CallbackReturn indicating success or failure.
   */
  rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
  on_shutdown(const rclcpp_lifecycle::State &state);

  /**
   * @brief Activates ROS 2 interfaces specific to this node. To be implemented
   * in derived classes.
   */
  virtual void activate_ros_interfaces() {};

  /**
   * @brief Deactivates ROS 2 interfaces specific to this node. To be
   * implemented in derived classes.
   */
  virtual void deactivate_ros_interfaces() {};

protected:
  /// @brief The language for transcription (e.g., "en").
  std::string language;

  /// @brief Whether to select the language by tinyasr decoding confidence.
  bool detect_language;

  /// @brief Initial prompt mapped to tinyasr context biasing.
  std::string initial_prompt;

  /// @brief Context biasing score.
  float context_score;

  /// @brief Shared pointer to the tinyasr speech-to-text processor.
  std::shared_ptr<TinyASR> tinyasr;

  /**
   * @brief Transcribes a given audio input to text.
   *
   * @param audio A vector of floating-point audio samples.
   * @return A Transcription message containing the text and metadata.
   */
  audio_common_msgs::msg::Transcription
  transcribe(const std::vector<float> &audio);

  /**
   * @brief Checks whether the TinyASR instance is currently initialized.
   */
  bool has_tinyasr() const;

  /**
   * @brief Sets the context-biasing prompt on the TinyASR instance.
   * @return True when the instance exists and the prompt was applied.
   */
  bool set_tinyasr_prompt(const std::string &prompt);

  /**
   * @brief Clears the context-biasing prompt on the TinyASR instance.
   * @return True when the instance exists and the prompt was reset.
   */
  bool reset_tinyasr_prompt();

  /**
   * @brief Applies a language request to TinyASR.
   *
   * An empty language restores the configured default, "auto" enables
   * automatic language detection, and any other value selects a fixed
   * language.
   *
   * @param language Requested language.
   * @return True when the language request was applied.
   */
  bool set_tinyasr_language(const std::string &language);

private:
  /// @brief Synchronizes TinyASR access between callbacks and worker threads.
  mutable std::mutex tinyasr_mutex_;

  /// @brief Path to the uncompressed tinyasr recognizer model.
  std::string model_path_;

  /// @brief Path to the optional tinypar paragraph model.
  std::string para_model_path_;

  /// @brief Beam width for the full-context pass.
  int beam_size_;

  /// @brief Number of threads used by tinyasr.
  int n_threads_;
};

} // namespace tinyasr_ros

#endif // TINYASR_ROS__TINYASR_BASE_NODE_HPP
