/// @file
/// @brief 上下左右へずらせる、2 次元の循環バッファー
#pragma once

#include "indices_2d.hxx"
#include "../math/circular_modulus.hxx"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <ostream>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

namespace usagi::container
{
  /// @brief 大きな地図の、プレイヤーの周りだけを保持するような使い方のための入れ物
  /// @note ずらす時は、はみ出した 1 行 ( 1 列 ) を新しい値で上書きするだけで、残りの要素は移動しない
  template < typename T >
  class circular_tile
  {
  public:
    
    using type = circular_tile< T >;
    using value_type = T;
    using on_arris_resize_functor_type = std::function< auto ( const type& ref, std::size_t new_size ) -> void >;
    
    /// @brief 大きさを変える直前と直後に呼ばれる。空なら何もしない
    on_arris_resize_functor_type on_cols_resize_before;
    on_arris_resize_functor_type on_cols_resize_after;
    on_arris_resize_functor_type on_rows_resize_before;
    on_arris_resize_functor_type on_rows_resize_after;
    
  private:
    
    using reference       = typename std::vector< T >::reference;
    using const_reference = typename std::vector< T >::const_reference;
    
    std::size_t _cols_size;
    std::size_t _rows_size;
    /// 論理的な左上の要素がある場所
    std::size_t _col_head = 0;
    std::size_t _row_head = 0;
    std::vector< T > _data;
    
    static auto throw_if_zero( const std::size_t value, const char* message )
      -> std::size_t
    {
      if ( value == 0 )
        throw std::logic_error( message );
      return value;
    }
    
    static auto throw_if_ne( const std::size_t actual, const std::size_t expected, const char* message )
      -> void
    {
      if ( actual != expected )
        throw std::runtime_error( message );
    }
    
    auto to_offset( const std::size_t col, const std::size_t row ) const noexcept
      -> std::size_t
    {
      const auto c = _col_head + col;
      const auto r = _row_head + row;
      return ( r < _rows_size ? r : r - _rows_size ) * _cols_size + ( c < _cols_size ? c : c - _cols_size );
    }
    
    /// @brief 大きさを変えて左上から詰め直す。増えた分は default_value 、減った分は右と下から消える
    auto rebuild( const std::size_t cols_size, const std::size_t rows_size, const T& default_value )
      -> void
    {
      std::vector< T > data( cols_size * rows_size, default_value );
      for ( std::size_t row = 0; row < std::min( rows_size, _rows_size ); ++row )
        for ( std::size_t col = 0; col < std::min( cols_size, _cols_size ); ++col )
          data[ row * cols_size + col ] = std::move( _data[ to_offset( col, row ) ] );
      _data = std::move( data );
      _cols_size = cols_size;
      _rows_size = rows_size;
      _col_head = _row_head = 0;
    }
    
    static auto notify( const on_arris_resize_functor_type& f, const type& self, const std::size_t size )
      -> void
    {
      if ( f )
        f( self, size );
    }
    
    static auto next( const std::size_t head, const std::size_t size ) noexcept { return head + 1 == size ? 0 : head + 1; }
    static auto prev( const std::size_t head, const std::size_t size ) noexcept { return head == 0 ? size - 1 : head - 1; }
    
    template < typename F >
    auto fill_col( const std::size_t col, F&& f ) { for ( std::size_t row = 0; row < _rows_size; ++row ) _data[ to_offset( col, row ) ] = f(); }
    template < typename F >
    auto fill_row( const std::size_t row, F&& f ) { for ( std::size_t col = 0; col < _cols_size; ++col ) _data[ to_offset( col, row ) ] = f(); }
    
    template < typename F > auto push_right ( F&& f ) { _col_head = next( _col_head, _cols_size ); fill_col( _cols_size - 1, f ); }
    template < typename F > auto push_left  ( F&& f ) { _col_head = prev( _col_head, _cols_size ); fill_col( 0, f ); }
    template < typename F > auto push_bottom( F&& f ) { _row_head = next( _row_head, _rows_size ); fill_row( _rows_size - 1, f ); }
    template < typename F > auto push_top   ( F&& f ) { _row_head = prev( _row_head, _rows_size ); fill_row( 0, f ); }
    
    template < typename DATA_TYPE >
    static auto make_reader( const DATA_TYPE& data )
    { return [ i = std::ranges::begin( data ) ]() mutable -> T { return *i++; }; }
    
  public:
    
    /// @exception std::logic_error 大きさが 0
    circular_tile( const std::size_t cols_size, const std::size_t rows_size, const T& default_value = T() )
      : _cols_size( throw_if_zero( cols_size, "cols_size == 0" ) )
      , _rows_size( throw_if_zero( rows_size, "rows_size == 0" ) )
      , _data( cols_size * rows_size, default_value )
    { }
    
    explicit circular_tile( const std::size_t size )
      : circular_tile( size, size )
    { }
    
    auto cols_size() const noexcept { return _cols_size; }
    auto rows_size() const noexcept { return _rows_size; }
    auto size()      const noexcept { return _data.size(); }
    
    /// @exception std::logic_error 大きさが 0
    auto resize_rows( const std::size_t size, const T& default_value = T() )
      -> void
    {
      throw_if_zero( size, "the new rows size is 0; circular_tile cannot use 0 size rows." );
      notify( on_rows_resize_before, *this, size );
      rebuild( _cols_size, size, default_value );
      notify( on_rows_resize_after, *this, size );
    }
    
    /// @exception std::logic_error 大きさが 0
    auto resize_cols( const std::size_t size, const T& default_value = T() )
      -> void
    {
      throw_if_zero( size, "the new cols size is 0; circular_tile cannot use 0 size cols." );
      notify( on_cols_resize_before, *this, size );
      rebuild( size, _rows_size, default_value );
      notify( on_cols_resize_after, *this, size );
    }
    
    auto resize( const std::size_t cols_size, const std::size_t rows_size, const T& default_value = T() )
      -> void
    {
      resize_rows( rows_size, default_value );
      resize_cols( cols_size, default_value );
    }
    
    auto get_center_index_x() const noexcept { return _cols_size >> 1; }
    auto get_center_index_y() const noexcept { return _rows_size >> 1; }
    auto get_center_indices() const noexcept { return indices_2d{ get_center_index_x(), get_center_index_y() }; }
    
    /// @brief 左上からの位置で参照する。範囲外や負の値は反対側へ回り込む
    template < std::integral INDEX_TYPE >
    auto operator()( const INDEX_TYPE col, const INDEX_TYPE row )
      -> reference
    { return _data[ wrap( col, row ) ]; }
    
    template < std::integral INDEX_TYPE >
    auto operator()( const INDEX_TYPE col, const INDEX_TYPE row ) const
      -> const_reference
    { return _data[ wrap( col, row ) ]; }
    
    template < typename INDICES_TYPE >
    auto operator()( const INDICES_TYPE& indices ) -> reference { return operator()( indices.x, indices.y ); }
    template < typename INDICES_TYPE >
    auto operator()( const INDICES_TYPE& indices ) const -> const_reference { return operator()( indices.x, indices.y ); }
    
    /// @brief 中央からの差で参照する
    template < std::integral INDEX_TYPE >
    auto from_center( const INDEX_TYPE delta_col, const INDEX_TYPE delta_row )
      -> reference
    { return operator()( from_center_x( delta_col ), from_center_y( delta_row ) ); }
    
    template < std::integral INDEX_TYPE >
    auto from_center( const INDEX_TYPE delta_col, const INDEX_TYPE delta_row ) const
      -> const_reference
    { return operator()( from_center_x( delta_col ), from_center_y( delta_row ) ); }
    
    template < typename INDICES_TYPE >
    auto from_center( const INDICES_TYPE& delta ) -> reference { return from_center( delta.x, delta.y ); }
    template < typename INDICES_TYPE >
    auto from_center( const INDICES_TYPE& delta ) const -> const_reference { return from_center( delta.x, delta.y ); }
    
    /// @brief 左上から順に、すべての要素へ f を適用する
    template < typename F >
    auto apply( F&& f )
      -> void
    {
      for ( std::size_t row = 0; row < _rows_size; ++row )
        for ( std::size_t col = 0; col < _cols_size; ++col )
          f( _data[ to_offset( col, row ) ] );
    }
    
    /// @brief 右端に 1 列加え、左端の 1 列を捨てる
    auto shift_to_right ( const T& value = T() ) -> void { push_right ( [ value ]{ return value; } ); }
    /// @brief 左端に 1 列加え、右端の 1 列を捨てる
    auto shift_to_left  ( const T& value = T() ) -> void { push_left  ( [ value ]{ return value; } ); }
    /// @brief 上端に 1 行加え、下端の 1 行を捨てる
    auto shift_to_top   ( const T& value = T() ) -> void { push_top   ( [ value ]{ return value; } ); }
    /// @brief 下端に 1 行加え、上端の 1 行を捨てる
    auto shift_to_bottom( const T& value = T() ) -> void { push_bottom( [ value ]{ return value; } ); }
    
    // 1 列分 ( 1 行分 ) の値を与える版
    // std::initializer_list は型推論されないため、別に用意する
    
    /// @exception std::runtime_error data の個数が合わない
    template < std::ranges::sized_range R > requires ( not std::convertible_to< const R&, T > )
    auto shift_to_right( const R& data ) -> void { throw_if_ne( std::ranges::size( data ), _rows_size, "size != rows_size()" ); push_right( make_reader( data ) ); }
    template < std::ranges::sized_range R > requires ( not std::convertible_to< const R&, T > )
    auto shift_to_left( const R& data ) -> void { throw_if_ne( std::ranges::size( data ), _rows_size, "size != rows_size()" ); push_left( make_reader( data ) ); }
    template < std::ranges::sized_range R > requires ( not std::convertible_to< const R&, T > )
    auto shift_to_top( const R& data ) -> void { throw_if_ne( std::ranges::size( data ), _cols_size, "size != cols_size()" ); push_top( make_reader( data ) ); }
    template < std::ranges::sized_range R > requires ( not std::convertible_to< const R&, T > )
    auto shift_to_bottom( const R& data ) -> void { throw_if_ne( std::ranges::size( data ), _cols_size, "size != cols_size()" ); push_bottom( make_reader( data ) ); }
    
    auto shift_to_right ( const std::initializer_list< T > data ) -> void { shift_to_right < std::initializer_list< T > >( data ); }
    auto shift_to_left  ( const std::initializer_list< T > data ) -> void { shift_to_left  < std::initializer_list< T > >( data ); }
    auto shift_to_top   ( const std::initializer_list< T > data ) -> void { shift_to_top   < std::initializer_list< T > >( data ); }
    auto shift_to_bottom( const std::initializer_list< T > data ) -> void { shift_to_bottom< std::initializer_list< T > >( data ); }
    
  private:
    
    template < std::integral INDEX_TYPE >
    auto wrap( const INDEX_TYPE col, const INDEX_TYPE row ) const
      -> std::size_t
    {
      return to_offset
        ( static_cast< std::size_t >( math::circular_modulus( widen( col ), _cols_size ) )
        , static_cast< std::size_t >( math::circular_modulus( widen( row ), _rows_size ) )
        );
    }
    
    /// @brief 整数拡張で符号の扱いが変わらないように、幅だけを広げる
    template < std::integral INDEX_TYPE >
    static auto widen( const INDEX_TYPE v ) noexcept
    {
      if constexpr ( std::signed_integral< INDEX_TYPE > )
        return static_cast< std::ptrdiff_t >( v );
      else
        return static_cast< std::size_t >( v );
    }
    
    template < std::integral INDEX_TYPE >
    auto from_center_x( const INDEX_TYPE d ) const noexcept { return static_cast< std::ptrdiff_t >( get_center_index_x() ) + static_cast< std::ptrdiff_t >( d ); }
    template < std::integral INDEX_TYPE >
    auto from_center_y( const INDEX_TYPE d ) const noexcept { return static_cast< std::ptrdiff_t >( get_center_index_y() ) + static_cast< std::ptrdiff_t >( d ); }
  };
  
  template < typename T >
  auto operator<<( std::ostream& o , const circular_tile< T >& tiles )
    -> std::ostream&
  {
    for ( std::size_t row = 0; row < tiles.rows_size(); ++row )
    {
      for ( std::size_t col = 0; col < tiles.cols_size(); ++col )
        o << tiles( col, row ) << " ";
      o << "\n";
    }
    return o;
  }
}
