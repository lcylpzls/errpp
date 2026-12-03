// 观测计数与回调测试。

#include "errpp/json.hh"
#include "errpp/observe.hh"
#include <gtest/gtest.h>

using errpp::Code;
using errpp::Counters;
using errpp::Error;
using errpp::Kind;
using errpp::ResetCounters;
using errpp::ClearCreateHook;
using errpp::InstallCreateHook;
using errpp::SnapshotCounters;

namespace {

constexpr Code kA{"A_FAIL"};

int g_hook_calls = 0;
std::string g_last_code;

void CountingHook(const Error& error, void* user) {
  ++g_hook_calls;
  g_last_code = std::string(error.GetCode().Name());
  if (user != nullptr) ++*static_cast<int*>(user);
}

}  // namespace

TEST(Observe, CreatedCounterTracksConstruction) {
  ResetCounters();
  const Counters before = SnapshotCounters();
  Error a(kA, Kind::kInternal);
  Error b(kA, Kind::kNotFound);
  Error ignored;  // 默认构造不算「创建出的错误」
  const Counters after = SnapshotCounters();
  EXPECT_EQ(after.created - before.created, std::uint64_t{2});
}

TEST(Observe, QueriedCounterTracksIsAndIsKind) {
  ResetCounters();
  Error e(kA, Kind::kInternal);
  (void)e.Is(kA);
  (void)e.IsKind(Kind::kInternal);
  EXPECT_EQ(SnapshotCounters().queried, std::uint64_t{2});
}

TEST(Observe, SerializedCounterTracksToJson) {
  ResetCounters();
  Error e(kA, Kind::kInternal);
  (void)errpp::ToJson(e);
  (void)errpp::ToJson(e);
  EXPECT_EQ(SnapshotCounters().serialized, std::uint64_t{2});
}

TEST(Observe, ResetClearsCounters) {
  Error a(kA, Kind::kInternal);
  (void)a.Is(kA);
  ResetCounters();
  const Counters now = SnapshotCounters();
  EXPECT_EQ(now.created, std::uint64_t{0});
  EXPECT_EQ(now.queried, std::uint64_t{0});
  EXPECT_EQ(now.serialized, std::uint64_t{0});
}

TEST(Observe, CreateHookReceivesError) {
  ResetCounters();
  g_hook_calls = 0;
  g_last_code.clear();
  int user_value = 0;
  ClearCreateHook();
  EXPECT_TRUE(InstallCreateHook(&CountingHook, &user_value));
  // 二次安装必须失败，且不覆盖已有回调。
  EXPECT_FALSE(InstallCreateHook(&CountingHook, nullptr));

  Error e(kA, Kind::kInternal);
  EXPECT_EQ(g_hook_calls, 1);
  EXPECT_EQ(g_last_code, std::string("A_FAIL"));
  EXPECT_EQ(user_value, 1);

  ClearCreateHook();
  Error after(kA, Kind::kInternal);
  (void)after;
  EXPECT_EQ(g_hook_calls, 1);  // 解除后不再触发
}

