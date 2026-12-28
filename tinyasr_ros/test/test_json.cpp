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

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "tinyasr_utils/json.hpp"

using tinyasr_utils::JsonParser;

TEST(JsonParser, ParsesWordArrayFromTinyasr) {
  const std::string json =
      R"([{"text":"Hello,","start":0.52,"end":0.90},)"
      R"({"text":"world!","start":0.90,"end":1.24,"join":true}])";

  auto words = JsonParser(json).parse_words();

  ASSERT_EQ(words.size(), 2u);
  EXPECT_EQ(words[0].text, "Hello,");
  EXPECT_DOUBLE_EQ(words[0].start, 0.52);
  EXPECT_DOUBLE_EQ(words[0].end, 0.90);
  EXPECT_FALSE(words[0].join);

  EXPECT_EQ(words[1].text, "world!");
  EXPECT_DOUBLE_EQ(words[1].start, 0.90);
  EXPECT_DOUBLE_EQ(words[1].end, 1.24);
  EXPECT_TRUE(words[1].join);
}

TEST(JsonParser, UnescapesStringsAndUnicodeControlCharacters) {
  const std::string json =
      R"([{"text":"hi\u0009\"\\\n","start":0.00,"end":1.24,"join":true}])";

  auto words = JsonParser(json).parse_words();

  ASSERT_EQ(words.size(), 1u);
  EXPECT_EQ(words[0].text, "hi\t\"\\\n");
  EXPECT_TRUE(words[0].join);
}

TEST(JsonParser, ParsesEmptyArray) {
  auto words = JsonParser(" [ ] ").parse_words();
  EXPECT_TRUE(words.empty());
}

TEST(JsonParser, SkipsUnknownFields) {
  const std::string json =
      R"([{"text":"a","start":0.1,"end":0.2,"extra":{"x":[1,2]},"join":false}])";

  auto words = JsonParser(json).parse_words();

  ASSERT_EQ(words.size(), 1u);
  EXPECT_EQ(words[0].text, "a");
  EXPECT_FALSE(words[0].join);
}

TEST(JsonParser, ParsesValidSurrogatePair) {
  const std::string json = R"([{"text":"\ud83d\ude00","start":0.0,"end":1.0}])";

  auto words = JsonParser(json).parse_words();

  ASSERT_EQ(words.size(), 1u);
  EXPECT_EQ(words[0].text, "\xF0\x9F\x98\x80");
}

TEST(JsonParser, RejectsInvalidSurrogates) {
  for (const char *text :
       {R"(\ud83d)", R"(\ude00)", R"(\ud83d\u0041)", R"(\ud83d\ud83d)"}) {
    const std::string json =
        R"([{"text":")" + std::string(text) + R"(","start":0.0,"end":1.0}])";
    EXPECT_THROW(JsonParser(json).parse_words(), std::runtime_error) << text;
  }
}

TEST(JsonParser, RejectsNonJsonNumbers) {
  for (const char *number :
       {"nan", "NaN", "inf", "+1", "01", "1.", ".5", "0x1p2", "1e"}) {
    const std::string json =
        R"([{"text":"a","start":)" + std::string(number) + R"(,"end":1.0}])";
    EXPECT_THROW(JsonParser(json).parse_words(), std::runtime_error) << number;
  }
}

TEST(JsonParser, ParsesJsonNumbers) {
  const std::string json =
      R"([{"text":"a","start":-1.25e-2,"end":1.0E+2,"join":false}])";

  auto words = JsonParser(json).parse_words();

  ASSERT_EQ(words.size(), 1u);
  EXPECT_DOUBLE_EQ(words[0].start, -0.0125);
  EXPECT_DOUBLE_EQ(words[0].end, 100.0);
}

TEST(JsonParser, RejectsMalformedInput) {
  EXPECT_THROW(JsonParser("[{\"text\":\"a\"").parse_words(),
               std::runtime_error);
  EXPECT_THROW(JsonParser("not json").parse_words(), std::runtime_error);
}
