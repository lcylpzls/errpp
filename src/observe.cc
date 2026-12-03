#include "errpp/observe.hh"

#include <atomic>

#include "observe_internal.hh"

namespace errpp {

namespace {

// 函数内静态：避免静态初始化顺序问题，也保证计数只在首次使用时初始化。
std::atomic<std::uint64_t>& CreatedCounter() {
  static std::atomic<std::uint64_t> value{0};
  return value;
}
std::atomic<std::uint64_t>& QueriedCounter() {
  static std::atomic<std::uint64_t> value{0};
  return value;
}
std::atomic<std::uint64_t>& SerializedCounter() {
  static std::atomic<std::uint64_t> value{0};
  return value;
}

// 回调安装用三段状态机：0=未安装，1=安装中，2=就绪。
// 这样「先写载荷、再发布就绪」的顺序有保证，读者不会读到半成品。
enum HookState : int { kHookEmpty = 0, kHookInstalling = 1, kHookReady = 2 };

std::atomic<int>& HookStateSlot() {
  static std::atomic<int> state{kHookEmpty};
  return state;
}

struct HookRecord {
  CreateHook hook = nullptr;
  void* user = nullptr;
};

// 载荷只在状态为 kHookInstalling 时可写，其余时刻只读。
HookRecord& HookStorage() {
  static HookRecord record;
  return record;
}

}  // namespace

Counters SnapshotCounters() noexcept {
  return Counters{CreatedCounter().load(std::memory_order_relaxed),
                  QueriedCounter().load(std::memory_order_relaxed),
                  SerializedCounter().load(std::memory_order_relaxed)};
}

void ResetCounters() noexcept {
  CreatedCounter().store(0, std::memory_order_relaxed);
  QueriedCounter().store(0, std::memory_order_relaxed);
  SerializedCounter().store(0, std::memory_order_relaxed);
}

bool InstallCreateHook(CreateHook hook, void* user) noexcept {
  int expected = kHookEmpty;
  if (!HookStateSlot().compare_exchange_strong(expected, kHookInstalling,
                                              std::memory_order_acq_rel)) {
    return false;  // 已被别人占用（或已安装）
  }
  HookStorage().hook = hook;
  HookStorage().user = user;
  HookStateSlot().store(kHookReady, std::memory_order_release);
  return true;
}

void ClearCreateHook() noexcept {
  HookStorage().hook = nullptr;
  HookStorage().user = nullptr;
  HookStateSlot().store(kHookEmpty, std::memory_order_release);
}

namespace internal {

void RecordCreated(const Error& error) noexcept {
#if ERRPP_ENABLE_OBSERVE
  CreatedCounter().fetch_add(1, std::memory_order_relaxed);
  if (HookStateSlot().load(std::memory_order_acquire) == kHookReady) {
    const HookRecord& record = HookStorage();
    if (record.hook != nullptr) record.hook(error, record.user);
  }
#else
  (void)error;
#endif
}

void RecordQueried() noexcept {
#if ERRPP_ENABLE_OBSERVE
  QueriedCounter().fetch_add(1, std::memory_order_relaxed);
#endif
}

void RecordSerialized() noexcept {
#if ERRPP_ENABLE_OBSERVE
  SerializedCounter().fetch_add(1, std::memory_order_relaxed);
#endif
}

}  // namespace internal

}  // namespace errpp
