// 双基线错误返回类型。
//
// C++23 有 std::expected，直接别名过去：调用方拿到的就是标准类型，
// 可以直接和标准库互操作。
//
// C++20 没有 std::expected，这里提供接口一致的最小实现：
//   has_value() / operator bool / operator* / operator-> / error()
// 以及 errpp::unexpected(E) 这个构造辅助。
//
// 两套实现只在各自的基线里出现：C++20 下不出现 std::expected 字样，
// C++23 下不退回降级路径。

#ifndef ERRPP_INCLUDE_ERRPP_EXPECTED_TYPE_HH_
#define ERRPP_INCLUDE_ERRPP_EXPECTED_TYPE_HH_

#include <cstddef>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>

// 用特性宏判断，不看编译器版本号。
// 注意：特性宏由 <version> 定义，必须先包含它再判断——否则同一份代码
// 会因为「之前有没有人包含过 <expected>」而选到不同的实现，造成 ODR 冲突。
#if defined(__has_include)
#if __has_include(<version>)
#include <version>
#endif
#endif

#if defined(__has_include)
#if __has_include(<expected>) && defined(__cpp_lib_expected) && \
    __cpp_lib_expected >= 202202L
#define ERRPP_HAS_STD_EXPECTED 1
#endif
#endif
#ifndef ERRPP_HAS_STD_EXPECTED
#define ERRPP_HAS_STD_EXPECTED 0
#endif

#if ERRPP_HAS_STD_EXPECTED

#include <expected>

namespace errpp {

template <class T, class E>
using Expected = std::expected<T, E>;

/// 构造一个错误态；C++23 下等价于 std::unexpected。
template <class E>
[[nodiscard]] auto unexpected(E&& e) {
  return std::unexpected<std::decay_t<E>>(std::forward<E>(e));
}

}  // namespace errpp

#else  // C++20 路径

namespace errpp {

/// 错误态包装，与 std::unexpected 接口一致。
template <class E>
class Unexpected {
 public:
  explicit Unexpected(E e) : error_(std::move(e)) {}

  [[nodiscard]] E& error() & noexcept { return error_; }
  [[nodiscard]] const E& error() const& noexcept { return error_; }
  [[nodiscard]] E&& error() && noexcept { return std::move(error_); }

 private:
  E error_;
};

/// 最小 expected 实现：只覆盖本库需要的接口，不做 monadic 组合子。
template <class T, class E>
class Expected {
 public:
  Expected(T value) : value_(std::move(value)) {}
  Expected(Unexpected<E> fail) : error_(std::move(fail).error()) {}

  [[nodiscard]] bool has_value() const noexcept {
    return value_.has_value();
  }
  explicit operator bool() const noexcept { return has_value(); }

  [[nodiscard]] T& operator*() & { return *value_; }
  [[nodiscard]] const T& operator*() const& { return *value_; }
  [[nodiscard]] T&& operator*() && { return std::move(*value_); }

  [[nodiscard]] T* operator->() { return &*value_; }
  [[nodiscard]] const T* operator->() const { return &*value_; }

  /// 与 std::expected 对齐的取值接口。
  [[nodiscard]] T& value() & { return *value_; }
  [[nodiscard]] const T& value() const& { return *value_; }
  [[nodiscard]] T&& value() && { return std::move(*value_); }

  [[nodiscard]] E& error() & noexcept { return error_; }
  [[nodiscard]] const E& error() const& noexcept { return error_; }
  [[nodiscard]] E&& error() && noexcept { return std::move(error_); }

 private:
  std::optional<T> value_;
  E error_{};
};

/// 构造一个错误态。
template <class E>
[[nodiscard]] Unexpected<std::decay_t<E>> unexpected(E&& e) {
  return Unexpected<std::decay_t<E>>(std::forward<E>(e));
}

}  // namespace errpp

#endif  // ERRPP_HAS_STD_EXPECTED

#endif  // ERRPP_INCLUDE_ERRPP_EXPECTED_TYPE_HH_
