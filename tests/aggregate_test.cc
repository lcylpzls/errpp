// Aggregate 契约测试。

#include "errpp/aggregate.hh"
#include <gtest/gtest.h>

using errpp::Aggregate;
using errpp::Code;
using errpp::Error;
using errpp::Kind;

namespace {

constexpr Code kA{"A_FAIL"};
constexpr Code kB{"B_FAIL"};
constexpr Code kC{"C_FAIL"};

Error Make(const Code& code, Kind kind) { return Error(code, kind); }

}  // namespace

TEST(Aggregate, EmptyAggregate) {
  Aggregate agg;
  EXPECT_TRUE(agg.Empty());
  EXPECT_EQ(agg.Size(), std::size_t{0});
  EXPECT_FALSE(agg.Is(kA));
}

TEST(Aggregate, AddKeepsOrderAndIgnoresInvalid) {
  Aggregate agg;
  agg.Add(Make(kA, Kind::kInvalidArgument))
      .Add(Error{})  // 无效，被忽略
      .Add(Make(kB, Kind::kInternal));

  EXPECT_EQ(agg.Size(), std::size_t{2});
  EXPECT_EQ(agg[0].GetCode().Name(), std::string_view("A_FAIL"));
  EXPECT_EQ(agg[1].GetCode().Name(), std::string_view("B_FAIL"));
}

TEST(Aggregate, AddAggregateMerges) {
  Aggregate first;
  first.Add(Make(kA, Kind::kInternal));

  Aggregate second;
  second.Add(Make(kB, Kind::kNotFound));
  second.Add(Make(kC, Kind::kAborted));

  first.Add(std::move(second));
  EXPECT_EQ(first.Size(), std::size_t{3});
  EXPECT_EQ(first[2].GetCode().Name(), std::string_view("C_FAIL"));
  EXPECT_TRUE(second.Empty());
}

TEST(Aggregate, IsMatchesAnyMember) {
  Aggregate agg;
  agg.Add(Make(kA, Kind::kInvalidArgument));
  agg.Add(Make(kB, Kind::kInternal));

  EXPECT_TRUE(agg.Is(kA));
  EXPECT_TRUE(agg.Is(kB));
  EXPECT_FALSE(agg.Is(kC));

  EXPECT_TRUE(agg.IsKind(Kind::kInvalidArgument));
  EXPECT_TRUE(agg.IsKind(Kind::kInternal));
  EXPECT_FALSE(agg.IsKind(Kind::kNotFound));
}

TEST(Aggregate, IsSeesCauseChainOfMembers) {
  Error wrapped = Make(kA, Kind::kInternal).WithCause(Make(kC, Kind::kUnavailable));
  Aggregate agg;
  agg.Add(wrapped);

  // 直接码命中
  EXPECT_TRUE(agg.Is(kA));
  // 原因链上的码也能命中
  EXPECT_TRUE(agg.Is(kC));
  EXPECT_TRUE(agg.IsKind(Kind::kUnavailable));
}

TEST(Aggregate, ConstructFromVectorDropsInvalid) {
  std::vector<Error> errors;
  errors.push_back(Make(kA, Kind::kInternal));
  errors.push_back(Error{});
  errors.push_back(Make(kB, Kind::kNotFound));

  Aggregate agg(std::move(errors));
  EXPECT_EQ(agg.Size(), std::size_t{2});
}

