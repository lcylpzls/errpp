// JSON 线格式实现。
//
// 这里是 errpp 唯一接触 JSON 后端的地方：公开头文件只暴露 std::string，
// json++ 与 yyjson 的类型都封在本文件内。更换后端不改公开 API 与线格式。

#include "errpp/json.hh"

#include "jsonpp.hh"

#include "observe_internal.hh"

namespace errpp {

namespace {

// 在同一个 MutDocument 内递归构造错误对象：
// 子对象必须由同一个文档分配，不能另开一个文档再拼接。
void AppendError(jsonpp::MutDocument& doc, jsonpp::MutValue obj,
                 const Error& error) {
  doc.Add(obj, "code", doc.String(error.GetCode().Name()));
  doc.Add(obj, "kind", doc.String(KindName(error.GetKind())));

  if (!error.Message().empty()) {
    doc.Add(obj, "message", doc.String(error.Message()));
  }

  if (!error.Fields().empty()) {
    jsonpp::MutValue fields = doc.Array();
    for (const Field& field : error.Fields()) {
      jsonpp::MutValue item = doc.Object();
      doc.Add(item, "key", doc.String(field.key));
      doc.Add(item, "value", doc.String(field.value));
      doc.Append(fields, item);
    }
    doc.Add(obj, "fields", fields);
  }

  if (const Error* cause = error.Cause()) {
    jsonpp::MutValue child = doc.Object();
    AppendError(doc, child, *cause);
    doc.Add(obj, "cause", child);
  }
}

}  // namespace

std::string ToJson(const Error& error) {
  if (!error.Valid()) return "null";

  jsonpp::MutDocument doc;
  jsonpp::MutValue root = doc.Object();
  doc.SetRoot(root);
  AppendError(doc, root, error);

  auto text = jsonpp::Write(doc);
  if (!text.has_value()) return "null";
  internal::RecordSerialized();
  return *text;
}

}  // namespace errpp
