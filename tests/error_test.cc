// Error 值对象契约测试。

#include "errpp/error.hh"
#include <gtest/gtest.h>

using errpp::Code;
using errpp::Error;
using errpp::Kind;

namespace {

constexpr Code kOrderFail{"ORDER_FAIL", "下单失败"};
constexpr Code kDbTimeout{"DB_TIMEOUT"};

}  // namespace

TEST(ErrorValue, DefaultErrorIsInvalid) {
  Error e;
  EXPECT_FALSE(e.Valid());
  EXPECT_FALSE(static_cast<bool>(e));
  EXPECT_TRUE(e.Cause() == nullptr);
}

TEST(ErrorValue, ConstructionKeepsEveryPart) {
  Error e(kOrderFail, Kind::kUnavailable, "下游无响应");
  EXPECT_TRUE(e.Valid());
  EXPECT_EQ(e.GetCode().Name(), std::string_view("ORDER_FAIL"));
  EXPECT_TRUE(e.GetKind() == Kind::kUnavailable);
  EXPECT_EQ(e.Message(), std::string_view("下游无响应"));
  EXPECT_TRUE(e.Fields().empty());
  // 默认 source_location 取到的是测试文件。
  EXPECT_TRUE(std::string_view(e.Where().file_name()).find("error_test.cc") !=
              std::string_view::npos);
  EXPECT_TRUE(e.Where().line() > 0);
}

TEST(ErrorValue, WithIsImmutable) {
  Error base(kOrderFail, Kind::kInternal, "失败");
  Error with_id = base.With("order_id", "10086");
  EXPECT_EQ(base.Fields().size(), std::size_t{0});
  EXPECT_EQ(with_id.Fields().size(), std::size_t{1});
  EXPECT_EQ(with_id.Fields()[0].key, std::string("order_id"));
  EXPECT_EQ(with_id.Fields()[0].value, std::string("10086"));

  Error with_two = with_id.With("user", "alice");
  EXPECT_EQ(with_id.Fields().size(), std::size_t{1});
  EXPECT_EQ(with_two.Fields().size(), std::size_t{2});
  EXPECT_EQ(with_two.Fields()[1].key, std::string("user"));
}

TEST(ErrorValue, CauseChainKeepsOrder) {
  Error a(kOrderFail, Kind::kInternal, "下单失败");
  Error b(kDbTimeout, Kind::kUnavailable, "数据库超时");
  Error c(Code{"SOCKET_ERR"}, Kind::kUnavailable, "连接被重置");

  Error chained = a.WithCause(b).WithCause(c);
  const Error* first = chained.Cause();
  EXPECT_TRUE(first != nullptr);
  EXPECT_EQ(first->GetCode().Name(), std::string_view("DB_TIMEOUT"));
  const Error* second = first->Cause();
  EXPECT_TRUE(second != nullptr);
  EXPECT_EQ(second->GetCode().Name(), std::string_view("SOCKET_ERR"));
  EXPECT_TRUE(second->Cause() == nullptr);
}

TEST(ErrorValue, CauseIsSharedNotCopied) {
  Error a(kOrderFail, Kind::kInternal);
  Error b(kDbTimeout, Kind::kUnavailable);
  Error chained = a.WithCause(b);
  Error copy = chained;  // 拷贝错误本身，cause 链共享
  EXPECT_TRUE(copy.Cause() == chained.Cause());
}

TEST(ErrorValue, IsWalksTheChain) {
  Error a(kOrderFail, Kind::kInternal);
  Error b(kDbTimeout, Kind::kUnavailable);
  Error chained = a.WithCause(b);

  EXPECT_TRUE(chained.Is(kOrderFail));
  EXPECT_TRUE(chained.Is(kDbTimeout));
  EXPECT_FALSE(chained.Is(Code{"NOPE"}));

  EXPECT_TRUE(chained.IsKind(Kind::kInternal));
  EXPECT_TRUE(chained.IsKind(Kind::kUnavailable));
  EXPECT_FALSE(chained.IsKind(Kind::kNotFound));
}

TEST(ErrorValue, InvalidCauseIsIgnored) {
  Error a(kOrderFail, Kind::kInternal);
  Error chained = a.WithCause(Error{});
  EXPECT_TRUE(chained.Cause() == nullptr);
}

