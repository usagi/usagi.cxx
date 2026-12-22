/// @file
/// @brief 範囲の制限、補間、比較
/// @note 名前と値は usagi.rs の usagi::math と同じ
#pragma once

#include <cmath>
#include <stdexcept>

namespace usagi::math
{
  /// @brief value を [ min, max ] に収める
  /// @note std::clamp と異なり、min > max や NaN の境界は未定義動作ではなく例外になる。value が NaN ならそのまま返す
  /// @exception std::invalid_argument min <= max でない
  template < typename T >
  constexpr auto clamp( const T value, const T min, const T max )
    -> T
  {
    if ( not ( min <= max ) )
      throw std::invalid_argument( "usagi::math::clamp requires ordered bounds min <= max" );
    return value < min ? min : value > max ? max : value;
  }
  
  constexpr auto clamp01( const double t )
    -> double
  { return clamp( t, 0.0, 1.0 ); }
  
  /// @note t は制限しない
  constexpr auto lerp( const double a, const double b, const double t ) noexcept
    -> double
  { return a + ( b - a ) * t; }
  
  /// @brief lerp( a, b, t ) == value となる t 。a == b なら 0
  constexpr auto inverse_lerp( const double a, const double b, const double value ) noexcept
    -> double
  {
    const auto span = b - a;
    return span == 0.0 ? 0.0 : ( value - a ) / span;
  }
  
  /// @brief [ in_min, in_max ] を [ out_min, out_max ] へ移す。範囲外は制限しない
  constexpr auto remap( const double value, const double in_min, const double in_max, const double out_min, const double out_max ) noexcept
    -> double
  { return lerp( out_min, out_max, inverse_lerp( in_min, in_max, value ) ); }
  
  constexpr auto smoothstep( const double edge0, const double edge1, const double x )
    -> double
  {
    const auto t = clamp01( inverse_lerp( edge0, edge1, x ) );
    return t * t * ( 3.0 - 2.0 * t );
  }
  
  /// @brief |a - b| <= max( abs_tol, rel_tol * max( |a|, |b| ) )
  /// @note NaN は何とも等しくない。同じ符号の無限大どうしは等しい
  constexpr auto approx_eq( const double a, const double b, const double abs_tol, const double rel_tol ) noexcept
    -> bool
  {
    constexpr auto abs = []( const double v ){ return v < 0.0 ? -v : v; };
    if ( a != a or b != b )
      return false;
    if ( a == b )
      return true;
    const auto magnitude = abs( a ) > abs( b ) ? abs( a ) : abs( b );
    const auto relative  = rel_tol * magnitude;
    return abs( a - b ) <= ( abs_tol > relative ? abs_tol : relative );
  }
  
  /// @brief フレームレートに依存しない指数減衰の追従
  /// @note 30 fps で 1 回でも 60 fps で 2 回でも、同じ時間が経てば同じ値になる
  inline auto exp_decay_lerp( const double current, const double target, const double decay_rate, const double dt_sec ) noexcept
    -> double
  {
    if ( dt_sec <= 0.0 or decay_rate <= 0.0 )
      return current;
    return target + ( current - target ) * std::exp( -decay_rate * dt_sec );
  }
}
