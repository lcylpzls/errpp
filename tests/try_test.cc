// ERRPP_TRY 传播宏测试。

#include "errpp/expected.hh"
#include <gtest/gtest.h>

using errpp::Code;
using errpp::Error;
using errpp::Kind;

namespace {

constexpr Code kBoom{"BOOM"};

errpp::Expected<int, Error> Step(int value, bool fail) {
  if (fail) return errpp::unexpected(Error(kBoom, Kind::kInternal, "炸了"));
  return value;
}

errpp::Expected<int, Error> RunSteps(bool fail_first, bool fail_second) {
  ERRPP_TRY(first, Step(1, fail_first));
  ERRPP_TRY(second, Step(2, fail_second));
  return *first + *second;
}

}  // namespace

TEST(TryMacro, PropagatesSuccess) {
  auto result = RunSteps(false, false);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, 3);
}

TEST(TryMacro, PropagatesFirstFailure) {
  auto result = RunSteps(true, false);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().GetCode().Name(), std::string_view("BOOM"));
}

TEST(TryMacro, PropagatesSecondFailure) {
  auto result = RunSteps(false, true);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().GetKind(), Kind::kInternal);
}

TEST(TryMacro, PropagatesWholeError) {
  auto result = RunSteps(true, false);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().Message(), std::string_view("炸了"));
}

