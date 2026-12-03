// 并发与观测计数的正确性测试。
//
// 目的：把「计数器是原子量」这件事变成可执行的证据，并用 TSan 在 Linux 上
// 检查真实数据竞争（本文件不引入锁，全部依赖原子量）。

#include "errpp/json.hh"
#include "errpp/observe.hh"
#include <gtest/gtest.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

using errpp::Code;
using errpp::Error;
using errpp::Kind;
using errpp::ResetCounters;
using errpp::ClearCreateHook;
using errpp::InstallCreateHook;
using errpp::SnapshotCounters;

namespace {

constexpr Code kConcurrent{"CONCURRENT_FAIL"};
std::atomic<int> g_hook_hits{0};

void CountingHook(const Error& error, void* user) {
  (void)user;
  if (error.GetKind() == Kind::kInternal) g_hook_hits.fetch_add(1);
}

}  // namespace

TEST(Concurrency, CountersAreLockFreeOnThisPlatform) {
  // 目标平台均为 64 位，原子计数应当无锁；这里把假设变成断言。
  std::atomic<std::uint64_t> probe{0};
  EXPECT_TRUE(probe.is_lock_free());
}

TEST(Concurrency, CountersSurviveConcurrentCreation) {
  ResetCounters();
  constexpr int kThreads = 4;
  constexpr int kPerThread = 500;

  std::vector<std::thread> workers;
  workers.reserve(kThreads);
  for (int t = 0; t < kThreads; ++t) {
    workers.emplace_back([] {
      for (int i = 0; i < kPerThread; ++i) {
        Error e(kConcurrent, Kind::kInternal, "并发");
        (void)e.Is(kConcurrent);
      }
    });
  }
  for (std::thread& worker : workers) worker.join();

  const auto counters = SnapshotCounters();
  EXPECT_EQ(counters.created,
            static_cast<std::uint64_t>(kThreads) * kPerThread);
  EXPECT_EQ(counters.queried,
            static_cast<std::uint64_t>(kThreads) * kPerThread);
}

TEST(Concurrency, HookIsCalledFromEveryThread) {
  ResetCounters();
  g_hook_hits.store(0);
  ClearCreateHook();
  EXPECT_TRUE(InstallCreateHook(&CountingHook, nullptr));

  constexpr int kThreads = 4;
  constexpr int kPerThread = 250;
  std::vector<std::thread> workers;
  workers.reserve(kThreads);
  for (int t = 0; t < kThreads; ++t) {
    workers.emplace_back([] {
      for (int i = 0; i < kPerThread; ++i) {
        Error e(kConcurrent, Kind::kInternal);
        (void)e;
      }
    });
  }
  for (std::thread& worker : workers) worker.join();
  ClearCreateHook();

  EXPECT_EQ(g_hook_hits.load(), kThreads * kPerThread);
}

TEST(Concurrency, HookInstallsExactlyOnceUnderRace) {
  // 8 条线程同时抢着装回调：必须恰好一个成功，其余返回 false。
  ClearCreateHook();
  std::atomic<int> successes{0};
  std::atomic<bool> go{false};
  constexpr int kRacers = 8;

  std::vector<std::thread> racers;
  racers.reserve(kRacers);
  for (int i = 0; i < kRacers; ++i) {
    racers.emplace_back([&successes, &go] {
      while (!go.load(std::memory_order_acquire)) {
        std::this_thread::yield();
      }
      if (InstallCreateHook(&CountingHook, nullptr)) {
        successes.fetch_add(1, std::memory_order_relaxed);
      }
    });
  }
  go.store(true, std::memory_order_release);
  for (std::thread& racer : racers) racer.join();

  EXPECT_EQ(successes.load(), 1);
  // 再装一次也必须失败。
  EXPECT_FALSE(InstallCreateHook(&CountingHook, nullptr));
  ClearCreateHook();
}

TEST(Concurrency, ConcurrentSerializationIsSafe) {
  constexpr int kThreads = 4;
  constexpr int kPerThread = 100;
  std::atomic<int> ok{0};

  std::vector<std::thread> workers;
  workers.reserve(kThreads);
  for (int t = 0; t < kThreads; ++t) {
    workers.emplace_back([&ok] {
      for (int i = 0; i < kPerThread; ++i) {
        Error e = Error(kConcurrent, Kind::kInternal, "并发").With("i", "x");
        const std::string json = errpp::ToJson(e);
        if (json.find("CONCURRENT_FAIL") != std::string::npos) ok.fetch_add(1);
      }
    });
  }
  for (std::thread& worker : workers) worker.join();

  EXPECT_EQ(ok.load(), kThreads * kPerThread);
}

