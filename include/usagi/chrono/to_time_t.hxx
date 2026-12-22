/// @file
/// @brief time_point to time_t converter

#pragma once

#include <chrono>
#include <ctime>
#include <type_traits>

namespace usagi
{
  namespace chrono
  {
    namespace detail
    {
      /// @brief 任意の時計の time_point を system_clock の time_point へ変換
      /// @note system_clock 以外は現在時刻との差から求めるため、わずかな誤差を含む
      template < typename T >
      inline auto to_system_time_point( const T& t )
        -> std::chrono::system_clock::time_point
      {
        using std::chrono::system_clock;
        if constexpr ( std::is_same_v< typename T::clock, system_clock > )
          return std::chrono::time_point_cast< system_clock::duration >( t );
        else
        {
          const auto dt = t - T::clock::now();
          return system_clock::now() + std::chrono::duration_cast< system_clock::duration >( dt );
        }
      }
    }
    
    template < typename T >
    inline static auto to_time_t( const T& t )
      -> std::time_t
    {
      using namespace std::chrono;
      // system_clock::to_time_t は端数を丸める処理系もあるため、先に切り捨てる
      return system_clock::to_time_t( time_point_cast< system_clock::duration >( floor< seconds >( detail::to_system_time_point( t ) ) ) );
    }
  }
}
