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

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "tinyasr_ros/tinyasr.hpp"
#include "tinyasr_utils/json.hpp"
#include "tinyasr_utils/logs.hpp"

using namespace tinyasr_ros;

namespace {

constexpr float TINYASR_SAMPLE_RATE = 16000.0f;
// Very short utterances (a single word or a couple of words) make tinyasr's
// full-context decoder emit only blanks. Use a small blank bias for them so
// the best non-blank path is decoded instead of returning empty text.
constexpr float SHORT_UTTERANCE_MAX_SECONDS = 3.0f;
constexpr float SHORT_UTTERANCE_BLANK_BIAS = 2.0f;

void append_words(const std::vector<tinyasr_utils::JsonWord> &words,
                  std::string &text) {
  for (const auto &word : words) {
    if (!text.empty() && !word.join &&
        !std::isspace(static_cast<unsigned char>(text.back()))) {
      text.push_back(' ');
    }
    text += word.text;
  }
}

std::string normalize_language(std::string language) {
  std::transform(language.begin(), language.end(), language.begin(),
                 [](unsigned char character) {
                   if (character == '_') {
                     return '-';
                   }
                   return static_cast<char>(std::tolower(character));
                 });
  return language;
}

std::string trim_string(const std::string &text) {
  std::size_t start = 0;
  while (start < text.size() &&
         std::isspace(static_cast<unsigned char>(text[start]))) {
    ++start;
  }
  std::size_t end = text.size();
  while (end > start &&
         std::isspace(static_cast<unsigned char>(text[end - 1]))) {
    --end;
  }
  return text.substr(start, end - start);
}

bool language_matches(const std::string &code, const std::string &language) {
  std::string normalized_code = normalize_language(code);
  std::string normalized_language = normalize_language(language);
  if (normalized_code == normalized_language) {
    return true;
  }
  std::size_t separator = normalized_code.find_first_of("-_");
  if (separator != std::string::npos) {
    return normalized_code.substr(0, separator) == normalized_language;
  }
  return false;
}

struct LanguageResult {
  std::string text;
  float score = 0.0f;
  uint32_t tokens = 0;
  bool has_text = false;
};

LanguageResult
transcribe_language(tinyasr_models *models, const std::string &language,
                    const std::vector<float> &pcmf32, int beam_size,
                    const std::string &initial_prompt, float context_score) {
  LanguageResult result;
  char error[512] = {0};

  tinyasr_file *file = tinyasr_file_new(models, language.c_str(), beam_size,
                                        error, sizeof(error) - 1);
  if (file == nullptr) {
    TINYASR_LOG_WARN("Language '%s' rejected: %s", language.c_str(), error);
    return result;
  }

  // The ROS silero_vad_node has already segmented the audio into speech, so
  // disable tinyasr's internal VAD pass to keep a single VAD inference.
  tinyasr_file_set_external_vad(file, 1);

  const float duration =
      static_cast<float>(pcmf32.size()) / TINYASR_SAMPLE_RATE;
  const float blank_bias =
      duration > 0.0f && duration <= SHORT_UTTERANCE_MAX_SECONDS
          ? SHORT_UTTERANCE_BLANK_BIAS
          : 0.0f;
  tinyasr_file_set_blank_bias(file, blank_bias);

  try {
    if (!initial_prompt.empty()) {
      tinyasr_file_set_context(file, initial_prompt.c_str(), nullptr, nullptr,
                               context_score);
    }

    tinyasr_file_push(file, pcmf32.data(), pcmf32.size());
    tinyasr_file_finish(file);

    std::string text;
    float weighted_score = 0.0f;
    uint32_t total_tokens = 0;

    while (const char *json = tinyasr_file_next(file)) {
      float piece_score = tinyasr_file_score(file);
      uint32_t piece_tokens = tinyasr_file_score_tokens(file);

      try {
        auto words = tinyasr_utils::JsonParser(json).parse_words();
        append_words(words, text);
      } catch (const std::exception &e) {
        TINYASR_LOG_ERROR("Failed to parse tinyasr output: %s", e.what());
        break;
      }

      if (piece_tokens > 0) {
        weighted_score += piece_score * static_cast<float>(piece_tokens);
        total_tokens += piece_tokens;
      }
    }

    text = trim_string(text);
    result.text = text;
    result.has_text = !text.empty();
    result.tokens = total_tokens;
    if (total_tokens > 0) {
      result.score = weighted_score / static_cast<float>(total_tokens);
    } else if (!text.empty()) {
      result.score = -100.0f;
    }
  } catch (...) {
    tinyasr_file_free(file);
    throw;
  }

  tinyasr_file_free(file);
  return result;
}

} // namespace

TinyASR::TinyASR(const std::string &model_path,
                 const std::string &para_model_path,
                 const std::string &language, bool detect_language,
                 int beam_size, int n_threads,
                 const std::string &initial_prompt, float context_score)
    : models_(nullptr), language_(language), detect_language_(detect_language),
      beam_size_(beam_size > 0 ? beam_size : 4), n_threads_(n_threads),
      initial_prompt_(initial_prompt), context_score_(context_score) {

  char error[512] = {0};
  // Speech is segmented by the external ROS Silero VAD node, so do not load
  // or run a VAD model inside tinyasr.
  this->models_ =
      tinyasr_load_file_no_vad(model_path.c_str(), error, sizeof(error) - 1);
  if (this->models_ == nullptr) {
    throw std::runtime_error("Failed to initialize tinyasr: " +
                             std::string(error));
  }

  try {
    unsigned int threads =
        this->n_threads_ > 1 ? static_cast<unsigned int>(this->n_threads_) : 0;
    tinyasr_set_threads(this->models_, threads);

    if (!para_model_path.empty()) {
      error[0] = '\0';
      if (!tinyasr_set_para_file(this->models_, para_model_path.c_str(), error,
                                 sizeof(error) - 1)) {
        TINYASR_LOG_WARN("Failed to load tinypar model '%s': %s",
                         para_model_path.c_str(), error);
      }
    }

    TINYASR_LOG_INFO("tinyasr version: %u", tinyasr_version());
    std::vector<std::string> supported_languages = this->get_languages();
    std::string languages;
    for (const auto &code : supported_languages) {
      if (!languages.empty()) {
        languages += ", ";
      }
      languages += code;
    }
    TINYASR_LOG_INFO("tinyasr languages: %s", languages.c_str());

    if (supported_languages.empty()) {
      throw std::runtime_error("tinyasr model has no languages");
    }

    this->language_ = trim_string(this->language_);
    std::string matched_language;
    for (const auto &code : supported_languages) {
      if (language_matches(code, this->language_)) {
        matched_language = code;
        break;
      }
    }

    if (matched_language.empty()) {
      if (!this->detect_language_) {
        throw std::runtime_error(
            "Language '" + this->language_ +
            "' is not available in this model. Supported: " + languages);
      }
      this->language_ = supported_languages.front();
      TINYASR_LOG_INFO(
          "Language '%s' is not in this model; automatic selection will use: "
          "%s",
          language.c_str(), this->language_.c_str());
    } else {
      this->language_ = matched_language;
    }

  } catch (...) {
    this->cleanup();
    throw;
  }
}

TinyASR::~TinyASR() { this->cleanup(); }

void TinyASR::cleanup() {
  if (this->models_ != nullptr) {
    tinyasr_free(this->models_);
    this->models_ = nullptr;
  }
}

std::vector<std::string> TinyASR::get_languages() const {
  std::vector<std::string> languages;
  if (this->models_ == nullptr) {
    return languages;
  }

  uint32_t count = tinyasr_lang_count(this->models_);
  for (uint32_t i = 0; i < count; ++i) {
    const char *code = tinyasr_lang(this->models_, i);
    if (code != nullptr) {
      languages.emplace_back(code);
    }
  }
  return languages;
}

bool TinyASR::set_language(const std::string &language) {
  const std::string trimmed = trim_string(language);
  for (const auto &code : this->get_languages()) {
    if (language_matches(code, trimmed)) {
      this->language_ = code;
      return true;
    }
  }
  TINYASR_LOG_WARN("Language '%s' is not available in this model",
                   language.c_str());
  return false;
}

void TinyASR::set_detect_language(bool detect_language) {
  TINYASR_LOG_DEBUG("Setting detect_language=%s",
                    detect_language ? "true" : "false");
  this->detect_language_ = detect_language;
}

void TinyASR::set_init_prompt(const std::string &prompt) {
  TINYASR_LOG_DEBUG("Setting context prompt");
  this->initial_prompt_ = prompt;
}

void TinyASR::reset_init_prompt() {
  TINYASR_LOG_DEBUG("Resetting context prompt");
  this->initial_prompt_.clear();
}

TranscriptionOutput TinyASR::transcribe(const std::vector<float> &pcmf32) {

  TINYASR_LOG_DEBUG("Starting transcription");

  TranscriptionOutput result;
  result.text = "";

  if (this->models_ == nullptr) {
    TINYASR_LOG_ERROR("tinyasr models are not loaded");
    return result;
  }

  // Validate minimum audio length (at least 100 ms at 16 kHz = 1600 samples)
  if (pcmf32.size() < 1600) {
    TINYASR_LOG_WARN("Audio too short (%zu samples), skipping transcription",
                     pcmf32.size());
    return result;
  }

  std::vector<std::string> languages = this->get_languages();
  if (languages.empty()) {
    TINYASR_LOG_ERROR("tinyasr model has no languages");
    return result;
  }

  if (!this->detect_language_ || languages.size() == 1) {
    LanguageResult candidate = transcribe_language(
        this->models_, this->language_, pcmf32, this->beam_size_,
        this->initial_prompt_, this->context_score_);
    result.text = candidate.text;
    result.language = this->language_;
    return result;
  }

  // Automatic language selection: decode in every language the model supports
  // and keep the most confident transcription.
  bool found = false;
  LanguageResult best;
  std::string best_language;

  for (const auto &code : languages) {
    LanguageResult candidate =
        transcribe_language(this->models_, code, pcmf32, this->beam_size_,
                            this->initial_prompt_, this->context_score_);
    TINYASR_LOG_DEBUG("Candidate %s: tokens=%u score=%.3f text='%s'",
                      code.c_str(), candidate.tokens, candidate.score,
                      candidate.text.c_str());

    if (!candidate.has_text || candidate.tokens == 0) {
      continue;
    }

    bool candidate_matches_config = language_matches(code, this->language_);
    bool best_matches_config =
        found && language_matches(best_language, this->language_);
    bool better = !found || candidate.score > best.score + 1e-6f ||
                  (std::fabs(candidate.score - best.score) <= 1e-6f &&
                   candidate_matches_config && !best_matches_config);

    if (better) {
      best = candidate;
      best_language = code;
      found = true;
    }
  }

  if (!found) {
    TINYASR_LOG_WARN("No speech recognized in any language of the model");
    return result;
  }

  TINYASR_LOG_INFO("Selected language: %s (score=%.3f, tokens=%u)",
                   best_language.c_str(), best.score, best.tokens);
  result.text = best.text;
  result.language = best_language;
  return result;
}

std::string TinyASR::trim(const std::string &text) { return trim_string(text); }
