// 结构化错误值对象。
//
// 设计取舍：
//   内存模型：值类型。Error 直接持有 message 与 fields，拷贝即深拷贝；
//     cause 链用 shared_ptr 共享，避免链式复制。错误不在热路径上，
//     「简单可推理」优先于「复制零成本」。
//   字段容器：std::vector<Field>，不设上限。真实错误通常只有几个字段，
//     人为加限制反而制造新的失败模式。
//   回溯：构造时采集调用栈（见 backtrace.hh），可用编译开关整体关闭；
//     同时用 source_location 记录构造点，即使关掉回溯也留得下来源位置。
//   查询：Is(code) / IsKind(kind) 沿 cause 链查找；不提供按类型下转的接口。
//
// 注意：拷贝一个 Error 会复制它的 message 与 fields，但 cause 链与回溯是共享的。

#ifndef ERRPP_INCLUDE_ERRPP_ERROR_HH_
#define ERRPP_INCLUDE_ERRPP_ERROR_HH_

#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <vector>

#include "errpp/backtrace.hh"
#include "errpp/code.hh"
#include "errpp/kind.hh"

namespace errpp {

/// 一个结构化字段。键与值都进入 JSON 线格式。
struct Field {
  std::string key;
  std::string value;
};

/// 结构化错误。默认构造表示「没有错误」。
class Error {
 public:
  Error() noexcept = default;

  /// 构造一个错误。`where` 默认取调用点。
  /// @note `code` 内的字符串必须是静态存储（字面量或 constexpr 常量）；
  ///       动态生成的码名请用 `WithOwnedCode()`，否则会悬垂。
  Error(Code code, Kind kind, std::string message = {},
        std::source_location where = std::source_location::current());

  /// 用动态生成的码名构造错误：码名的存储由错误对象自己持有，
  /// 因此系统错误码这类运行期拼出来的名字不会悬垂。
  [[nodiscard]] static Error WithOwnedCode(
      std::string code_name, Kind kind, std::string message = {},
      std::source_location where = std::source_location::current());

  [[nodiscard]] bool Valid() const noexcept { return valid_; }
  explicit operator bool() const noexcept { return valid_; }

  [[nodiscard]] const Code& GetCode() const noexcept { return code_; }
  [[nodiscard]] Kind GetKind() const noexcept { return kind_; }
  [[nodiscard]] std::string_view Message() const noexcept { return message_; }
  [[nodiscard]] std::source_location Where() const noexcept { return where_; }
  [[nodiscard]] const std::vector<Field>& Fields() const noexcept {
    return fields_;
  }
  /// 直接原因；没有时为 nullptr。
  [[nodiscard]] const Error* Cause() const noexcept {
    return cause_ ? cause_.get() : nullptr;
  }
  /// 构造处的调用栈；未开启回溯（ERRPP_ENABLE_BACKTRACE=0）时为 nullptr。
  [[nodiscard]] const Backtrace* Trace() const noexcept {
    return trace_ ? trace_.get() : nullptr;
  }

  /// 追加一个字段，返回新错误；原对象不变。
  [[nodiscard]] Error With(std::string_view key,
                           std::string_view value) const;
  /// 追加一条原因，返回新错误；原对象不变。
  [[nodiscard]] Error WithCause(Error cause) const;

  /// 本错误或其 cause 链上是否有该错误码。
  [[nodiscard]] bool Is(const Code& code) const noexcept;
  /// 本错误或其 cause 链上是否有该大类。
  [[nodiscard]] bool IsKind(Kind kind) const noexcept;

 private:
  bool valid_ = false;
  Code code_{};
  Kind kind_ = Kind::kUnknown;
  std::string message_;
  std::source_location where_{};
  std::vector<Field> fields_;
  std::shared_ptr<const Error> cause_;
  std::shared_ptr<const Backtrace> trace_;
  // 动态码名的存储；静态码（constexpr Code）时为空。
  std::shared_ptr<const std::string> code_storage_;
};

}  // namespace errpp

#endif  // ERRPP_INCLUDE_ERRPP_ERROR_HH_
