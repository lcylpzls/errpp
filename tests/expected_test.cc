// expected / std::error_code 互操作测试。

#include "errpp/expected.hh"
#include <gtest/gtest.h>

#include <string>

using errpp::Code;
using errpp::Error;
using errpp::FromErrorCode;
using errpp::FromErrno;
using errpp::Kind;

namespace {

errpp::Expected<int, Error> Ok(int v) { return v; }
errpp::Expected<int, Error> Fail() {
  return errpp::unexpected(Error(Code{"BOOM"}, Kind::kInternal, "炸了"));
}

}  // namespace

TEST(ExpectedBridge, TakeErrorOnSuccessIsInvalid) {
  auto value = Ok(7);
  Error e = errpp::TakeError(value);
  EXPECT_FALSE(e.Valid());
}

TEST(ExpectedBridge, TakeErrorOnFailureReturnsError) {
  auto value = Fail();
  Error e = errpp::TakeError(value);
  EXPECT_TRUE(e.Valid());
  EXPECT_EQ(e.GetCode().Name(), std::string_view("BOOM"));
  EXPECT_TRUE(e.GetKind() == Kind::kInternal);
}

TEST(ExpectedBridge, ForwardPassesValueThrough) {
  auto forwarded = errpp::Forward(Ok(42));
  EXPECT_TRUE(forwarded.has_value());
  EXPECT_EQ(*forwarded, 42);
}

TEST(ExpectedBridge, ForwardPassesErrorThrough) {
  auto forwarded = errpp::Forward(Fail());
  EXPECT_FALSE(forwarded.has_value());
  EXPECT_EQ(forwarded.error().GetCode().Name(), std::string_view("BOOM"));
}

TEST(ExpectedBridge, FromErrorCodeKeepsMessageAndCategory) {
  const std::error_code ec = std::make_error_code(std::errc::not_enough_memory);
  Error e = FromErrorCode(ec, Kind::kResourceExhausted);
  EXPECT_TRUE(e.Valid());
  EXPECT_TRUE(e.GetKind() == Kind::kResourceExhausted);
  EXPECT_FALSE(e.Message().empty());
  EXPECT_EQ(e.GetCode().Name(),
            std::string("generic:") + std::to_string(ec.value()));
  // 类别名进 fields，便于区分同值的不同错误域。
  EXPECT_EQ(e.Fields().size(), std::size_t{1});
  EXPECT_EQ(e.Fields()[0].key, std::string("error_category"));
}

TEST(ExpectedBridge, FromErrorCodeOnSuccessIsInvalid) {
  Error e = FromErrorCode(std::error_code{});
  EXPECT_FALSE(e.Valid());
}

TEST(ExpectedBridge, FromErrnoUsesGenericCategory) {
  Error e = FromErrno(2, Kind::kNotFound);  // ENOENT
  EXPECT_TRUE(e.Valid());
  EXPECT_TRUE(e.IsKind(Kind::kNotFound));
  EXPECT_EQ(e.Fields()[0].value, std::string("generic"));
}

