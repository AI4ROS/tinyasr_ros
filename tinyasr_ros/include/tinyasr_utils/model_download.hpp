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

#ifndef TINYASR_UTILS__MODEL_DOWNLOAD_HPP
#define TINYASR_UTILS__MODEL_DOWNLOAD_HPP

#include "huggingface_hub.h"
#include "tinyasr_utils/logs.hpp"

namespace tinyasr_utils {

/**
 * @brief Download a model from HF Hub, decompressing gzip files when needed.
 *
 * This function downloads a file from a Hugging Face repository and returns the
 * path of the locally usable file. If the downloaded file is gzip-compressed
 * (*.gz), it is decompressed next to the cached download and the uncompressed
 * path is returned.
 *
 * @param repo_id The repo name from HF.
 * @param filename The filename from the repo.
 * @return The path of the usable model file, or an empty string on failure.
 */
std::string download_model(const std::string &repo_id,
                           const std::string &filename);

} // namespace tinyasr_utils

#endif // TINYASR_UTILS__MODEL_DOWNLOAD_HPP