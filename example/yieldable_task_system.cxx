#include <usagi/task_system/yieldable_task_system.hxx>

#include <chrono>
#include <iostream>

auto main() -> int
{
  using namespace std::chrono;
  using usagi::task_system::task_type;
  using usagi::task_system::yield;
  
  usagi::task_system::yieldable_task_system_type yieldable_task_system;
  
  yieldable_task_system.push
  ( [ t0 = steady_clock::now() ]() -> task_type
    {
      std::cout << 'a' << std::flush;
      co_await yield;
      
      do
      {
        std::cout << 'b' << std::flush;
        co_await yield;
      }
      while ( steady_clock::now() - t0 < microseconds( 512 ) );
      
      std::cout << 'c' << std::flush;
    }
  );
  
  yieldable_task_system.push
  ( []() -> task_type
    {
      for ( const auto value : { 'X', 'Y', 'Z' } )
      {
        std::cout << value << std::flush;
        co_await yield;
      }
    }
  );
  
  yieldable_task_system.push
  ( []() -> task_type
    {
      std::cout << '1' << std::flush;
      co_await yield;
      std::cout << '2' << std::flush;
    }
  );
  
  yieldable_task_system();
}
