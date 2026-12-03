// 静态初始化测试的另一半。
//
// 这里**故意不**在静态期读取另一个 TU 的对象：C++ 不保证跨 TU 的初始化顺序，
// 那样写就是未定义行为（实测 GCC 上会崩）。跨 TU 的组合留到 main 之后再做。

#include "errpp/error.hh"

namespace {

errpp::Error g_error_b(errpp::Code{"STATIC_B"}, errpp::Kind::kUnavailable,
                       "来自 B 单元");

}  // namespace

const errpp::Error& StaticErrorB() { return g_error_b; }
