#include "errpp/aggregate.hh"

#include <utility>

namespace errpp {

Aggregate::Aggregate(std::vector<Error> errors) : errors_(std::move(errors)) {
  // 丢掉无效项，保证聚合里没有「空错误」这种噪音。
  std::erase_if(errors_, [](const Error& e) { return !e.Valid(); });
}

Aggregate& Aggregate::Add(Error error) {
  if (error.Valid()) errors_.push_back(std::move(error));
  return *this;
}

Aggregate& Aggregate::Add(Aggregate other) {
  for (Error& e : other.errors_) {
    errors_.push_back(std::move(e));
  }
  other.errors_.clear();
  return *this;
}

bool Aggregate::Is(const Code& code) const noexcept {
  for (const Error& e : errors_) {
    if (e.Is(code)) return true;
  }
  return false;
}

bool Aggregate::IsKind(Kind kind) const noexcept {
  for (const Error& e : errors_) {
    if (e.IsKind(kind)) return true;
  }
  return false;
}

}  // namespace errpp
