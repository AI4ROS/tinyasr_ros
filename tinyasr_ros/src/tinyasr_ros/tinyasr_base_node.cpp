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

#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "tinyasr_ros/tinyasr_base_node.hpp"
#include "tinyasr_utils/model_download.hpp"

using namespace tinyasr_ros;

namespace {

constexpr float TINYASR_SAMPLE_RATE = 16000.0f;

} // namespace

TinyASRBaseNode::TinyASRBaseNode()
    : rclcpp_lifecycle::LifecycleNode("tinyasr_node"), detect_language(false),
      context_score(1.5f), beam_size_(4), n_threads_(4) {

  // Model parameters
  this->declare_parameters<std::string>(
      "model", {
                   {"repo", "TelegramMessenger/TinyASR"},
                   {"filename", "models/en-es-it-pt.tzf.gz"},
                   {"path", ""},
               });

  // Paragraph / line-break model parameters (tinypar, optional)
  this->declare_parameters<std::string>(
      "para", {
                  {"repo", "TelegramMessenger/TinyASR"},
                  {"filename", "models/tinypar.tpar.gz"},
                  {"path", ""},
              });

  // Transcription parameters
  this->declare_parameters<std::string>("transcription",
                                        {
                                            {"language", "en"},
                                            {"initial_prompt", ""},
                                        });
  this->declare_parameters<bool>("transcription", {
                                                      {"detect_language", true},
                                                  });
  this->declare_parameters<int32_t>("transcription", {
                                                         {"n_threads", 4},
                                                         {"beam_size", 4},
                                                     });
  this->declare_parameters<float>("transcription", {
                                                       {"context_score", 1.50f},
                                                   });
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
TinyASRBaseNode::on_configure(const rclcpp_lifecycle::State &) {

  RCLCPP_INFO(this->get_logger(), "[%s] Configuring...", this->get_name());

  try {
    // model params
    std::string model_repo;
    std::string model_filename;
    std::string para_repo;
    std::string para_filename;

    this->get_parameter("model.repo", model_repo);
    this->get_parameter("model.filename", model_filename);
    this->get_parameter("model.path", this->model_path_);
    this->get_parameter("para.repo", para_repo);
    this->get_parameter("para.filename", para_filename);
    this->get_parameter("para.path", this->para_model_path_);

    // transcription params
    this->get_parameter("transcription.language", this->language);
    this->get_parameter("transcription.detect_language", this->detect_language);
    this->get_parameter("transcription.beam_size", this->beam_size_);
    this->get_parameter("transcription.n_threads", this->n_threads_);
    this->get_parameter("transcription.initial_prompt", this->initial_prompt);
    this->get_parameter("transcription.context_score", this->context_score);

    // download models
    if (this->model_path_.empty()) {
      this->model_path_ =
          tinyasr_utils::download_model(model_repo, model_filename);
    }
    if (this->model_path_.empty()) {
      RCLCPP_ERROR(this->get_logger(), "Failed to obtain tinyasr model (%s/%s)",
                   model_repo.c_str(), model_filename.c_str());
      return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
          CallbackReturn::FAILURE;
    }

    if (this->para_model_path_.empty() && !para_filename.empty()) {
      this->para_model_path_ =
          tinyasr_utils::download_model(para_repo, para_filename);
      if (this->para_model_path_.empty()) {
        RCLCPP_WARN(this->get_logger(),
                    "Failed to obtain tinypar model (%s/%s); continuing "
                    "without paragraphing",
                    para_repo.c_str(), para_filename.c_str());
      }
    }

    // check threads number
    if (this->n_threads_ < 0) {
      this->n_threads_ = static_cast<int>(std::thread::hardware_concurrency());
    }
    if (this->n_threads_ <= 0) {
      this->n_threads_ = 1;
    }

    if (!this->detect_language && this->language.empty()) {
      RCLCPP_ERROR(this->get_logger(),
                   "transcription.language must not be empty");
      return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
          CallbackReturn::FAILURE;
    }

  } catch (const std::exception &e) {
    RCLCPP_ERROR(this->get_logger(), "Failed to configure tinyasr: %s",
                 e.what());
    return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
        CallbackReturn::FAILURE;
  }

  RCLCPP_INFO(this->get_logger(), "[%s] Configured", this->get_name());

  return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
      CallbackReturn::SUCCESS;
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
TinyASRBaseNode::on_activate(const rclcpp_lifecycle::State &) {

  RCLCPP_INFO(this->get_logger(), "[%s] Activating...", this->get_name());

  try {
    auto tinyasr = std::make_shared<TinyASR>(
        this->model_path_, this->para_model_path_, this->language,
        this->detect_language, this->beam_size_, this->n_threads_,
        this->initial_prompt, this->context_score);
    std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
    this->tinyasr = std::move(tinyasr);
  } catch (const std::exception &e) {
    RCLCPP_ERROR(this->get_logger(), "Failed to create TinyASR: %s", e.what());
    return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
        CallbackReturn::FAILURE;
  }

  this->activate_ros_interfaces();

  RCLCPP_INFO(this->get_logger(), "[%s] Activated", this->get_name());

  return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
      CallbackReturn::SUCCESS;
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
TinyASRBaseNode::on_deactivate(const rclcpp_lifecycle::State &) {

  RCLCPP_INFO(this->get_logger(), "[%s] Deactivating...", this->get_name());

  this->deactivate_ros_interfaces();

  {
    std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
    this->tinyasr.reset();
  }

  RCLCPP_INFO(this->get_logger(), "[%s] Deactivated", this->get_name());

  return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
      CallbackReturn::SUCCESS;
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
TinyASRBaseNode::on_cleanup(const rclcpp_lifecycle::State &) {

  RCLCPP_INFO(this->get_logger(), "[%s] Cleaning up...", this->get_name());
  RCLCPP_INFO(this->get_logger(), "[%s] Cleaned up", this->get_name());

  return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
      CallbackReturn::SUCCESS;
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
TinyASRBaseNode::on_shutdown(const rclcpp_lifecycle::State &) {

  RCLCPP_INFO(this->get_logger(), "[%s] Shutting down...", this->get_name());

  this->deactivate_ros_interfaces();
  {
    std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
    this->tinyasr.reset();
  }

  RCLCPP_INFO(this->get_logger(), "[%s] Shut down", this->get_name());

  return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::
      CallbackReturn::SUCCESS;
}

audio_common_msgs::msg::Transcription
TinyASRBaseNode::transcribe(const std::vector<float> &audio) {

  audio_common_msgs::msg::Transcription msg;
  msg.text = "";
  msg.audio_time = static_cast<float>(audio.size()) / TINYASR_SAMPLE_RATE;
  msg.transcription_time = 0.0f;
  msg.language = "";

  std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
  if (!this->tinyasr) {
    RCLCPP_ERROR(this->get_logger(), "TinyASR is not initialized");
    return msg;
  }

  auto start_time = this->get_clock()->now();
  RCLCPP_INFO(this->get_logger(), "Transcribing");

  try {
    TranscriptionOutput result = this->tinyasr->transcribe(audio);
    msg.text = this->tinyasr->trim(result.text);
    msg.language = result.language;
  } catch (const std::exception &e) {
    RCLCPP_ERROR(this->get_logger(), "Failed to transcribe: %s", e.what());
    return msg;
  }

  auto end_time = this->get_clock()->now();
  msg.transcription_time = (end_time - start_time).seconds();

  RCLCPP_INFO(this->get_logger(), "Text heard: %s", msg.text.c_str());

  return msg;
}

bool TinyASRBaseNode::has_tinyasr() const {
  std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
  return this->tinyasr != nullptr;
}

bool TinyASRBaseNode::set_tinyasr_prompt(const std::string &prompt) {
  std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
  if (!this->tinyasr) {
    return false;
  }
  this->tinyasr->set_init_prompt(prompt);
  return true;
}

bool TinyASRBaseNode::reset_tinyasr_prompt() {
  std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
  if (!this->tinyasr) {
    return false;
  }
  this->tinyasr->reset_init_prompt();
  return true;
}

bool TinyASRBaseNode::set_tinyasr_language(const std::string &language) {
  std::lock_guard<std::mutex> lock(this->tinyasr_mutex_);
  if (!this->tinyasr) {
    return false;
  }

  if (language == "auto") {
    this->tinyasr->set_detect_language(true);
    this->tinyasr->set_language(this->language);
    return true;
  }

  if (language.empty()) {
    this->tinyasr->set_detect_language(this->detect_language);
    if (this->detect_language) {
      this->tinyasr->set_language(this->language);
      return true;
    }
    return this->tinyasr->set_language(this->language);
  }

  if (!this->tinyasr->set_language(language)) {
    return false;
  }

  this->tinyasr->set_detect_language(false);
  return true;
}
