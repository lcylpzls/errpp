// 错误的 JSON 线格式输出（只写不读）。
//
// 线格式固定为下列字段，新增字段只能追加、不改已有含义：
//   code     字符串，始终输出（无码时为空串）
//   kind     字符串，始终输出（稳定小写名）
//   message  字符串，为空时省略
//   fields   数组，元素为 {"key":…, "value":…}，为空时省略
//   cause    对象，结构与本文一致，无原因时省略
//
// 本头文件不包含 json++ / yyjson 的任何类型：JSON 后端只在 src/ 内可见，
// 换后端不影响公开 API 与线格式。

#ifndef ERRPP_INCLUDE_ERRPP_JSON_HH_
#define ERRPP_INCLUDE_ERRPP_JSON_HH_

#include <string>

#include "errpp/error.hh"

namespace errpp {

/// 把错误序列化成一行 JSON 文本。
/// 无效错误（默认构造）输出 `null`，不属于错误对象。
[[nodiscard]] std::string ToJson(const Error& error);

}  // namespace errpp

#endif  // ERRPP_INCLUDE_ERRPP_JSON_HH_
