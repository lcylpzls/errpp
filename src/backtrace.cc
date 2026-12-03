#include "errpp/backtrace.hh"

#include <cstdio>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__linux__)
#include <execinfo.h>
#endif

namespace errpp {

Backtrace CaptureBacktrace(std::size_t skip, std::size_t max) {
#if !ERRPP_ENABLE_BACKTRACE
  (void)skip;
  (void)max;
  return Backtrace{};
#elif defined(_WIN32)
  if (max == 0) return Backtrace{};
  std::vector<void*> raw(max);
  const USHORT captured = ::CaptureStackBackTrace(
      static_cast<DWORD>(skip), static_cast<DWORD>(max), raw.data(), nullptr);
  std::vector<const void*> frames;
  frames.reserve(captured);
  for (USHORT i = 0; i < captured; ++i) {
    frames.push_back(static_cast<const void*>(raw[i]));
  }
  return Backtrace(std::move(frames));
#elif defined(__linux__)
  if (max == 0) return Backtrace{};
  std::vector<void*> raw(skip + max);
  const int captured = ::backtrace(raw.data(), static_cast<int>(raw.size()));
  std::vector<const void*> frames;
  for (int i = static_cast<int>(skip); i < captured; ++i) {
    frames.push_back(static_cast<const void*>(raw[static_cast<std::size_t>(i)]));
  }
  return Backtrace(std::move(frames));
#else
  (void)skip;
  (void)max;
  return Backtrace{};
#endif
}

std::vector<std::string> Backtrace::Symbols() const {
#if defined(__linux__)
  std::vector<std::string> out;
  if (frames_.empty()) return out;
  std::vector<void*> raw;
  raw.reserve(frames_.size());
  for (const void* frame : frames_) raw.push_back(const_cast<void*>(frame));
  char** symbols = ::backtrace_symbols(raw.data(), static_cast<int>(raw.size()));
  if (symbols == nullptr) return out;
  for (std::size_t i = 0; i < frames_.size(); ++i) {
    out.emplace_back(symbols[i] != nullptr ? symbols[i] : "");
  }
  std::free(symbols);
  return out;
#else
  // Windows 符号化需要 SymInitialize + DbgHelp，当前不解析，只提供地址。
  return {};
#endif
}

std::string FormatBacktrace(const Backtrace& trace) {
  if (trace.Empty()) return {};
  std::vector<std::string> symbols = trace.Symbols();
  std::string out;
  char line[64];
  for (std::size_t i = 0; i < trace.Size(); ++i) {
    std::snprintf(line, sizeof(line), "#%zu ", i);
    out += line;
    if (i < symbols.size() && !symbols[i].empty()) {
      out += symbols[i];
    } else {
      std::snprintf(line, sizeof(line), "%p", trace[i]);
      out += line;
    }
    out += '\n';
  }
  return out;
}

}  // namespace errpp
