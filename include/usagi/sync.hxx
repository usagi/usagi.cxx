/// @file
/// @brief 最初の理由だけを記録する、停止の合図
#pragma once

#include <atomic>
#include <concepts>
#include <expected>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <variant>

namespace usagi::sync
{
  /// @brief コピーしても同じ状態を共有する、スレッドセーフな停止の合図
  /// @tparam R 停止の理由の型
  template < typename R = std::monostate >
  class CancelLatch
  {
    struct state_type
    {
      std::atomic< bool > is_cancelled = false;
      std::mutex mutex;
      std::optional< R > reason;
    };
    
    std::shared_ptr< state_type > _state = std::make_shared< state_type >();
    
  public:
    
    CancelLatch() = default;
    // ムーブ元も使い続けられるように、コピーだけを提供する
    CancelLatch( const CancelLatch& ) = default;
    auto operator=( const CancelLatch& ) -> CancelLatch& = default;
    
    auto is_cancelled() const noexcept
      -> bool
    { return _state->is_cancelled.load( std::memory_order_acquire ); }
    
    /// @return 最初の呼び出しなら true 。2 回目以降は何もせずに false
    auto trigger( R reason ) const
      -> bool
    {
      const std::lock_guard lock( _state->mutex );
      if ( _state->is_cancelled.load( std::memory_order_relaxed ) )
        return false;
      _state->reason.emplace( std::move( reason ) );
      _state->is_cancelled.store( true, std::memory_order_release );
      return true;
    }
    
    auto cancel() const
      -> bool
      requires std::same_as< R, std::monostate >
    { return trigger( { } ); }
    
    /// @note 理由は一度しか書き込まれないため、is_cancelled の後はロックせずに読める
    auto reason() const
      -> std::optional< R >
    {
      if ( not is_cancelled() )
        return std::nullopt;
      return _state->reason;
    }
    
    /// @return 続けてよければ値あり、停止なら理由
    auto check() const
      -> std::expected< void, R >
    {
      if ( is_cancelled() )
        return std::unexpected( *_state->reason );
      return { };
    }
  };
}
