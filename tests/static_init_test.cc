// 静态初始化可用性测试。
//
// 关注三件事：
//   1. 在 main 之前构造的 Error 到 main 时内容完整；
//   2. 库内部的静态对象（计数器、回调槽）是函数内静态，首次使用时才初始化，
//      因此不参与「跨 TU 初始化顺序」这个问题；
//   3. 跨 TU 的组合必须等到 main 之后再做——静态期互相读取是未定义行为。

#include "errpp/json.hh"
#include "errpp/observe.hh"
#include <gtest/gtest.h>

#include <string>

const errpp::Error& StaticErrorA();
const errpp::Error& StaticErrorB();

TEST(StaticInit, ErrorsAreConstructedBeforeMain) {
  EXPECT_TRUE(StaticErrorA().Valid());
  EXPECT_TRUE(StaticErrorB().Valid());
  EXPECT_EQ(StaticErrorA().GetCode().Name(), std::string_view("STATIC_A"));
  EXPECT_EQ(StaticErrorB().GetCode().Name(), std::string_view("STATIC_B"));
}

TEST(StaticInit, CrossUnitCompositionHappensAfterMain) {
  // 静态期不能互相读取，main 之后组合是安全的。
  const errpp::Error combined = StaticErrorB().WithCause(StaticErrorA());
  ASSERT_TRUE(combined.Cause() != nullptr);
  EXPECT_EQ(combined.Cause()->GetCode().Name(), std::string_view("STATIC_A"));
  EXPECT_TRUE(combined.Is(errpp::Code{"STATIC_A"}));
}

TEST(StaticInit, StaticErrorsSerialize) {
  const std::string json = errpp::ToJson(StaticErrorA());
  EXPECT_TRUE(json.find("STATIC_A") != std::string::npos);
}

TEST(StaticInit, LibraryStaticsAreLazy) {
  // 计数器与回调槽都是函数内静态：第一次访问时初始化，
  // 因此它们的构造顺序与其它 TU 无关。这里断言它们可用且已计入静态错误。
  const errpp::Counters counters = errpp::SnapshotCounters();
  EXPECT_TRUE(counters.created >= 2);
}
