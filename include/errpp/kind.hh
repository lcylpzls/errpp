// errpp 错误分类常量表。
//
// 17 个 Kind 对齐 Google API / gRPC 错误模型；Category 把 Kind 归成 6 组，
// 便于策略与上报侧按大类处理。全部 constexpr，不设运行期注册表。

#ifndef ERRPP_INCLUDE_ERRPP_KIND_HH_
#define ERRPP_INCLUDE_ERRPP_KIND_HH_

#include <cstdint>
#include <string_view>

namespace errpp {

/// 错误大类，对齐 gRPC 状态码。
enum class Kind : std::uint8_t {
  kOk = 0,
  kCancelled,
  kUnknown,
  kInvalidArgument,
  kDeadlineExceeded,
  kNotFound,
  kAlreadyExists,
  kPermissionDenied,
  kResourceExhausted,
  kFailedPrecondition,
  kAborted,
  kOutOfRange,
  kUnimplemented,
  kInternal,
  kUnavailable,
  kDataLoss,
  kUnauthenticated,
  kCount,  ///< 哨兵，不是合法 Kind
};

/// 错误归类。`kNone` 只用于 `Kind::kOk`，其余 6 组覆盖全部错误。
enum class Category : std::uint8_t {
  kNone = 0,   ///< 仅 kOk
  kClient,     ///< 调用方问题，重试通常无益
  kServer,     ///< 服务端实现问题
  kNetwork,    ///< 链路或超时问题，可重试
  kResource,   ///< 资源耗尽
  kState,      ///< 状态冲突，需要先修正前置条件
  kUnknown,    ///< 无法归类
  kCount,
};

/// 错误处置策略。
struct Policy {
  bool retryable = false;    ///< 是否值得重试
  bool alert = false;        ///< 是否需要告警
  bool user_visible = false; ///< 是否可展示给终端用户

  friend constexpr bool operator==(const Policy& a, const Policy& b) {
    return a.retryable == b.retryable && a.alert == b.alert &&
           a.user_visible == b.user_visible;
  }
};

/// Kind 的稳定小写名，用于 JSON 线格式，发布后不得改名。
constexpr std::string_view KindName(Kind kind) noexcept {
  switch (kind) {
    case Kind::kOk: return "ok";
    case Kind::kCancelled: return "cancelled";
    case Kind::kUnknown: return "unknown";
    case Kind::kInvalidArgument: return "invalid_argument";
    case Kind::kDeadlineExceeded: return "deadline_exceeded";
    case Kind::kNotFound: return "not_found";
    case Kind::kAlreadyExists: return "already_exists";
    case Kind::kPermissionDenied: return "permission_denied";
    case Kind::kResourceExhausted: return "resource_exhausted";
    case Kind::kFailedPrecondition: return "failed_precondition";
    case Kind::kAborted: return "aborted";
    case Kind::kOutOfRange: return "out_of_range";
    case Kind::kUnimplemented: return "unimplemented";
    case Kind::kInternal: return "internal";
    case Kind::kUnavailable: return "unavailable";
    case Kind::kDataLoss: return "data_loss";
    case Kind::kUnauthenticated: return "unauthenticated";
    case Kind::kCount: return "";
  }
  return "";
}

/// Kind 对应的分类。
constexpr Category KindCategory(Kind kind) noexcept {
  switch (kind) {
    case Kind::kOk: return Category::kNone;
    case Kind::kCancelled:
    case Kind::kInvalidArgument:
    case Kind::kNotFound:
    case Kind::kAlreadyExists:
    case Kind::kPermissionDenied:
    case Kind::kFailedPrecondition:
    case Kind::kOutOfRange:
    case Kind::kUnauthenticated:
      return Category::kClient;
    case Kind::kInternal:
    case Kind::kUnimplemented:
    case Kind::kDataLoss:
      return Category::kServer;
    case Kind::kDeadlineExceeded:
    case Kind::kUnavailable:
      return Category::kNetwork;
    case Kind::kResourceExhausted:
      return Category::kResource;
    case Kind::kAborted:
      return Category::kState;
    case Kind::kUnknown:
    case Kind::kCount:
      return Category::kUnknown;
  }
  return Category::kUnknown;
}

/// 分类的稳定小写名。
constexpr std::string_view CategoryName(Category category) noexcept {
  switch (category) {
    case Category::kNone: return "none";
    case Category::kClient: return "client";
    case Category::kServer: return "server";
    case Category::kNetwork: return "network";
    case Category::kResource: return "resource";
    case Category::kState: return "state";
    case Category::kUnknown: return "unknown";
    case Category::kCount: return "";
  }
  return "";
}

/// Kind 的默认处置策略；调用方可在构造 Error 时覆盖。
constexpr Policy KindPolicy(Kind kind) noexcept {
  switch (kind) {
    case Kind::kOk:
      return Policy{false, false, false};
    case Kind::kCancelled:
      return Policy{false, false, false};
    case Kind::kUnknown:
      return Policy{false, true, false};
    case Kind::kInvalidArgument:
      return Policy{false, false, true};
    case Kind::kDeadlineExceeded:
      return Policy{true, false, false};
    case Kind::kNotFound:
      return Policy{false, false, true};
    case Kind::kAlreadyExists:
      return Policy{false, false, true};
    case Kind::kPermissionDenied:
      return Policy{false, false, true};
    case Kind::kResourceExhausted:
      return Policy{true, true, false};
    case Kind::kFailedPrecondition:
      return Policy{false, false, true};
    case Kind::kAborted:
      return Policy{true, false, false};
    case Kind::kOutOfRange:
      return Policy{false, false, true};
    case Kind::kUnimplemented:
      return Policy{false, true, false};
    case Kind::kInternal:
      return Policy{false, true, false};
    case Kind::kUnavailable:
      return Policy{true, true, false};
    case Kind::kDataLoss:
      return Policy{false, true, false};
    case Kind::kUnauthenticated:
      return Policy{false, false, true};
    case Kind::kCount:
      return Policy{false, false, false};
  }
  return Policy{false, false, false};
}

}  // namespace errpp

#endif  // ERRPP_INCLUDE_ERRPP_KIND_HH_
