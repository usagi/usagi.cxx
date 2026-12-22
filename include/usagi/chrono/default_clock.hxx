/// @file
/// @brief define default_clock
#pragma once

#include <chrono>

namespace usagi::chrono
{
  /// @note Windows の std::chrono::steady_clock は、Visual Studio 2015 から QueryPerformanceCounter を使っている
  using default_clock = std::chrono::steady_clock;
}
