// 静态初始化测试：本翻译单元在 main 之前构造一个 Error。
//
// 关键约束：跨 TU 的静态初始化顺序**未定义**，所以这里只做「自己构造好」，
// 绝不在静态期去读另一个 TU 的静态对象。

#include "errpp/error.hh"

namespace {

errpp::Error g_error_a(errpp::Code{"STATIC_A"}, errpp::Kind::kInternal,
                       "来自 A 单元");

}  // namespace

const errpp::Error& StaticErrorA() { return g_error_a; }
