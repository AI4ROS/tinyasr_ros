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

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>

#include <unistd.h>
#include <zlib.h>

#include "tinyasr_utils/logs.hpp"
#include "tinyasr_utils/model_download.hpp"

namespace tinyasr_utils {

namespace {

bool ends_with(const std::string &value, const std::string &suffix) {
  return value.size() >= suffix.size() &&
         value.compare(value.size() - suffix.size(), suffix.size(), suffix) ==
             0;
}

bool decompress_gzip(const std::string &input_path,
                     const std::string &output_path) {
  gzFile input = gzopen(input_path.c_str(), "rb");
  if (input == nullptr) {
    TINYASR_LOG_ERROR("Failed to open gzip file '%s'", input_path.c_str());
    return false;
  }

  std::FILE *output = std::fopen(output_path.c_str(), "wb");
  if (output == nullptr) {
    TINYASR_LOG_ERROR("Failed to open output file '%s'", output_path.c_str());
    gzclose(input);
    return false;
  }

  constexpr int buffer_size = 64 * 1024;
  char buffer[buffer_size];
  bool success = true;

  while (true) {
    int bytes_read = gzread(input, buffer, buffer_size);
    if (bytes_read < 0) {
      int error_code = 0;
      const char *error_message = gzerror(input, &error_code);
      TINYASR_LOG_ERROR("Failed to decompress '%s': %s", input_path.c_str(),
                        error_message != nullptr ? error_message
                                                 : "unknown error");
      success = false;
      break;
    }
    if (bytes_read == 0) {
      break;
    }
    if (std::fwrite(buffer, 1, static_cast<std::size_t>(bytes_read), output) !=
        static_cast<std::size_t>(bytes_read)) {
      TINYASR_LOG_ERROR("Failed to write decompressed file '%s'",
                        output_path.c_str());
      success = false;
      break;
    }
  }

  if (gzclose(input) != Z_OK) {
    TINYASR_LOG_ERROR("Failed to close gzip file '%s'", input_path.c_str());
    success = false;
  }
  if (std::fclose(output) != 0) {
    TINYASR_LOG_ERROR("Failed to close output file '%s'", output_path.c_str());
    success = false;
  }

  if (!success) {
    std::remove(output_path.c_str());
  }
  return success;
}

} // namespace

std::string download_model(const std::string &repo_id,
                           const std::string &filename) {

  if (repo_id.empty() || filename.empty()) {
    return "";
  }

  auto result = huggingface_hub::hf_hub_download_with_shards(repo_id, filename);

  if (!result.success) {
    return "";
  }

  if (!ends_with(result.path, ".gz")) {
    return result.path;
  }

  // tinyasr model files are distributed gzip-compressed on Hugging Face, but
  // the C API expects the uncompressed .tzf/.onnx/.tpar/.bin files.
  std::string uncompressed_path = result.path.substr(0, result.path.size() - 3);

  std::error_code error;
  if (std::filesystem::exists(uncompressed_path, error) && !error) {
    error.clear();
    const auto uncompressed_size =
        std::filesystem::file_size(uncompressed_path, error);
    if (!error && uncompressed_size > 0) {
      return uncompressed_path;
    }
  }

  static std::atomic<unsigned long long> temp_counter{0};
  const auto timestamp = static_cast<unsigned long long>(
      std::chrono::steady_clock::now().time_since_epoch().count());
  const auto sequence = temp_counter.fetch_add(1, std::memory_order_relaxed);
  std::string temporary_path =
      uncompressed_path + ".tmp." +
      std::to_string(static_cast<long long>(::getpid())) + "." +
      std::to_string(timestamp) + "." + std::to_string(sequence);
  TINYASR_LOG_INFO("Decompressing '%s' to '%s'", result.path.c_str(),
                   uncompressed_path.c_str());

  if (!decompress_gzip(result.path, temporary_path)) {
    return "";
  }

  error.clear();
  std::filesystem::rename(temporary_path, uncompressed_path, error);
  if (error) {
    const std::string rename_error = error.message();
    std::error_code cleanup_error;
    std::filesystem::remove(temporary_path, cleanup_error);

    // Another process may have finished decompressing the same file first.
    error.clear();
    if (std::filesystem::exists(uncompressed_path, error) && !error) {
      error.clear();
      const auto uncompressed_size =
          std::filesystem::file_size(uncompressed_path, error);
      if (!error && uncompressed_size > 0) {
        return uncompressed_path;
      }
    }

    TINYASR_LOG_ERROR("Failed to move '%s' to '%s': %s", temporary_path.c_str(),
                      uncompressed_path.c_str(), rename_error.c_str());
    return "";
  }

  return uncompressed_path;
}

} // namespace tinyasr_utils
