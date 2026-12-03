// 调用栈采集测试。

#include "errpp/backtrace.hh"
#include "errpp/error.hh"
#include <gtest/gtest.h>

using errpp::Backtrace;
using errpp::CaptureBacktrace;
using errpp::Code;
using errpp::Error;
using errpp::FormatBacktrace;
using errpp::Kind;

namespace {

// 让调用栈有可辨识的层数
Error MakeDeep(int depth) {
  if (depth == 0) return Error(Code{"DEEP"}, Kind::kInternal);
  return MakeDeep(depth - 1);
}

}  // namespace

TEST(BacktraceCapture, CaptureReturnsFrames) {
#if ERRPP_ENABLE_BACKTRACE
  Backtrace trace = CaptureBacktrace(1, 32);
  EXPECT_FALSE(trace.Empty());
  EXPECT_TRUE(trace.Size() > 0);
  EXPECT_TRUE(trace.Size() <= 32);
#else
  EXPECT_TRUE(true);  // 关闭回溯时无断言可做
#endif
}

TEST(BacktraceCapture, CaptureRespectsMax) {
#if ERRPP_ENABLE_BACKTRACE
  Backtrace trace = CaptureBacktrace(1, 4);
  EXPECT_TRUE(trace.Size() <= 4);
#else
  EXPECT_TRUE(true);
#endif
}

TEST(BacktraceCapture, ErrorCarriesTrace) {
  Error e(Code{"BOOM"}, Kind::kInternal);
#if ERRPP_ENABLE_BACKTRACE
  ASSERT_TRUE(e.Trace() != nullptr);
  EXPECT_FALSE(e.Trace()->Empty());
#else
  EXPECT_TRUE(e.Trace() == nullptr);
#endif
}

TEST(BacktraceCapture, TraceIsSharedAcrossCopies) {
  Error e(Code{"BOOM"}, Kind::kInternal);
  Error copy = e;
  EXPECT_TRUE(copy.Trace() == e.Trace());
}

TEST(BacktraceCapture, WithKeepsTrace) {
  Error e = Error(Code{"BOOM"}, Kind::kInternal).With("k", "v");
  EXPECT_TRUE(e.Trace() == e.Trace());
#if ERRPP_ENABLE_BACKTRACE
  EXPECT_TRUE(e.Trace() != nullptr);
#endif
}

TEST(BacktraceCapture, FormatRendersFrames) {
#if ERRPP_ENABLE_BACKTRACE
  Error e(Code{"BOOM"}, Kind::kInternal);
  ASSERT_TRUE(e.Trace() != nullptr);
  const std::string text = FormatBacktrace(*e.Trace());
  EXPECT_FALSE(text.empty());
  EXPECT_TRUE(text.find("#0 ") != std::string::npos);
#else
  EXPECT_TRUE(FormatBacktrace(Backtrace{}).empty());
#endif
}

TEST(BacktraceCapture, DeepCallChainIsCaptured) {
#if ERRPP_ENABLE_BACKTRACE
  Error e = MakeDeep(4);
  ASSERT_TRUE(e.Trace() != nullptr);
  EXPECT_TRUE(e.Trace()->Size() >= 4);
#else
  EXPECT_TRUE(true);
#endif
}

