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

#include <chrono>
#include <exception>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

#include "audio_common_dsp/audio_converter.hpp"
#include "tinyasr_ros/tinyasr_server_node.hpp"

using namespace tinyasr_ros;
using std::placeholders::_1;
using std::placeholders::_2;

namespace {

constexpr std::chrono::milliseconds SERVICE_WAIT_TIMEOUT(1000);

} // namespace

TinyASRServerNode::TinyASRServerNode()
    : TinyASRBaseNode(), transcription_received(false), cancel_requested(false),
      stop_requested(false) {
  RCLCPP_INFO(this->get_logger(), "TinyASRServer node started");
}

TinyASRServerNode::~TinyASRServerNode() { this->stop_worker(); }

void TinyASRServerNode::activate_ros_interfaces() {
  {
    std::lock_guard<std::mutex> lock(this->transcription_mutex);
    this->transcription_received = false;
    this->cancel_requested = false;
    this->stop_requested = false;
  }
  {
    std::lock_guard<std::mutex> lock(this->goal_mutex);
    this->goal_handle_ = nullptr;
  }

  this->enable_silero_client_ =
      this->create_client<std_srvs::srv::SetBool>("enable_vad");

  this->subscription_ =
      this->create_subscription<audio_common_msgs::msg::AudioStamped>(
          "vad", 10, std::bind(&TinyASRServerNode::vad_callback, this, _1));

  this->action_server_ = rclcpp_action::create_server<STT>(
      this, "listen", std::bind(&TinyASRServerNode::handle_goal, this, _1, _2),
      std::bind(&TinyASRServerNode::handle_cancel, this, _1),
      std::bind(&TinyASRServerNode::handle_accepted, this, _1));
}

void TinyASRServerNode::deactivate_ros_interfaces() {
  this->stop_worker();
  {
    std::lock_guard<std::mutex> lock(this->transcription_mutex);
    this->transcription_msg = audio_common_msgs::msg::Transcription();
    this->transcription_received = false;
    this->cancel_requested = false;
  }
  {
    std::lock_guard<std::mutex> lock(this->goal_mutex);
    this->goal_handle_ = nullptr;
  }

  this->enable_silero_client_.reset();
  this->enable_silero_client_ = nullptr;

  this->subscription_.reset();
  this->subscription_ = nullptr;

  this->action_server_.reset();
  this->action_server_ = nullptr;
}

void TinyASRServerNode::stop_worker() {
  {
    std::lock_guard<std::mutex> lock(this->transcription_mutex);
    this->stop_requested = true;
  }
  this->transcription_cond.notify_all();

  if (this->worker_thread_.joinable() &&
      this->worker_thread_.get_id() != std::this_thread::get_id()) {
    this->worker_thread_.join();
  }
}

bool TinyASRServerNode::enable_silero(bool enable,
                                      std::chrono::milliseconds timeout) {

  if (!this->enable_silero_client_) {
    return false;
  }

  if (!this->enable_silero_client_->service_is_ready()) {
    if (timeout.count() <= 0 || !rclcpp::ok() ||
        !this->enable_silero_client_->wait_for_service(timeout)) {
      return false;
    }
  }

  if (!rclcpp::ok()) {
    return false;
  }

  auto req = std::make_shared<std_srvs::srv::SetBool::Request>();
  req->data = enable;
  this->enable_silero_client_->async_send_request(req);
  return true;
}

void TinyASRServerNode::vad_callback(
    const audio_common_msgs::msg::AudioStamped::SharedPtr msg) {

  this->enable_silero(false);

  std::vector<float> audio;
  try {
    audio = audio_common_dsp::AudioConverter::to_mono_float(
        msg->audio.audio_data, msg->audio.info.format,
        msg->audio.info.channels);
  } catch (const std::exception &e) {
    RCLCPP_ERROR(this->get_logger(), "Error while converting VAD audio: %s",
                 e.what());
    return;
  }

  auto transcription = this->transcribe(audio);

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

  std::lock_guard<std::mutex> lock(this->goal_mutex);
  if (this->goal_handle_ != nullptr && this->goal_handle_->is_active()) {
    return rclcpp_action::GoalResponse::REJECT;
  }
  if (!goal->grammar_config.grammar.empty()) {
    RCLCPP_WARN(this->get_logger(),
                "TinyASR does not support grammar constraints; rejecting goal");
    return rclcpp_action::GoalResponse::REJECT;
  }

  return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse TinyASRServerNode::handle_cancel(
    const std::shared_ptr<GoalHandleSTT> goal_handle) {
  (void)goal_handle;

  RCLCPP_INFO(this->get_logger(), "Received request to cancel TinyASR node");
  {
    std::lock_guard<std::mutex> lock(this->transcription_mutex);
    this->cancel_requested = true;
  }
  this->transcription_cond.notify_all();
  this->enable_silero(false);

  return rclcpp_action::CancelResponse::ACCEPT;
}

void TinyASRServerNode::handle_accepted(
    const std::shared_ptr<GoalHandleSTT> goal_handle) {

  if (this->worker_thread_.joinable()) {
    this->worker_thread_.join();
  }

  {
    std::lock_guard<std::mutex> lock(this->goal_mutex);
    this->goal_handle_ = goal_handle;
  }

  this->worker_thread_ =
      std::thread(&TinyASRServerNode::execute, this, goal_handle);
}

void TinyASRServerNode::execute(
    const std::shared_ptr<GoalHandleSTT> goal_handle) {

  auto goal = goal_handle->get_goal();
  auto result = std::make_shared<STT::Result>();
  bool prompt_changed = false;
  bool language_changed = false;

  auto restore_state = [&]() {
    if (prompt_changed) {
      this->set_tinyasr_prompt(this->initial_prompt);
      prompt_changed = false;
    }
    if (language_changed) {
      this->set_tinyasr_language("");
      language_changed = false;
    }
  };

  try {
    bool stopping = false;
    {
      std::lock_guard<std::mutex> lock(this->transcription_mutex);
      stopping = this->stop_requested;
      if (!stopping) {
        this->transcription_msg = audio_common_msgs::msg::Transcription();
        this->transcription_received = false;
        this->cancel_requested = false;
      }
    }

    if (stopping) {
      if (goal_handle->is_active()) {
        goal_handle->abort(result);
      }
      return;
    }

    if (!this->has_tinyasr()) {
      RCLCPP_ERROR(this->get_logger(),
                   "Cannot execute STT goal: TinyASR is not initialized");
      if (goal_handle->is_active()) {
        goal_handle->abort(result);
      }
      return;
    }

    if (!goal->prompt.empty()) {
      if (!this->set_tinyasr_prompt(goal->prompt)) {
        RCLCPP_ERROR(this->get_logger(), "Failed to set initial prompt");
        restore_state();
        if (goal_handle->is_active()) {
          goal_handle->abort(result);
        }
        return;
      }
      prompt_changed = true;
    }

    if (!goal->language.empty()) {
      if (!this->set_tinyasr_language(goal->language)) {
        RCLCPP_ERROR(this->get_logger(), "Failed to set language '%s'",
                     goal->language.c_str());
        restore_state();
        if (goal_handle->is_active()) {
          goal_handle->abort(result);
        }
        return;
      }
      language_changed = true;
    }

    if (!this->enable_silero(true, SERVICE_WAIT_TIMEOUT)) {
      RCLCPP_ERROR(this->get_logger(),
                   "Failed to enable Silero VAD: service /enable_vad is not "
                   "available");
      restore_state();
      bool cancelled = goal_handle->is_canceling();
      {
        std::lock_guard<std::mutex> lock(this->transcription_mutex);
        cancelled = cancelled || this->cancel_requested;
      }
      if (goal_handle->is_active()) {
        if (cancelled) {
          goal_handle->canceled(result);
        } else {
          goal_handle->abort(result);
        }
      }
      return;
    }

    // Wait for a transcription, cancellation, or shutdown/deactivation.
    {
      std::unique_lock<std::mutex> lock(this->transcription_mutex);
      this->transcription_cond.wait(lock, [this]() {
        return this->transcription_received || this->cancel_requested ||
               this->stop_requested;
      });
    }

    restore_state();
    this->enable_silero(false);

    bool cancelled = false;
    bool stopped = false;
    {
      std::lock_guard<std::mutex> lock(this->transcription_mutex);
      cancelled = this->cancel_requested || goal_handle->is_canceling();
      stopped = this->stop_requested;
      if (!cancelled && !stopped) {
        result->transcription = this->transcription_msg;
      }
    }

    if (!goal_handle->is_active()) {
      return;
    }

    if (cancelled) {
      goal_handle->canceled(result);
    } else if (stopped) {
      goal_handle->abort(result);
    } else {
      goal_handle->succeed(result);
    }
  } catch (const std::exception &e) {
    RCLCPP_ERROR(this->get_logger(), "STT goal execution failed: %s", e.what());
    restore_state();
    this->enable_silero(false);
    if (goal_handle->is_active()) {
      goal_handle->abort(result);
    }
  } catch (...) {
    RCLCPP_ERROR(this->get_logger(),
                 "STT goal execution failed with an unknown error");
    restore_state();
    this->enable_silero(false);
    if (goal_handle->is_active()) {
      goal_handle->abort(result);
    }
  }
}
