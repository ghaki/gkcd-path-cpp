#include <gtest/gtest.h>
#include "utils/expand.h"

TEST(ExpandDots, Empty)        { EXPECT_EQ(expand_dots(""),       ""); }
TEST(ExpandDots, SingleDot)    { EXPECT_EQ(expand_dots("."),      "."); }
TEST(ExpandDots, DoubleDot)    { EXPECT_EQ(expand_dots(".."),     ".."); }
TEST(ExpandDots, TripleDot)    { EXPECT_EQ(expand_dots("..."),    "../.."); }
TEST(ExpandDots, QuadDot)      { EXPECT_EQ(expand_dots("...."),   "../../.."); }
TEST(ExpandDots, FiveDots)     { EXPECT_EQ(expand_dots("....."),  "../../../.."); }

TEST(ExpandDots, PlainWord)    { EXPECT_EQ(expand_dots("foo"),          "foo"); }
TEST(ExpandDots, NoDotsInPath) { EXPECT_EQ(expand_dots("foo/bar/baz"),  "foo/bar/baz"); }

TEST(ExpandDots, TrailingInPath)  { EXPECT_EQ(expand_dots("foo/..."),       "foo/../.."); }
TEST(ExpandDots, LeadingInPath)   { EXPECT_EQ(expand_dots(".../foo"),        "../../foo"); }
TEST(ExpandDots, MiddleOfPath)    { EXPECT_EQ(expand_dots("/foo/.../bar"),   "/foo/../../bar"); }
TEST(ExpandDots, MultipleRuns)    { EXPECT_EQ(expand_dots(".../foo/...."),   "../../foo/../../.."); }

TEST(ExpandDots, DoubleDotSegment)    { EXPECT_EQ(expand_dots("../foo"),   "../foo"); }
TEST(ExpandDots, MixedSegments)       { EXPECT_EQ(expand_dots("../../..."), "../../../.."); }
