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

#ifndef TINYASR_ROS__TINYASR_SERVER_NODE_HPP
#define TINYASR_ROS__TINYASR_SERVER_NODE_HPP

#include <condition_variable>
#include <memory>
#include <mutex>

#include <rclcpp_action/rclcpp_action.hpp>
#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_srvs/srv/set_bool.hpp>

#include "tinyasr_msgs/action/stt.hpp"
#include "tinyasr_msgs/msg/transcription.hpp"
#include "tinyasr_ros/tinyasr_base_node.hpp"

namespace tinyasr_ros {

/**
 * @class TinyASRServerNode
 * @brief A node providing speech-to-text (STT) functionality using tinyasr and
 * Silero VAD.
 */
class TinyASRServerNode : public TinyASRBaseNode {

  using STT = tinyasr_msgs::action::STT;
  using GoalHandleSTT = rclcpp_action::ServerGoalHandle<STT>;

public:
  /**
   * @brief Constructor for the TinyASRServerNode class.
   */
  TinyASRServerNode();

  /**
   * @brief Activates ROS interfaces including subscriptions, action servers,
   * and clients.
   */
  void activate_ros_interfaces() override;

  /**
   * @brief Deactivates ROS interfaces by releasing subscriptions, action
   * servers, and clients.
   */
  void deactivate_ros_interfaces() override;

protected:
  /**
   * @brief Enables or disables Silero VAD.
   * @param enable If true, enables Silero VAD; otherwise, disables it.
   */
  void enable_silero(bool enable);

private:
  /// The transcription message containing the converted text.
  tinyasr_msgs::msg::Transcription transcription_msg;

  /// Whether a VAD result has been received for the active goal.
  bool transcription_received;

  /// Mutex for synchronizing access to the transcription message.
  std::mutex transcription_mutex;

  /// Condition variable for waiting on transcription updates.
  std::condition_variable transcription_cond;

  /// Handle for the active STT goal.
  std::shared_ptr<GoalHandleSTT> goal_handle_;

  /// Subscription to receive VAD data.
  rclcpp::Subscription<std_msgs::msg::Float32MultiArray>::SharedPtr
      subscription_;

  /// Client to enable or disable Silero VAD.
  rclcpp::Client<std_srvs::srv::SetBool>::SharedPtr enable_silero_client_;

  /// Action server for handling STT requests.
  rclcpp_action::Server<STT>::SharedPtr action_server_;

  /**
   * @brief Callback for processing VAD data.
   * @param msg The incoming VAD data message.
   */
  void vad_callback(const std_msgs::msg::Float32MultiArray::SharedPtr msg);

  /**
   * @brief Executes the STT goal.
   * @param goal_handle The goal handle representing the active STT request.
   */
  void execute(const std::shared_ptr<GoalHandleSTT> goal_handle);

  /**
   * @brief Handles an incoming goal request.
   * @param uuid The unique identifier of the goal.
   * @param goal The goal details.
   * @return Response indicating whether the goal is accepted or rejected.
   */
  rclcpp_action::GoalResponse
  handle_goal(const rclcpp_action::GoalUUID &uuid,
              std::shared_ptr<const STT::Goal> goal);

  /**
   * @brief Handles a cancellation request for an active goal.
   * @param goal_handle The handle of the goal to be canceled.
   * @return Response indicating whether the cancellation is accepted.
   */
  rclcpp_action::CancelResponse
  handle_cancel(const std::shared_ptr<GoalHandleSTT> goal_handle);

  /**
   * @brief Handles acceptance of a goal and starts execution.
   * @param goal_handle The handle of the accepted goal.
   */
  void handle_accepted(const std::shared_ptr<GoalHandleSTT> goal_handle);
};

} // namespace tinyasr_ros

#endif // TINYASR_ROS__TINYASR_SERVER_NODE_HPP
