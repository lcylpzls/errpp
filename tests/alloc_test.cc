// 分配行为验证。
//
// 目的：把「哪些操作会分配、分配几次」变成可执行的数字，避免以后有人
// 误以为这条路径是零分配。这里不做优化，只做计量。
//
// 统计方式：在测试二进制内替换全局 operator new/delete，统计调用次数。
//
// 消毒器下关闭计量：ASan 接管了 new/delete 的记账，自己再替换会导致
// alloc-dealloc-mismatch 误报。这不是库的问题，是计量手段与消毒器不兼容。

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <new>

#include <gtest/gtest.h>

#include "errpp/error.hh"
#include "errpp/json.hh"

namespace {

#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
#define ERRPP_ALLOC_COUNTING 0
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
#define ERRPP_ALLOC_COUNTING 0
#else
#define ERRPP_ALLOC_COUNTING 1
#endif
#else
#define ERRPP_ALLOC_COUNTING 1
#endif

std::atomic<std::size_t> g_allocs{0};

std::size_t CountAllocs(void (*fn)()) {
  const std::size_t before = g_allocs.load();
  fn();
  return g_allocs.load() - before;
}

errpp::Error* g_scratch = nullptr;
std::string g_text;

void MakeError() {
  g_scratch =
      new errpp::Error(errpp::Code{"A"}, errpp::Kind::kInternal, "消息");
  delete g_scratch;
}

void SerializeError() {
  errpp::Error e(errpp::Code{"A"}, errpp::Kind::kInternal, "消息");
  g_text = errpp::ToJson(e);
}

}  // namespace

#if ERRPP_ALLOC_COUNTING
void* operator new(std::size_t size) {
  g_allocs.fetch_add(1, std::memory_order_relaxed);
  void* p = std::malloc(size);
  if (p == nullptr) throw std::bad_alloc();
  return p;
}

void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
#endif

TEST(Allocation, ErrorConstructionAllocates) {
#if !ERRPP_ALLOC_COUNTING
  GTEST_SKIP() << "消毒器接管了 new/delete，本用例不计量";
#else
  // 不是零分配：回溯与消息都会分配。这里锁定量级，防止无意增加分配。
  //
  // 先热身一次再测：首次调用可能触发运行时的一次性分配（如 glibc backtrace
  // 的缓存），那不是每条错误都要付的成本。
  // 注意：具体次数随平台 / 标准库而变，所以只卡上界，不卡精确值。
  (void)CountAllocs(&MakeError);
  const std::size_t allocs = CountAllocs(&MakeError);
  std::printf("  Error 构造分配次数（稳态）：%zu\n", allocs);
  EXPECT_GE(allocs, std::size_t{1});
  EXPECT_LE(allocs, std::size_t{24});
#endif
}

TEST(Allocation, ToJsonAllocates) {
#if !ERRPP_ALLOC_COUNTING
  GTEST_SKIP() << "消毒器接管了 new/delete，本用例不计量";
#else
  (void)CountAllocs(&SerializeError);
  const std::size_t allocs = CountAllocs(&SerializeError);
  std::printf("  Error 构造 + ToJson 分配次数（稳态）：%zu\n", allocs);
  EXPECT_GE(allocs, std::size_t{2});
  EXPECT_LE(allocs, std::size_t{96});
#endif
}

TEST(Allocation, ToJsonResultIsOwnedCopy) {
  // 明确记录：ToJson 返回 std::string，是拷贝出来的，不是零拷贝视图。
  errpp::Error e(errpp::Code{"A"}, errpp::Kind::kInternal, "消息");
  const std::string a = errpp::ToJson(e);
  const std::string b = errpp::ToJson(e);
  EXPECT_EQ(a, b);
  EXPECT_NE(a.data(), b.data());
}
