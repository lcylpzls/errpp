# err++

[![CI](https://github.com/lcylpzls/errpp/actions/workflows/ci.yml/badge.svg)](https://github.com/lcylpzls/errpp/actions/workflows/ci.yml)

C++20 / C++23 的结构化错误库：用 `expected` 的返回值传播错误，不依赖异常。

> **语言基线**：C++23 下 `errpp::Expected<T, E>` 就是 `std::expected<T, E>`；
> C++20 下是库内等价实现。用 `-DERRPP_CXX_STANDARD=20` 切换（默认 23）。
一个错误不是一句话，而是**错误码 + 大类 + 消息 + 结构化字段 + 原因链 + 调用栈**，
并且可以直接序列化成一行 JSON 输出。

```cpp
auto result = LoadOrder(-1);
if (!result) {
  // {"code":"ORDER_FAIL","kind":"invalid_argument","message":"订单号非法",
  //  "fields":[{"key":"order_id","value":"-1"}]}
  std::printf("%s\n", errpp::ToJson(result.error()).c_str());
}
```

## 设计取向

| 取向 | 说明 |
| --- | --- |
| 无异常 | 公开接口不抛异常，错误一律通过返回值传播 |
| 结构化 | 错误由码、大类、消息、字段、原因链、调用栈组成，而不是一个字符串 |
| 只写不读 | 错误可以序列化成 JSON 交给别人，但本库**不解析**外部 JSON |
| 无全局可变状态 | 不设运行期错误码注册表；错误码是编译期常量 |
| 值语义 | `Error` 可直接拷贝、直接放进 `std::expected` |

## 能力

| 层 | 内容 |
| --- | --- |
| 值对象 | `Code`、`Kind`（17 类）、`Category`（6 组）、`Policy`、`Field`、`Error` |
| 上下文 | 不可变追加字段 `With()`、原因链 `WithCause()`、来源位置 `source_location` |
| 查询 | `Is(code)` / `IsKind(kind)` 沿原因链匹配 |
| 聚合 | `Aggregate` 收集多个错误，保留产生顺序，支持任一匹配查询 |
| 互操作 | `std::expected` 辅助、`std::error_code` 单向转换、`std::formatter` |
| 传输 | `ToJson()` 输出单行 JSON |
| 回溯 | 构造时采集调用栈，可编译期关闭 |
| 观测 | 构造 / 查询 / 序列化计数与创建回调 |

## 快速开始

```cpp
#include <cstdio>
#include <string>
#include <expected>

#include "errpp/error.hh"
#include "errpp/json.hh"

constexpr errpp::Code kOrderFail{"ORDER_FAIL", "下单失败"};

std::expected<int, errpp::Error> LoadOrder(int id) {
  if (id <= 0) {
    return std::unexpected(
        errpp::Error(kOrderFail, errpp::Kind::kInvalidArgument, "订单号非法")
            .With("order_id", std::to_string(id)));
  }
  return id * 2;
}

int main() {
  auto result = LoadOrder(-1);
  if (!result) {
    std::printf("%s\n", errpp::ToJson(result.error()).c_str());
    return 1;
  }
  std::printf("ok=%d\n", *result);
}
```

## 用法

### 构造错误

```cpp
constexpr errpp::Code kDbTimeout{"DB_TIMEOUT", "数据库超时"};

errpp::Error e(kDbTimeout, errpp::Kind::kUnavailable, "连接超时");
```

`Kind` 有 17 个取值，覆盖参数错误、权限、资源耗尽、内部错误、不可用等常见分类；
每个 `Kind` 自带默认处置策略（是否可重试、是否需告警、是否可展示给用户），
见 `KindPolicy()`。

### 追加字段（不可变）

```cpp
errpp::Error detailed = e.With("host", "db-01").With("timeout_ms", "3000");
// e 本身不变；detailed 是新的错误对象
```

### 挂原因链

```cpp
errpp::Error top(exec_code, errpp::Kind::kInternal, "下单失败");
errpp::Error chained = top.WithCause(e);   // 原因挂在链尾

chained.Is(kDbTimeout);            // true：原因链上匹配到
chained.IsKind(errpp::Kind::kUnavailable);  // true
```

### 在函数间传播

手写 `if` 是基线写法：

```cpp
auto step = DoStep();
if (!step) return std::unexpected(step.error());
```

也可以用一个不隐藏控制流的宏：

```cpp
std::expected<int, errpp::Error> Run() {
  ERRPP_TRY(step, DoStep());
  return *step + 1;
}
```

`ERRPP_TRY` 展开成「声明一个变量 + 一个显式 `return`」，没有 `goto`、没有隐藏分支。

### 输出 JSON

```cpp
std::string text = errpp::ToJson(chained);
// {"code":"ORDER_FAIL","kind":"internal","message":"下单失败",
//  "fields":[...],"cause":{"code":"DB_TIMEOUT",...}}
```

字段规则：

| 字段 | 规则 |
| --- | --- |
| `code` | 始终输出，无码时为空串 |
| `kind` | 始终输出，稳定小写名（如 `not_found`） |
| `message` | 为空时省略 |
| `fields` | 数组，元素为 `{"key":…,"value":…}`，为空时省略 |
| `cause` | 递归嵌套，无原因时省略 |

无效错误（默认构造的 `Error`）输出 `null`。

### 直接格式化

```cpp
std::string line = std::format("任务失败：{}", e);   // 内容是 JSON
```

### 系统错误码转换

```cpp
errpp::Error e = errpp::FromErrno(ENOENT, errpp::Kind::kNotFound);
// code = "generic:2"，类别名同时写入 fields.error_category
```

这是一条单向通道：整数错误码可以转成结构化错误，反过来不成立。

### 聚合多个错误

```cpp
errpp::Aggregate problems;
problems.Add(err_a).Add(err_b);

problems.IsKind(errpp::Kind::kInvalidArgument);  // 任一成员匹配即为真
problems.Size();
```

### 观测

```cpp
errpp::Counters c = errpp::SnapshotCounters();
// c.created / c.queried / c.serialized

errpp::InstallCreateHook(&OnError, nullptr);   // 只在启动阶段安装一次
```

计数器是函数内静态的原子量，多线程下安全。
定义 `ERRPP_ENABLE_OBSERVE=0` 可在编译期整体关闭。

### 调用栈

```cpp
if (const errpp::Backtrace* trace = e.Trace()) {
  std::string text = errpp::FormatBacktrace(*trace);
}
```

Windows 用 `CaptureStackBackTrace`，Linux 用 `backtrace`；
定义 `ERRPP_ENABLE_BACKTRACE=0` 可整体关闭。

## 构建

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

测试框架从仓库内的源码包解出，**配置阶段不需要网络**。

只想要库、不要测试：

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DERRPP_BUILD_TESTS=OFF
cmake --build build
```

产物是静态库 `errpp`，公开头文件在 `include/errpp/`。

### 作为子目录使用

```cmake
add_subdirectory(third_party/errpp)
target_link_libraries(app PRIVATE errpp)
```

### 安装后使用

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DERRPP_BUILD_TESTS=OFF
cmake --build build
cmake --install build --prefix /path/to/prefix
```

安装内容包括静态库、公开头文件与 CMake 包配置。之后在下游工程里：

```cmake
find_package(errpp REQUIRED)
target_link_libraries(app PRIVATE errpp::errpp)
```

## 目录结构

```
err++/
├── include/errpp/     公共头文件（.hh）
├── src/               实现（.cc）
├── tests/             单元测试
├── third_party/       随仓库分发的依赖
├── CMakeLists.txt
└── LICENSE
```

## 第三方依赖

| 依赖 | 版本 | 许可证 | 用途 |
| --- | --- | --- | --- |
| [json++](https://github.com/lcylpzls/jsonpp) | 内嵌 | MIT | JSON 输出（内部含上游 yyjson） |
| [GoogleTest](https://github.com/google/googletest) | 1.15.2 | BSD-3-Clause | 单元测试 |

两者都以源码形式放在 `third_party/`，构建期不联网。
json++ 与 yyjson 的类型只出现在 `src/`，不会出现在公开头文件里。

## 平台与验证

| 平台 | 编译器 | 状态 |
| --- | --- | --- |
| Windows x86_64 | MSVC 19.44 | 通过 |
| Windows x86_64 | MinGW-w64 GCC 16.2 | 通过 |
| Windows x86_64 | Clang 23.1 | 通过 |
| Linux x86_64 | GCC 14.2 | 通过 |
| Linux x86_64 | Clang 19.1 | 通过 |

测试在 GCC/Clang 上另外跑过 ThreadSanitizer 与 AddressSanitizer/UBSan，
以及无符号 `char` 形态。

## 已知限制

- Windows 上的调用栈只有返回地址，没有函数名（符号化需要额外引入 DbgHelp）。
- 字段与消息使用 `std::string`，构造错误会发生内存分配；这不是零分配库。
- 只提供 CMake 集成（`add_subdirectory` 或 `find_package`），没有提供其它构建系统的描述文件。
- 接口仍在演进，不承诺版本间的二进制兼容。

## 许可

MIT，见 [LICENSE](LICENSE)。
第三方依赖保留其原始许可，见 `third_party/jsonpp/LICENSE` 与 GoogleTest 源码包内的许可文件。
