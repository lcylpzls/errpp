// 本文件目前只为让 errpp 成为可编译的静态库而存在：
// kind.h 全部是 constexpr，没有需要落到 .cc 的实现。
// 后续 Error 值对象实现会落在 src/error.cc，届时本文件可以删除。

#include "errpp/kind.hh"

namespace errpp {

namespace {

// 编译期自检：Kind 数量与名称表必须同步。
static_assert(static_cast<int>(Kind::kCount) == 17,
              "Kind 数量与文档不一致");
static_assert(KindName(Kind::kOk) == std::string_view("ok"));

}  // namespace

}  // namespace errpp
