#include <gtest/gtest.h>
#include "utils/format.h"

// ── csv_quote ─────────────────────────────────────────────────────────────

TEST(CsvQuote, Empty) {
  EXPECT_EQ(csv_quote(""), "\"\"");
}
TEST(CsvQuote, Plain) {
  EXPECT_EQ(csv_quote("hello"), "\"hello\"");
}
TEST(CsvQuote, WithSlash) {
  EXPECT_EQ(csv_quote("/a/b/c"), "\"/a/b/c\"");
}
TEST(CsvQuote, EmbeddedQuote) {
  EXPECT_EQ(csv_quote("say \"hi\""), "\"say \"\"hi\"\"\"");
}
TEST(CsvQuote, OnlyQuotes) {
  EXPECT_EQ(csv_quote("\"\""), "\"\"\"\"\"\"");
}

// ── json_escape ───────────────────────────────────────────────────────────

TEST(JsonEscape, Empty) {
  EXPECT_EQ(json_escape(""), "");
}
TEST(JsonEscape, Plain) {
  EXPECT_EQ(json_escape("hello"), "hello");
}
TEST(JsonEscape, Quote) {
  EXPECT_EQ(json_escape("\""), "\\\"");
}
TEST(JsonEscape, Backslash) {
  EXPECT_EQ(json_escape("\\"), "\\\\");
}
TEST(JsonEscape, Newline) {
  EXPECT_EQ(json_escape("\n"), "\\n");
}
TEST(JsonEscape, CarriageReturn) {
  EXPECT_EQ(json_escape("\r"), "\\r");
}
TEST(JsonEscape, Tab) {
  EXPECT_EQ(json_escape("\t"), "\\t");
}
TEST(JsonEscape, Mixed) {
  EXPECT_EQ(json_escape("a\nb"), "a\\nb");
}
TEST(JsonEscape, ControlCharNul) {
  EXPECT_EQ(json_escape(std::string("\x00", 1)), "\\u0000");
}
TEST(JsonEscape, ControlCharFormFeed) {
  EXPECT_EQ(json_escape("\x0c"), "\\u000c");
}
TEST(JsonEscape, ControlCharBel) {
  EXPECT_EQ(json_escape("\x07"), "\\u0007");
}
TEST(JsonEscape, ControlCharMixed) {
  EXPECT_EQ(json_escape("a\x01z"), "a\\u0001z");
}

// ── yaml_escape ───────────────────────────────────────────────────────────

TEST(YamlEscape, Empty) {
  EXPECT_EQ(yaml_escape(""), "");
}
TEST(YamlEscape, Plain) {
  EXPECT_EQ(yaml_escape("hello"), "hello");
}
TEST(YamlEscape, Quote) {
  EXPECT_EQ(yaml_escape("\""), "\\\"");
}
TEST(YamlEscape, Backslash) {
  EXPECT_EQ(yaml_escape("\\"), "\\\\");
}
TEST(YamlEscape, Newline) {
  EXPECT_EQ(yaml_escape("\n"), "\\n");
}
TEST(YamlEscape, CarriageReturn) {
  EXPECT_EQ(yaml_escape("\r"), "\\r");
}
TEST(YamlEscape, Tab) {
  EXPECT_EQ(yaml_escape("\t"), "\\t");
}
TEST(YamlEscape, Mixed) {
  EXPECT_EQ(yaml_escape("a\tb"), "a\\tb");
}
