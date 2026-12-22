#pragma once

#include <mutex>
#include <shared_mutex>

namespace usagi
{
  namespace mutex
  {
    using read_write_mutex_type = std::shared_mutex;
    using read_lock_type = std::shared_lock< read_write_mutex_type >;
    using write_lock_type = std::lock_guard< read_write_mutex_type >;
  }
}
