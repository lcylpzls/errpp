# json++（vendored）

本目录是 [json++](https://github.com/lcylpzls/jsonpp) 的原样副本，
作为 errpp 的 JSON 序列化后端使用。

| 文件 | 来源 |
| --- | --- |
| `jsonpp.hh` | json++ 的 C++ 封装（单头文件） |
| `yyjson.c` / `yyjson.h` | 上游 yyjson 源码，逐字节未改动 |
| `LICENSE` | MIT，含 yyjson 与 json++ 两份版权声明 |

## 使用方式

- 只有 `src/` 内的实现文件可以包含 `jsonpp.hh`；
    `include/errpp/` 的公共头文件**不得**出现 json++ 或 yyjson 的任何类型（AGENTS.md 第 7 节隔离纪律）。
- `yyjson.c` 单独成编译单元，按 C 编译，以 SYSTEM include 暴露头文件，不套用本项目告警等级。

## 跟版方式

从 json++ 仓库覆盖这三个文件即可；json++ 本身未修改 yyjson，所以更新 yyjson 时两边同步一次。
