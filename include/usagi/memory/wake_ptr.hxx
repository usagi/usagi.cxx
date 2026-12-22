#pragma once

#include <memory>

namespace usagi::memory
{
  /// @brief lock() を書かずに使える std::weak_ptr
  /// @exception std::bad_weak_ptr 参照先が既に無い場合に使った
  template < typename T >
  class wake_ptr
    : public std::weak_ptr< T >
  {
  public:
    
    wake_ptr( const std::shared_ptr< T >& s ) noexcept
      : std::weak_ptr< T >( s )
    { }
    
    /// @brief 式が終わるまで参照先の寿命を保つ
    auto operator->() const
      -> std::shared_ptr< T >
    { return std::shared_ptr< T >( *this ); }
    
    /// @note 参照先の寿命は保証できないため、参照ではなくコピーを返す
    auto operator*() const
      -> T
    { return *std::shared_ptr< T >( *this ); }
  };
}
