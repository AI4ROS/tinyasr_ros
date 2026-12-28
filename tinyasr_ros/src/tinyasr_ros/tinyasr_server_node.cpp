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

#include <memory>
#include <thread>

#include "tinyasr_ros/tinyasr_server_node.hpp"

using namespace tinyasr_ros;
using std::placeholders::_1;
using std::placeholders::_2;

TinyASRServerNode::TinyASRServerNode()
    : TinyASRBaseNode(), transcription_received(false) {
  RCLCPP_INFO(this->get_logger(), "TinyASRServer node started");
}

void TinyASRServerNode::activate_ros_interfaces() {
  this->enable_silero_client_ =
      this->create_client<std_srvs::srv::SetBool>("enable_vad");

  this->subscription_ =
      this->create_subscription<std_msgs::msg::Float32MultiArray>(
          "vad", 10, std::bind(&TinyASRServerNode::vad_callback, this, _1));

  this->goal_handle_ = nullptr;
  this->action_server_ = rclcpp_action::create_server<STT>(
      this, "listen", std::bind(&TinyASRServerNode::handle_goal, this, _1, _2),
      std::bind(&TinyASRServerNode::handle_cancel, this, _1),
      std::bind(&TinyASRServerNode::handle_accepted, this, _1));
}

void TinyASRServerNode::deactivate_ros_interfaces() {

  this->enable_silero_client_.reset();
  this->enable_silero_client_ = nullptr;

  this->subscription_.reset();
  this->subscription_ = nullptr;

  this->action_server_.reset();
  this->action_server_ = nullptr;
}

void TinyASRServerNode::enable_silero(bool enable) {

  auto req = std::make_shared<std_srvs::srv::SetBool::Request>();
  req->data = enable;

  this->enable_silero_client_->wait_for_service();
  this->enable_silero_client_->async_send_request(req);
}

void TinyASRServerNode::vad_callback(
    const std_msgs::msg::Float32MultiArray::SharedPtr msg) {

  this->enable_silero(false);

  auto transcription = this->transcribe(msg->data);

  {
    std::lock_guard<std::mutex> lock(this->transcription_mutex);
    this->transcription_msg = transcription;
    this->transcription_received = true;
  }

  this->transcription_cond.notify_all();
}

rclcpp_action::GoalResponse
TinyASRServerNode::handle_goal(const rclcpp_action::GoalUUID &uuid,
                               std::shared_ptr<const STT::Goal> goal) {
  (void)uuid;
  (void)goal;

  if (this->goal_handle_ != nullptr && this->goal_handle_->is_active()) {
    return rclcpp_action::GoalResponse::REJECT;
  }

  return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse TinyASRServerNode::handle_cancel(
    const std::shared_ptr<GoalHandleSTT> goal_handle) {
  (void)goal_handle;

  RCLCPP_INFO(this->get_logger(), "Received request to cancel TinyASR node");
  this->enable_silero(false);
  this->transcription_cond.notify_all();

  return rclcpp_action::CancelResponse::ACCEPT;
}

void TinyASRServerNode::handle_accepted(
    const std::shared_ptr<GoalHandleSTT> goal_handle) {
  this->goal_handle_ = goal_handle;
  std::thread{std::bind(&TinyASRServerNode::execute, this, _1), goal_handle}
      .detach();
}

void TinyASRServerNode::execute(
    const std::shared_ptr<GoalHandleSTT> goal_handle) {

  // get goal data
  this->goal_handle_ = goal_handle;
  auto goal = goal_handle->get_goal();

  this->tinyasr->set_init_prompt(goal->prompt);

  auto result = std::make_shared<STT::Result>();
  {
    std::lock_guard<std::mutex> lock(this->transcription_mutex);
    this->transcription_msg.text.clear();
    this->transcription_received = false;
  }

  this->enable_silero(true);

  // wait for text
  {
    std::unique_lock<std::mutex> lock(this->transcription_mutex);
    while (!this->transcription_received && !goal_handle->is_canceling()) {
      this->transcription_cond.wait(lock);
    }
  }

  // reset
  this->tinyasr->reset_init_prompt();
  this->enable_silero(false);

  if (goal_handle->is_canceling()) {
    goal_handle->canceled(result);

  } else {
    result->transcription = this->transcription_msg;
    goal_handle->succeed(result);
  }
}
