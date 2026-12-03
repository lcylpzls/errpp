// std::formatter 契约测试。

#include "errpp/format.hh"
#include <gtest/gtest.h>

#include <format>
#include <string>

using errpp::Code;
using errpp::Error;
using errpp::Kind;

namespace {

constexpr Code kOrderFail{"ORDER_FAIL"};

}  // namespace

TEST(Format, FormatMatchesToJson) {
  Error e(kOrderFail, Kind::kInternal, "失败");
  EXPECT_EQ(std::format("{}", e), errpp::ToJson(e));
}

TEST(Format, FormatWithPrefix) {
  Error e(kOrderFail, Kind::kNotFound);
  const std::string text = std::format("err={};", e);
  EXPECT_TRUE(text.starts_with("err={"));
  EXPECT_TRUE(text.ends_with("};"));
}

TEST(Format, FormatIgnoresSpec) {
  // 任意说明符都被忽略，且不抛异常。
  Error e(kOrderFail, Kind::kInternal);
  EXPECT_EQ(std::format("{:>10}", e), errpp::ToJson(e));
  EXPECT_EQ(std::format("{:x}", e), errpp::ToJson(e));
}

TEST(Format, FormatInvalidError) {
  EXPECT_EQ(std::format("{}", Error{}), std::string("null"));
}

TEST(Format, FormatIsSingleLine) {
  Error e = Error(kOrderFail, Kind::kInternal).With("k", "v");
  const std::string text = std::format("{}", e);
  EXPECT_TRUE(text.find('\n') == std::string::npos);
}

