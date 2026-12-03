#include "errpp/expected.hh"

#include <string>

namespace errpp {

Error FromErrorCode(std::error_code ec, Kind kind,
                    std::source_location where) {
  if (!ec) return Error{};
  // 码名取「类别:值」，例如 generic:2、system:5。
  // 只写数值会让不同错误域的同值互相混淆，带上类别后天然唯一。
  const std::string name =
      std::string(ec.category().name()) + ":" + std::to_string(ec.value());
  // 码名是运行期拼出来的，必须让 Error 自己持有存储，不能传临时字符串的视图。
  Error e = Error::WithOwnedCode(name, kind, ec.message(), where);
  return e.With("error_category", ec.category().name());
}

Error FromErrno(int errno_value, Kind kind, std::source_location where) {
  return FromErrorCode(std::error_code(errno_value, std::generic_category()),
                       kind, where);
}

}  // namespace errpp
