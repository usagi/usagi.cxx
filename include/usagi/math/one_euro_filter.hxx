/// @file
/// @brief 1€ Filter ( Casiez, Roussel, Vogel, CHI 2012 )
/// @note 名前と値は usagi.rs の usagi::math と同じ
#pragma once

#include "interpolation.hxx"

#include <cmath>
#include <numbers>
#include <optional>

namespace usagi::math
{
  /// @brief 止まっている時は震えを抑え、速く動く時は遅れを減らすローパスフィルター
  class OneEuroFilter
  {
    double _min_cutoff_hz;
    double _beta;
    double _derivative_cutoff_hz;
    std::optional< double > _previous_value;
    double _previous_derivative = 0.0;
    
    static constexpr auto smoothing_factor( const double dt_sec, const double cutoff_hz ) noexcept
      -> double
    {
      const auto tau = 1.0 / ( 2.0 * std::numbers::pi * cutoff_hz );
      return 1.0 / ( 1.0 + tau / dt_sec );
    }
    
  public:
    
    /// @param min_cutoff_hz 静止時のカットオフ周波数。小さいほど滑らか
    /// @param beta 速さに応じてカットオフ周波数を上げる係数。大きいほど遅れにくい
    /// @param derivative_cutoff_hz 速さの推定に使うカットオフ周波数
    explicit constexpr OneEuroFilter( const double min_cutoff_hz = 1.0, const double beta = 0.0, const double derivative_cutoff_hz = 1.0 ) noexcept
      : _min_cutoff_hz( min_cutoff_hz > 1e-6 ? min_cutoff_hz : 1e-6 )
      , _beta( beta >= 0.0 ? beta : 0.0 )
      , _derivative_cutoff_hz( derivative_cutoff_hz > 1e-6 ? derivative_cutoff_hz : 1.0 )
    { }
    
    constexpr auto reset() noexcept
      -> void
    {
      _previous_value.reset();
      _previous_derivative = 0.0;
    }
    
    constexpr auto last_value() const noexcept
      -> std::optional< double >
    { return _previous_value; }
    
    /// @param dt_sec 前回からの経過秒数
    /// @note value が有限でない場合や dt_sec が正でない場合は、状態を変えずに直前の値を返す
    auto filter( const double value, const double dt_sec ) noexcept
      -> double
    {
      if ( not std::isfinite( value ) )
        return _previous_value.value_or( value );
      
      if ( not _previous_value )
      {
        _previous_value = value;
        _previous_derivative = 0.0;
        return value;
      }
      
      const auto previous = *_previous_value;
      if ( not std::isfinite( dt_sec ) or dt_sec <= 0.0 )
        return previous;
      
      const auto derivative = ( value - previous ) / dt_sec;
      _previous_derivative = lerp( _previous_derivative, derivative, smoothing_factor( dt_sec, _derivative_cutoff_hz ) );
      
      const auto cutoff_hz = _min_cutoff_hz + _beta * std::abs( _previous_derivative );
      const auto filtered = lerp( previous, value, smoothing_factor( dt_sec, cutoff_hz ) );
      _previous_value = filtered;
      return filtered;
    }
  };
}
