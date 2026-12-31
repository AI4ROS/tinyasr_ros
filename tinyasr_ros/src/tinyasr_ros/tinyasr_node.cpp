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

#include <exception>
#include <vector>

#include "audio_common_dsp/audio_converter.hpp"
#include "tinyasr_ros/tinyasr_node.hpp"

using namespace tinyasr_ros;
using std::placeholders::_1;
using std::placeholders::_2;

TinyASRNode::TinyASRNode() : TinyASRBaseNode() {
  RCLCPP_INFO(this->get_logger(), "TinyASR node started");
}

void TinyASRNode::activate_ros_interfaces() {
  // services
  this->set_init_prompt_service_ =
      this->create_service<audio_common_msgs::srv::SetInitPrompt>(
          "set_init_prompt",
          std::bind(&TinyASRNode::set_init_prompt_service_callback, this, _1,
                    _2));
  this->reset_init_prompt_service_ = this->create_service<std_srvs::srv::Empty>(
      "reset_init_prompt",
      std::bind(&TinyASRNode::reset_init_prompt_service_callback, this, _1,
                _2));
  this->set_language_service_ =
      this->create_service<audio_common_msgs::srv::SetLanguage>(
          "set_language",
          std::bind(&TinyASRNode::set_language_service_callback, this, _1, _2));

  // pubs, subs
  this->publisher_ =
      this->create_publisher<audio_common_msgs::msg::Transcription>(
          "transcription", 10);
  this->subscription_ =
      this->create_subscription<audio_common_msgs::msg::AudioStamped>(
          "vad", 10, std::bind(&TinyASRNode::vad_callback, this, _1));
}

void TinyASRNode::deactivate_ros_interfaces() {

  this->set_init_prompt_service_.reset();
  this->set_init_prompt_service_ = nullptr;

  this->reset_init_prompt_service_.reset();
  this->reset_init_prompt_service_ = nullptr;

  this->set_language_service_.reset();
  this->set_language_service_ = nullptr;

  this->publisher_.reset();
  this->publisher_ = nullptr;

  this->subscription_.reset();
  this->subscription_ = nullptr;
}

void TinyASRNode::vad_callback(
    const audio_common_msgs::msg::AudioStamped::SharedPtr msg) {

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

  auto transcription_msg = this->transcribe(audio);
  this->publisher_->publish(transcription_msg);
}

void TinyASRNode::set_init_prompt_service_callback(
    const std::shared_ptr<audio_common_msgs::srv::SetInitPrompt::Request>
        request,
    std::shared_ptr<audio_common_msgs::srv::SetInitPrompt::Response> response) {

  response->success = this->set_tinyasr_prompt(request->prompt);
  if (!response->success) {
    RCLCPP_WARN(this->get_logger(),
                "Cannot set initial prompt: TinyASR is not initialized");
  }
}

void TinyASRNode::reset_init_prompt_service_callback(
    const std::shared_ptr<std_srvs::srv::Empty::Request> request,
    const std::shared_ptr<std_srvs::srv::Empty::Response> response) {

  (void)request;
  (void)response;

  if (!this->reset_tinyasr_prompt()) {
    RCLCPP_WARN(this->get_logger(),
                "Cannot reset initial prompt: TinyASR is not initialized");
  }
}

void TinyASRNode::set_language_service_callback(
    const std::shared_ptr<audio_common_msgs::srv::SetLanguage::Request> request,
    std::shared_ptr<audio_common_msgs::srv::SetLanguage::Response> response) {

  response->success = this->set_tinyasr_language(request->language);
  if (!response->success) {
    RCLCPP_WARN(this->get_logger(),
                "Cannot set language: TinyASR is not initialized or the "
                "language is not supported");
  }
}
