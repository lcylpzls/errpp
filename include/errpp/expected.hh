// 与 std::expected / std::error_code 的互操作。
//
// 设计边界：
//   * 只提供「把 Error 放进 expected」与「从 expected 取出 Error」的薄辅助，
//     不包装 std::expected 本身，也不改变它的语义。
//   * std::error_code 桥接是单向的：errno / Win32 错误码 → Error，
//     不提供 Error → std::error_code——结构化错误压不回一个整数域。

#ifndef ERRPP_INCLUDE_ERRPP_EXPECTED_HH_
#define ERRPP_INCLUDE_ERRPP_EXPECTED_HH_

#include <expected>
#include <system_error>

#include "errpp/code.hh"
#include "errpp/error.hh"
#include "errpp/kind.hh"

namespace errpp {

/// 把 `std::error_code` 转成结构化错误。
/// 码名取 `类别:值`（例如 `generic:2`），消息取系统的描述文本，
/// 类别名同时写入 fields 的 `error_category`。
Error FromErrorCode(std::error_code ec,
                    Kind kind = Kind::kUnknown,
                    std::source_location where =
                        std::source_location::current());

/// 把 errno 值转成结构化错误，按 `std::generic_category()` 解释。
Error FromErrno(int errno_value,
                Kind kind = Kind::kUnknown,
                std::source_location where =
                    std::source_location::current());

/// 若 `expected` 处于错误态，取出其中的 `Error`；否则返回空错误。
template <class T>
[[nodiscard]] Error TakeError(const std::expected<T, Error>& value) {
  return value.has_value() ? Error{} : value.error();
}

/// 无异常传播：`expected` 有值时返回它，否则原样把错误传出去。
/// 用法：`return errpp::Forward(step());`
template <class T>
[[nodiscard]] std::expected<T, Error> Forward(std::expected<T, Error> value) {
  return value;
}

}  // namespace errpp

/// 可选糖：把内层错误原样向上传。
///
/// 用法：
///   std::expected<int, errpp::Error> Run() {
///     ERRPP_TRY(step, DoStep());
///     return *step + 1;
///   }
///
/// 宏只展开成「声明一个变量 + 一个显式 return」，不隐藏控制流；
/// 手写 if 仍然是基线写法，二者可以混用。
#define ERRPP_TRY(name, expr)                                    \
  auto&& name = (expr);                                          \
  if (!(name))                                                   \
    return ::std::unexpected(::std::move(name).error());          \
  static_assert(true, "ERRPP_TRY 需要以分号结尾")

#endif  // ERRPP_INCLUDE_ERRPP_EXPECTED_HH_
