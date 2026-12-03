#include "errpp/error.hh"

#include <utility>

#include "observe_internal.hh"

namespace errpp {

Error::Error(Code code, Kind kind, std::string message,
             std::source_location where)
    : valid_(true),
      code_(code),
      kind_(kind),
      message_(std::move(message)),
      where_(where) {
  // 跳过构造器自身的帧，让第一帧落在调用方的 Error 构造点。
  if (Backtrace trace = CaptureBacktrace(2); !trace.Empty()) {
    trace_ = std::make_shared<const Backtrace>(std::move(trace));
  }
  internal::RecordCreated(*this);
}

Error Error::WithOwnedCode(std::string code_name, Kind kind,
                           std::string message,
                           std::source_location where) {
  Error out;
  out.valid_ = true;
  out.code_storage_ =
      std::make_shared<const std::string>(std::move(code_name));
  // Code 只存视图，视图指向 shared_ptr 持有的字符串——只要 Error 活着就有效。
  out.code_ = Code{std::string_view{*out.code_storage_}};
  out.kind_ = kind;
  out.message_ = std::move(message);
  out.where_ = where;
  if (Backtrace trace = CaptureBacktrace(2); !trace.Empty()) {
    out.trace_ = std::make_shared<const Backtrace>(std::move(trace));
  }
  internal::RecordCreated(out);
  return out;
}

Error Error::With(std::string_view key, std::string_view value) const {
  Error out = *this;
  out.fields_.push_back(Field{std::string(key), std::string(value)});
  return out;
}

Error Error::WithCause(Error cause) const {
  Error out = *this;
  if (!cause.Valid()) return out;
  if (!out.cause_) {
    out.cause_ = std::make_shared<const Error>(std::move(cause));
    return out;
  }
  // 多条原因串成单链，新原因挂在链尾，保持「原因按发生顺序排列」。
  // 链节点是共享的，这里复制整条链再追加，避免改动别人持有的对象。
  auto head = std::make_shared<Error>(*out.cause_);
  head->cause_.reset();
  Error* tail = head.get();
  for (const Error* src = out.cause_->Cause(); src != nullptr;
       src = src->Cause()) {
    auto node = std::make_shared<Error>(*src);
    node->cause_.reset();
    tail->cause_ = node;
    tail = node.get();
  }
  tail->cause_ = std::make_shared<const Error>(std::move(cause));
  out.cause_ = head;
  return out;
}

bool Error::Is(const Code& code) const noexcept {
  internal::RecordQueried();
  for (const Error* e = this; e != nullptr; e = e->Cause()) {
    if (e->code_ == code) return true;
  }
  return false;
}

bool Error::IsKind(Kind kind) const noexcept {
  internal::RecordQueried();
  for (const Error* e = this; e != nullptr; e = e->Cause()) {
    if (e->kind_ == kind) return true;
  }
  return false;
}

}  // namespace errpp
