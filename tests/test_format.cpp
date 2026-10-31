#include <gtest/gtest.h>
#include "utils/format.h"

// ── csv_quote ─────────────────────────────────────────────────────────────

TEST(CsvQuote, Empty)        { EXPECT_EQ(csv_quote(""),          "\"\""); }
TEST(CsvQuote, Plain)        { EXPECT_EQ(csv_quote("hello"),     "\"hello\""); }
TEST(CsvQuote, WithSlash)    { EXPECT_EQ(csv_quote("/a/b/c"),    "\"/a/b/c\""); }
TEST(CsvQuote, EmbeddedQuote){ EXPECT_EQ(csv_quote("say \"hi\""),"\"say \"\"hi\"\"\""); }
TEST(CsvQuote, OnlyQuotes)   { EXPECT_EQ(csv_quote("\"\""),      "\"\"\"\"\"\""); }

// ── json_escape ───────────────────────────────────────────────────────────

TEST(JsonEscape, Empty)          { EXPECT_EQ(json_escape(""),    ""); }
TEST(JsonEscape, Plain)          { EXPECT_EQ(json_escape("hello"), "hello"); }
TEST(JsonEscape, Quote)          { EXPECT_EQ(json_escape("\""),  "\\\""); }
TEST(JsonEscape, Backslash)      { EXPECT_EQ(json_escape("\\"),  "\\\\"); }
TEST(JsonEscape, Newline)        { EXPECT_EQ(json_escape("\n"),  "\\n"); }
TEST(JsonEscape, CarriageReturn) { EXPECT_EQ(json_escape("\r"),  "\\r"); }
TEST(JsonEscape, Tab)            { EXPECT_EQ(json_escape("\t"),  "\\t"); }
TEST(JsonEscape, Mixed)          { EXPECT_EQ(json_escape("a\nb"), "a\\nb"); }

// ── yaml_escape ───────────────────────────────────────────────────────────

TEST(YamlEscape, Empty)          { EXPECT_EQ(yaml_escape(""),    ""); }
TEST(YamlEscape, Plain)          { EXPECT_EQ(yaml_escape("hello"), "hello"); }
TEST(YamlEscape, Quote)          { EXPECT_EQ(yaml_escape("\""),  "\\\""); }
TEST(YamlEscape, Backslash)      { EXPECT_EQ(yaml_escape("\\"),  "\\\\"); }
TEST(YamlEscape, Newline)        { EXPECT_EQ(yaml_escape("\n"),  "\\n"); }
TEST(YamlEscape, CarriageReturn) { EXPECT_EQ(yaml_escape("\r"),  "\\r"); }
TEST(YamlEscape, Tab)            { EXPECT_EQ(yaml_escape("\t"),  "\\t"); }
TEST(YamlEscape, Mixed)          { EXPECT_EQ(yaml_escape("a\tb"), "a\\tb"); }
