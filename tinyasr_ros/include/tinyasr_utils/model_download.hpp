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