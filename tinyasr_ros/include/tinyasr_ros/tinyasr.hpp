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

#ifndef TINYASR_ROS__TINYASR_HPP
#define TINYASR_ROS__TINYASR_HPP

#include <string>
#include <vector>

#include "tinyasr.h"

/// Represents the result of a transcription operation.
struct TranscriptionOutput {
  /// The transcribed text.
  std::string text;

  /// The language code used or detected for the transcription.
  std::string language;
};

namespace tinyasr_ros {

/// Class for performing speech-to-text transcription using the tinyasr C API.
class TinyASR {

public:
  /// Constructs a TinyASR object with the specified models and parameters.
  /// @param model_path Path to the uncompressed tinyasr recognizer (.tzf).
  /// @param para_model_path Optional path to the tinypar paragraph model
  /// (.tpar). Empty disables paragraphing.
  /// @param language Language code used for recognition when detect_language is
  /// false, or as fallback otherwise.
  /// @param detect_language Whether to automatically select the language among
  /// all languages supported by the loaded model using decoding confidence.
  /// @param beam_size Beam width for the full-context decoding pass.
  /// @param n_threads Number of threads used by tinyasr.
  /// @param initial_prompt Optional text used for context biasing.
  /// @param context_score Context biasing score (<= 0 uses tinyasr default).
  TinyASR(const std::string &model_path, const std::string &para_model_path,
          const std::string &language, bool detect_language, int beam_size,
          int n_threads, const std::string &initial_prompt = "",
          float context_score = 1.5f);

  /// Destructor to clean up resources used by the TinyASR object.
  ~TinyASR();

  TinyASR(const TinyASR &) = delete;
  TinyASR &operator=(const TinyASR &) = delete;

  /// Transcribes the given audio data.
  /// @param pcmf32 A vector of mono 16 kHz audio samples in 32-bit float
  /// format, normalized to [-1.0, 1.0].
  /// @return A TranscriptionOutput structure containing the transcription text.
  TranscriptionOutput transcribe(const std::vector<float> &pcmf32);

  /// Sets the language used for transcription if it is supported by the
  /// loaded model; unsupported codes are ignored and logged as a warning.
  /// @param language Language code from the loaded model.
  /// @return True when the language is supported and was applied.
  bool set_language(const std::string &language);

  /// Enables or disables automatic language detection.
  /// @param detect_language Whether to detect the language from decoding
  /// confidence.
  void set_detect_language(bool detect_language);

  /// Trims leading and trailing whitespace from the input string.
  /// @param text The string to trim.
  /// @return The trimmed string.
  std::string trim(const std::string &text);

  /// Sets an initial prompt mapped to tinyasr context biasing.
  /// @param prompt The context biasing text.
  void set_init_prompt(const std::string &prompt);

  /// Resets the initial prompt to its default state.
  void reset_init_prompt();

  /// Returns the languages supported by the loaded recognizer.
  /// @return Language codes supported by the model.
  std::vector<std::string> get_languages() const;

protected:
  /// Loaded tinyasr models.
  tinyasr_models *models_;
  /// Configured language code.
  std::string language_;
  /// Whether to select the language automatically from decoded confidence.
  bool detect_language_;
  /// Beam width for full-context decoding.
  int beam_size_;
  /// Number of threads used by tinyasr.
  int n_threads_;
  /// Text used for context biasing.
  std::string initial_prompt_;
  /// Context biasing score.
  float context_score_;

  /// @brief Frees the loaded models.
  void cleanup();
};

} // namespace tinyasr_ros

#endif // TINYASR_ROS__TINYASR_HPP
