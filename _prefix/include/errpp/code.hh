// 错误码：一个稳定字符串 + 一段静态描述。
//
// 不设运行期注册表：错误码就是 constexpr 字符串常量，身份由内容决定。
// 好处是没有静态初始化顺序问题，也没有跨翻译单元的注册冲突；
// 代价是码名重复编译器不会报错，需要靠命名规范与代码评审把关。

#ifndef ERRPP_INCLUDE_ERRPP_CODE_HH_
#define ERRPP_INCLUDE_ERRPP_CODE_HH_

#include <string_view>

namespace errpp {

/// 错误码。构造开销为零，拷贝即拷贝两个 string_view。
class Code {
 public:
  constexpr Code() noexcept = default;
  constexpr explicit Code(std::string_view name,
                          std::string_view description = {}) noexcept
      : name_(name), description_(description) {}

  /// 稳定标识，例如 "ORDER_FAIL"；线格式输出此值。
  [[nodiscard]] constexpr std::string_view Name() const noexcept {
    return name_;
  }
  /// 面向开发者的描述，可为空；不进入线格式。
  [[nodiscard]] constexpr std::string_view Description() const noexcept {
    return description_;
  }
  [[nodiscard]] constexpr bool Empty() const noexcept { return name_.empty(); }

  friend constexpr bool operator==(const Code& a, const Code& b) noexcept {
    return a.name_ == b.name_;
  }
  friend constexpr bool operator!=(const Code& a, const Code& b) noexcept {
    return !(a == b);
  }

 private:
  std::string_view name_;
  std::string_view description_;
};

}  // namespace errpp

#endif  // ERRPP_INCLUDE_ERRPP_CODE_HH_
