// 观测：计数器与创建回调。
//
// 设计要点：
//   * 不引入全局可变注册表——计数器是函数内静态的原子量，
//     没有静态初始化顺序问题。
//   * 默认开启，可用 ERRPP_ENABLE_OBSERVE=0 在编译期整体关闭，
//     关闭后构造与查询路径上不残留任何原子操作。
//   * 回调是函数指针 + 用户数据，不用 std::function，避免额外分配与异常。

#ifndef ERRPP_INCLUDE_ERRPP_OBSERVE_HH_
#define ERRPP_INCLUDE_ERRPP_OBSERVE_HH_

#include <cstdint>

#include "errpp/error.hh"

#ifndef ERRPP_ENABLE_OBSERVE
#define ERRPP_ENABLE_OBSERVE 1
#endif

namespace errpp {

/// 累计计数快照。
struct Counters {
  std::uint64_t created = 0;    ///< 构造出的有效错误数
  std::uint64_t queried = 0;    ///< Is / IsKind 调用次数
  std::uint64_t serialized = 0; ///< ToJson 成功的次数
};

/// 取当前计数。
[[nodiscard]] Counters SnapshotCounters() noexcept;

/// 清零全部计数（不解除回调）。测试与压测用。
void ResetCounters() noexcept;

/// 错误创建回调。在 Error 构造完成、返回给调用方之前被调用。
/// @warning 回调在构造路径上执行，必须快且不得抛异常；
///          回调内再构造 Error 会造成无限递归。
using CreateHook = void (*)(const Error& error, void* user);

/// 安装创建回调。
///
/// 契约：**只能在启动阶段调用，且只生效一次**。
/// 并发安装时只有一个线程成功，其余返回 false 且不覆盖已安装的回调；
/// 安装完成后回调对之后的每次 Error 构造可见。
/// @return true 表示本次安装成功，false 表示已有回调在生效。
bool InstallCreateHook(CreateHook hook, void* user) noexcept;

/// 移除已安装的回调。
/// @warning 仅供测试使用：调用前必须确保没有其他线程正在构造 Error，
///          否则读写会竞争。生产代码应在启动阶段装好后不再改动。
void ClearCreateHook() noexcept;

}  // namespace errpp

#endif  // ERRPP_INCLUDE_ERRPP_OBSERVE_HH_
