// 错误分类常量表与错误码的单元测试。

#include "errpp/code.hh"
#include "errpp/kind.hh"
#include <gtest/gtest.h>

using errpp::Category;
using errpp::Code;
using errpp::Kind;
using errpp::KindCategory;
using errpp::KindName;
using errpp::KindPolicy;

TEST(KindTable, KindNamesAreStable) {
  EXPECT_EQ(KindName(Kind::kOk), std::string_view("ok"));
  EXPECT_EQ(KindName(Kind::kInvalidArgument),
            std::string_view("invalid_argument"));
  EXPECT_EQ(KindName(Kind::kDeadlineExceeded),
            std::string_view("deadline_exceeded"));
  EXPECT_EQ(KindName(Kind::kDataLoss), std::string_view("data_loss"));
}

TEST(KindTable, AllKindsHaveNames) {
  const int count = static_cast<int>(Kind::kCount);
  EXPECT_EQ(count, 17);
  for (int i = 0; i < count; ++i) {
    const auto kind = static_cast<Kind>(i);
    EXPECT_FALSE(KindName(kind).empty());
  }
}

TEST(KindTable, CategoriesCoverEveryKind) {
  const int count = static_cast<int>(Kind::kCount);
  for (int i = 1; i < count; ++i) {
    const auto kind = static_cast<Kind>(i);
    EXPECT_TRUE(KindCategory(kind) != Category::kNone);
  }
  EXPECT_TRUE(KindCategory(Kind::kOk) == Category::kNone);
}

TEST(KindTable, CategoryMapping) {
  EXPECT_TRUE(KindCategory(Kind::kNotFound) == Category::kClient);
  EXPECT_TRUE(KindCategory(Kind::kInternal) == Category::kServer);
  EXPECT_TRUE(KindCategory(Kind::kUnavailable) == Category::kNetwork);
  EXPECT_TRUE(KindCategory(Kind::kResourceExhausted) == Category::kResource);
  EXPECT_TRUE(KindCategory(Kind::kAborted) == Category::kState);
  EXPECT_TRUE(KindCategory(Kind::kUnknown) == Category::kUnknown);
}

TEST(KindTable, PolicyDefaults) {
  EXPECT_TRUE(KindPolicy(Kind::kUnavailable).retryable);
  EXPECT_TRUE(KindPolicy(Kind::kDeadlineExceeded).retryable);
  EXPECT_FALSE(KindPolicy(Kind::kInvalidArgument).retryable);
  EXPECT_TRUE(KindPolicy(Kind::kInternal).alert);
  EXPECT_TRUE(KindPolicy(Kind::kNotFound).user_visible);
}

TEST(KindTable, CodeComparesByName) {
  constexpr Code a{"ORDER_FAIL", "下单失败"};
  constexpr Code b{"ORDER_FAIL"};
  constexpr Code c{"PAY_FAIL"};
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(a != c);
  EXPECT_EQ(a.Name(), std::string_view("ORDER_FAIL"));
  EXPECT_EQ(a.Description(), std::string_view("下单失败"));
  EXPECT_FALSE(a.Empty());
  EXPECT_TRUE(Code{}.Empty());
}

TEST(KindTable, KindTablesAreConstexpr) {
  static_assert(KindName(Kind::kInternal) == std::string_view("internal"));
  static_assert(KindCategory(Kind::kResourceExhausted) == Category::kResource);
  static_assert(KindPolicy(Kind::kUnavailable).retryable);
  EXPECT_TRUE(true);
}

