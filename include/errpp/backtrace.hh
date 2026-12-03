// 调用栈采集。
//
// 三平台策略：
//   Windows / MinGW：CaptureStackBackTrace（kernel32，无需额外链接）
//   Linux：backtrace（glibc）
//   其它平台：不采集，返回空回溯
//
// 只保存返回地址，不在这里做符号解析以外的任何事；符号解析在 Linux 上用
// backtrace_symbols 完成；Windows 上符号化需要 DbgHelp 初始化，当前只给地址。
//
// 可用 ERRPP_ENABLE_BACKTRACE=0 在编译期整体关闭：此时 Error 不再持有回溯，
// 构造路径上也没有平台调用。

#ifndef ERRPP_INCLUDE_ERRPP_BACKTRACE_HH_
#define ERRPP_INCLUDE_ERRPP_BACKTRACE_HH_

#include <cstddef>
#include <string>
#include <vector>

#ifndef ERRPP_ENABLE_BACKTRACE
#if defined(_WIN32) || defined(__linux__)
#define ERRPP_ENABLE_BACKTRACE 1
#else
#define ERRPP_ENABLE_BACKTRACE 0
#endif
#endif

namespace errpp {

/// 一段调用栈：只保存返回地址，按发生顺序排列（第一帧离采集点最近）。
class Backtrace {
 public:
  Backtrace() = default;
  explicit Backtrace(std::vector<const void*> frames)
      : frames_(std::move(frames)) {}

  [[nodiscard]] bool Empty() const noexcept { return frames_.empty(); }
  [[nodiscard]] std::size_t Size() const noexcept { return frames_.size(); }
  [[nodiscard]] const void* operator[](std::size_t index) const noexcept {
    return frames_[index];
  }
  [[nodiscard]] const std::vector<const void*>& Frames() const noexcept {
    return frames_;
  }

  /// 尽力把地址解析成可读文本；无法解析时返回空列表。
  /// Linux 返回 `模块(符号+偏移) [地址]` 形式；Windows 返回空列表，只保留地址。
  [[nodiscard]] std::vector<std::string> Symbols() const;

 private:
  std::vector<const void*> frames_;
};

/// 采集当前调用栈。`skip` 是跳过的帧数（通常跳过采集函数自身），
/// `max` 是最多保留的帧数。`ERRPP_ENABLE_BACKTRACE=0` 时返回空回溯。
[[nodiscard]] Backtrace CaptureBacktrace(std::size_t skip = 1,
                                        std::size_t max = 32);

/// 把回溯渲染成多行文本，每行一帧；空回溯返回空串。
[[nodiscard]] std::string FormatBacktrace(const Backtrace& trace);

}  // namespace errpp

#endif  // ERRPP_INCLUDE_ERRPP_BACKTRACE_HH_
