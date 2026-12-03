// std::formatter 特化：让 Error 可以直接参与 std::format。
//
// 公共接口不抛异常。std::format 自身在格式串非法时会抛 std::format_error，
// 但只要本特化不抛，库就没有抛出路径。因此这里的 parse()
// 会吞掉任意格式说明符（跳到 '}'），不做校验、不抛错：
//   std::format("{}", err)        → JSON
//   std::format("{:任意}", err)   → 同上，说明符被忽略
// 这样调用方即使写错说明符，也只会得到 JSON 文本，不会触发异常。

#ifndef ERRPP_INCLUDE_ERRPP_FORMAT_HH_
#define ERRPP_INCLUDE_ERRPP_FORMAT_HH_

#include <algorithm>
#include <format>
#include <string>

#include "errpp/json.hh"

template <>
struct std::formatter<errpp::Error> {
  /// 忽略任意格式说明符，只定位到结束的 '}'，保证不抛 format_error。
  constexpr auto parse(std::format_parse_context& ctx) {
    auto it = ctx.begin();
    while (it != ctx.end() && *it != '}') ++it;
    return it;
  }

  auto format(const errpp::Error& error, std::format_context& ctx) const {
    const std::string text = errpp::ToJson(error);
    return std::copy(text.begin(), text.end(), ctx.out());
  }
};

#endif  // ERRPP_INCLUDE_ERRPP_FORMAT_HH_
