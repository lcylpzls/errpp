// 观测的内部记录入口：只给库内实现使用，不进公共头。

#ifndef ERRPP_SRC_OBSERVE_INTERNAL_HH_
#define ERRPP_SRC_OBSERVE_INTERNAL_HH_

#include "errpp/error.hh"

namespace errpp::internal {

void RecordCreated(const Error& error) noexcept;
void RecordQueried() noexcept;
void RecordSerialized() noexcept;

}  // namespace errpp::internal

#endif  // ERRPP_SRC_OBSERVE_INTERNAL_HH_
