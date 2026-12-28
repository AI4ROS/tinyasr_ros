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

#ifndef TINYASR_UTILS__JSON_HPP
#define TINYASR_UTILS__JSON_HPP

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace tinyasr_utils {

/// @brief A word decoded from a tinyasr JSON word array.
struct JsonWord {
  /// Word text, with punctuation and without a trailing space.
  std::string text;
  /// Start time in seconds.
  double start = 0.0;
  /// End time in seconds.
  double end = 0.0;
  /// True when the word is written without a space before it.
  bool join = false;
};

/// @brief Minimal JSON parser for the word arrays returned by the tinyasr
/// C API.
///
/// tinyasr returns arrays of objects such as
/// `{"text":"Hello,","start":0.52,"end":0.90,"join":true}`. This parser reads
/// those arrays without adding an external JSON dependency to the ROS package.
class JsonParser {
public:
  explicit JsonParser(const std::string &input) : input_(input), pos_(0) {}

  std::vector<JsonWord> parse_words() {
    std::vector<JsonWord> words;

    this->skip_whitespace();
    this->expect('[');
    this->skip_whitespace();

    if (this->consume(']')) {
      this->skip_whitespace();
      this->ensure_end();
      return words;
    }

    while (true) {
      words.push_back(this->parse_word());
      this->skip_whitespace();

      if (this->consume(',')) {
        continue;
      }
      this->expect(']');
      break;
    }

    this->skip_whitespace();
    this->ensure_end();
    return words;
  }

private:
  const std::string &input_;
  std::size_t pos_;

  void skip_whitespace() {
    while (this->pos_ < this->input_.size() &&
           std::isspace(static_cast<unsigned char>(this->input_[this->pos_]))) {
      ++this->pos_;
    }
  }

  void ensure_end() const {
    if (this->pos_ != this->input_.size()) {
      throw std::runtime_error("Unexpected trailing characters in JSON");
    }
  }

  bool consume(char expected) {
    if (this->pos_ < this->input_.size() &&
        this->input_[this->pos_] == expected) {
      ++this->pos_;
      return true;
    }
    return false;
  }

  void expect(char expected) {
    if (!this->consume(expected)) {
      throw std::runtime_error(std::string("Expected '") + expected +
                               "' in JSON");
    }
  }

  JsonWord parse_word() {
    JsonWord word;

    this->skip_whitespace();
    this->expect('{');
    this->skip_whitespace();

    if (this->consume('}')) {
      return word;
    }

    while (true) {
      this->skip_whitespace();
      std::string key = this->parse_string();
      this->skip_whitespace();
      this->expect(':');
      this->skip_whitespace();

      if (key == "text") {
        word.text = this->parse_string();
      } else if (key == "start") {
        word.start = this->parse_number();
      } else if (key == "end") {
        word.end = this->parse_number();
      } else if (key == "join") {
        word.join = this->parse_boolean();
      } else {
        this->skip_value();
      }

      this->skip_whitespace();
      if (this->consume(',')) {
        continue;
      }
      this->expect('}');
      break;
    }

    return word;
  }

  std::string parse_string() {
    this->expect('"');
    std::string result;

    while (this->pos_ < this->input_.size()) {
      char character = this->input_[this->pos_++];

      if (character == '"') {
        return result;
      }

      if (character != '\\') {
        result.push_back(character);
        continue;
      }

      if (this->pos_ >= this->input_.size()) {
        throw std::runtime_error("Unterminated escape in JSON string");
      }

      char escaped = this->input_[this->pos_++];
      switch (escaped) {
      case '"':
        result.push_back('"');
        break;
      case '\\':
        result.push_back('\\');
        break;
      case '/':
        result.push_back('/');
        break;
      case 'b':
        result.push_back('\b');
        break;
      case 'f':
        result.push_back('\f');
        break;
      case 'n':
        result.push_back('\n');
        break;
      case 'r':
        result.push_back('\r');
        break;
      case 't':
        result.push_back('\t');
        break;
      case 'u': {
        std::uint32_t codepoint = this->parse_hex_quad();
        if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
          if (this->pos_ + 1 >= this->input_.size() ||
              this->input_[this->pos_] != '\\' ||
              this->input_[this->pos_ + 1] != 'u') {
            throw std::runtime_error("Unpaired high surrogate in JSON string");
          }
          this->pos_ += 2;
          std::uint32_t low = this->parse_hex_quad();
          if (low < 0xdc00 || low > 0xdfff) {
            throw std::runtime_error("Invalid low surrogate in JSON string");
          }
          codepoint = 0x10000 + ((codepoint - 0xd800) << 10) + (low - 0xdc00);
        } else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
          throw std::runtime_error("Unpaired low surrogate in JSON string");
        }
        this->append_utf8(result, codepoint);
        break;
      }
      default:
        throw std::runtime_error("Invalid escape in JSON string");
      }
    }

    throw std::runtime_error("Unterminated JSON string");
  }

  std::uint32_t parse_hex_quad() {
    if (this->pos_ + 4 > this->input_.size()) {
      throw std::runtime_error("Truncated unicode escape in JSON string");
    }

    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
      char character = this->input_[this->pos_++];
      value <<= 4;
      if (character >= '0' && character <= '9') {
        value |= static_cast<std::uint32_t>(character - '0');
      } else if (character >= 'a' && character <= 'f') {
        value |= static_cast<std::uint32_t>(character - 'a' + 10);
      } else if (character >= 'A' && character <= 'F') {
        value |= static_cast<std::uint32_t>(character - 'A' + 10);
      } else {
        throw std::runtime_error("Invalid unicode escape in JSON string");
      }
    }
    return value;
  }

  static void append_utf8(std::string &output, std::uint32_t codepoint) {
    if (codepoint <= 0x7f) {
      output.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7ff) {
      output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
      output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0xffff) {
      output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
      output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
      output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else {
      output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
      output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
      output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
      output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    }
  }

  double parse_number() {
    const std::size_t start = this->pos_;

    auto is_digit = [](char character) {
      return character >= '0' && character <= '9';
    };

    if (this->pos_ < this->input_.size() && this->input_[this->pos_] == '-') {
      ++this->pos_;
    }

    if (this->pos_ >= this->input_.size()) {
      throw std::runtime_error("Invalid number in JSON");
    }

    if (this->input_[this->pos_] == '0') {
      ++this->pos_;
      if (this->pos_ < this->input_.size() &&
          is_digit(this->input_[this->pos_])) {
        throw std::runtime_error("Invalid leading zero in JSON number");
      }
    } else if (this->input_[this->pos_] >= '1' &&
               this->input_[this->pos_] <= '9') {
      while (this->pos_ < this->input_.size() &&
             is_digit(this->input_[this->pos_])) {
        ++this->pos_;
      }
    } else {
      throw std::runtime_error("Invalid number in JSON");
    }

    if (this->pos_ < this->input_.size() && this->input_[this->pos_] == '.') {
      ++this->pos_;
      if (this->pos_ >= this->input_.size() ||
          !is_digit(this->input_[this->pos_])) {
        throw std::runtime_error("Invalid fraction in JSON number");
      }
      while (this->pos_ < this->input_.size() &&
             is_digit(this->input_[this->pos_])) {
        ++this->pos_;
      }
    }

    if (this->pos_ < this->input_.size() &&
        (this->input_[this->pos_] == 'e' || this->input_[this->pos_] == 'E')) {
      ++this->pos_;
      if (this->pos_ < this->input_.size() &&
          (this->input_[this->pos_] == '+' ||
           this->input_[this->pos_] == '-')) {
        ++this->pos_;
      }
      if (this->pos_ >= this->input_.size() ||
          !is_digit(this->input_[this->pos_])) {
        throw std::runtime_error("Invalid exponent in JSON number");
      }
      while (this->pos_ < this->input_.size() &&
             is_digit(this->input_[this->pos_])) {
        ++this->pos_;
      }
    }

    std::string token = this->input_.substr(start, this->pos_ - start);
    char *end = nullptr;
    double value = std::strtod(token.c_str(), &end);
    if (end != token.c_str() + token.size()) {
      throw std::runtime_error("Invalid number in JSON");
    }
    return value;
  }

  bool parse_boolean() {
    if (this->input_.compare(this->pos_, 4, "true") == 0) {
      this->pos_ += 4;
      return true;
    }
    if (this->input_.compare(this->pos_, 5, "false") == 0) {
      this->pos_ += 5;
      return false;
    }
    throw std::runtime_error("Invalid boolean in JSON");
  }

  void skip_value() {
    if (this->pos_ >= this->input_.size()) {
      throw std::runtime_error("Unexpected end of JSON");
    }

    char character = this->input_[this->pos_];
    if (character == '"') {
      this->parse_string();
    } else if (character == '{') {
      this->skip_object();
    } else if (character == '[') {
      this->skip_array();
    } else if (this->input_.compare(this->pos_, 4, "true") == 0) {
      this->pos_ += 4;
    } else if (this->input_.compare(this->pos_, 5, "false") == 0) {
      this->pos_ += 5;
    } else if (this->input_.compare(this->pos_, 4, "null") == 0) {
      this->pos_ += 4;
    } else {
      this->parse_number();
    }
  }

  void skip_object() {
    this->expect('{');
    this->skip_whitespace();
    if (this->consume('}')) {
      return;
    }

    while (true) {
      this->skip_whitespace();
      this->parse_string();
      this->skip_whitespace();
      this->expect(':');
      this->skip_whitespace();
      this->skip_value();
      this->skip_whitespace();
      if (this->consume(',')) {
        continue;
      }
      this->expect('}');
      break;
    }
  }

  void skip_array() {
    this->expect('[');
    this->skip_whitespace();
    if (this->consume(']')) {
      return;
    }

    while (true) {
      this->skip_whitespace();
      this->skip_value();
      this->skip_whitespace();
      if (this->consume(',')) {
        continue;
      }
      this->expect(']');
      break;
    }
  }
};

} // namespace tinyasr_utils

#endif // TINYASR_UTILS__JSON_HPP
