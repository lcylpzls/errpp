// 多错误聚合。
//
// 用途：一次操作产生多个独立错误时（批量校验、批量写入），把它们收集成一组
// 一起返回，而不是只保留第一个。
//
// 查询只做「任一匹配」：Is(code) / IsKind(kind) 命中任意一个成员即为真。
// 不提供按类型下转的接口（本库不使用 RTTI），也不做去重与排序——
// 保留调用方的产生顺序，便于对照业务流水定位。

#ifndef ERRPP_INCLUDE_ERRPP_AGGREGATE_HH_
#define ERRPP_INCLUDE_ERRPP_AGGREGATE_HH_

#include <cstddef>
#include <vector>

#include "errpp/code.hh"
#include "errpp/error.hh"
#include "errpp/kind.hh"

namespace errpp {

/// 一组错误。可追加、可遍历、可做任一匹配查询。
class Aggregate {
 public:
  Aggregate() = default;
  explicit Aggregate(std::vector<Error> errors);

  /// 追加一个错误；无效错误被忽略。返回自身以便链式调用。
  Aggregate& Add(Error error);
  /// 合并另一组错误。
  Aggregate& Add(Aggregate other);

  [[nodiscard]] bool Empty() const noexcept { return errors_.empty(); }
  [[nodiscard]] std::size_t Size() const noexcept { return errors_.size(); }
  [[nodiscard]] const std::vector<Error>& Errors() const noexcept {
    return errors_;
  }

  /// 下标访问，调用方保证 index < Size()（不抛异常，越界是未定义行为）。
  [[nodiscard]] const Error& operator[](std::size_t index) const noexcept {
    return errors_[index];
  }

  /// 任一成员（含其 cause 链）匹配该错误码。
  [[nodiscard]] bool Is(const Code& code) const noexcept;
  /// 任一成员（含其 cause 链）匹配该大类。
  [[nodiscard]] bool IsKind(Kind kind) const noexcept;

 private:
  std::vector<Error> errors_;
};

}  // namespace errpp

#endif  // ERRPP_INCLUDE_ERRPP_AGGREGATE_HH_
