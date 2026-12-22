/// @file
/// @brief 連続した要素の、固定長の組への読み替えと、行優先の 2 次元グリッド
/// @note 挙動は usagi.rs の usagi::nd と同じ
#pragma once

#include "container/indices_2d.hxx"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <expected>
#include <format>
#include <iterator>
#include <limits>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace usagi::nd
{
  /// @brief 要素数が組の大きさで割り切れない
  struct NotDivisible
  {
    std::size_t len;
    std::size_t dim;
    std::size_t remainder;
    constexpr auto operator==( const NotDivisible& ) const noexcept -> bool = default;
  };
  
  /// @brief width * height が要素数と一致しない
  struct GridSizeMismatch
  {
    std::size_t width;
    std::size_t height;
    std::size_t len;
    constexpr auto operator==( const GridSizeMismatch& ) const noexcept -> bool = default;
  };
  
  inline auto to_string( const NotDivisible& e )
    -> std::string
  { return std::format( "length {} is not divisible by dimension {} (remainder {})", e.len, e.dim, e.remainder ); }
  
  inline auto to_string( const GridSizeMismatch& e )
    -> std::string
  { return std::format( "grid dimensions {}x{} do not match buffer length {}", e.width, e.height, e.len ); }
  
  namespace detail
  {
    constexpr auto checked_mul( const std::size_t a, const std::size_t b ) noexcept
      -> std::optional< std::size_t >
    {
      if ( b != 0 and a > std::numeric_limits< std::size_t >::max() / b )
        return std::nullopt;
      return a * b;
    }
  }
  
  /// @brief コピーせずに std::span< T, N > の並びとして見る
  /// @note 結果はランダムアクセスの view で、range-based for でも [ n ] でも使える
  template < std::size_t N, std::ranges::contiguous_range R >
    requires ( N > 0 and std::ranges::sized_range< R > and std::ranges::borrowed_range< R > )
  constexpr auto try_as_arrays( R&& r )
  {
    using value_type = std::remove_reference_t< std::ranges::range_reference_t< R > >;
    const auto s = std::span< value_type >( r );
    auto view = std::views::iota( std::size_t( 0 ), s.size() / N )
      | std::views::transform( [ s ]( const std::size_t n ){ return s.subspan( n * N ).template first< N >(); } )
      ;
    using result_type = std::expected< decltype( view ), NotDivisible >;
    if ( const auto remainder = s.size() % N )
      return result_type( std::unexpect, s.size(), N, remainder );
    return result_type( std::move( view ) );
  }
  
  /// @brief 要素をムーブして std::array< T, N > の並びにする
  /// @note 割り切れない場合、in は元のまま残る
  template < std::size_t N, typename T >
    requires ( N > 0 )
  constexpr auto vec_into_arrays( std::vector< T >&& in )
    -> std::expected< std::vector< std::array< T, N > >, NotDivisible >
  {
    if ( const auto remainder = in.size() % N )
      return std::unexpected( NotDivisible{ in.size(), N, remainder } );
    
    std::vector< std::array< T, N > > out;
    out.reserve( in.size() / N );
    for ( std::size_t n = 0; n < in.size(); n += N )
      [ & ]< std::size_t ... I >( std::index_sequence< I ... > )
      { out.push_back( { { std::move( in[ n + I ] ) ... } } ); }
      ( std::make_index_sequence< N >() );
    in.clear();
    return out;
  }
  
  /// @brief 足りない分を pad で埋めて std::array< T, N > の並びにする
  template < std::size_t N, typename T >
    requires ( N > 0 )
  constexpr auto vec_into_arrays_padded( std::vector< T > in, const T& pad )
    -> std::vector< std::array< T, N > >
  {
    if ( const auto remainder = in.size() % N )
      in.resize( in.size() + N - remainder, pad );
    return *vec_into_arrays< N >( std::move( in ) );
  }
  
  template < typename T, std::size_t N >
  constexpr auto vec_flatten_arrays( std::vector< std::array< T, N > > in )
    -> std::vector< T >
  {
    std::vector< T > out;
    out.reserve( in.size() * N );
    for ( auto& a : in )
      std::ranges::move( a, std::back_inserter( out ) );
    return out;
  }
  
  /// @brief 上下左右のうち、グリッドの中にあるものだけの並び
  class Neighbors4
  {
    std::array< container::indices_2d, 4 > _cells{ };
    std::size_t _size = 0;
    
  public:
    
    constexpr auto push_back( const container::indices_2d i ) -> void { _cells.at( _size++ ) = i; }
    constexpr auto begin() const noexcept { return _cells.begin(); }
    constexpr auto end()   const noexcept { return _cells.begin() + static_cast< std::ptrdiff_t >( _size ); }
    constexpr auto size()  const noexcept { return _size; }
  };
  
  /// @brief 上、右、下、左の順。( x, y ) がグリッドの外なら空
  constexpr auto neighbors4_in_bounds( const std::size_t x, const std::size_t y, const std::size_t width, const std::size_t height )
    -> Neighbors4
  {
    Neighbors4 out;
    if ( x >= width or y >= height )
      return out;
    if ( y > 0 )          out.push_back( { x    , y - 1 } );
    if ( x + 1 < width )  out.push_back( { x + 1, y     } );
    if ( y + 1 < height ) out.push_back( { x    , y + 1 } );
    if ( x > 0 )          out.push_back( { x - 1, y     } );
    return out;
  }
  
  /// @brief 要素を所有しない、行優先の 2 次元グリッド
  template < typename T >
  class GridView2
  {
    std::span< T > _data;
    std::size_t _width  = 0;
    std::size_t _height = 0;
    
    constexpr GridView2( const std::span< T > data, const std::size_t width, const std::size_t height ) noexcept
      : _data( data ), _width( width ), _height( height )
    { }
    
  public:
    
    static constexpr auto from_span( const std::span< T > data, const std::size_t width, const std::size_t height ) noexcept
      -> std::expected< GridView2, GridSizeMismatch >
    {
      if ( detail::checked_mul( width, height ) != data.size() )
        return std::unexpected( GridSizeMismatch{ width, height, data.size() } );
      return GridView2( data, width, height );
    }
    
    constexpr auto width()   const noexcept { return _width; }
    constexpr auto height()  const noexcept { return _height; }
    constexpr auto as_span() const noexcept { return _data; }
    
    /// @return 範囲外なら nullptr
    constexpr auto get( const std::size_t x, const std::size_t y ) const noexcept
      -> T*
    { return x < _width and y < _height ? &_data[ y * _width + x ] : nullptr; }
    
    /// @exception std::out_of_range
    constexpr auto operator()( const std::size_t x, const std::size_t y ) const
      -> T&
    {
      if ( const auto p = get( x, y ) )
        return *p;
      throw std::out_of_range( std::format( "Grid2 index ({}, {}) out of bounds {}x{}", x, y, _width, _height ) );
    }
    
    /// @exception std::out_of_range
    constexpr auto row( const std::size_t y ) const
      -> std::span< T >
    {
      if ( y >= _height )
        throw std::out_of_range( std::format( "Grid2 row {} out of bounds {}x{}", y, _width, _height ) );
      return _data.subspan( y * _width, _width );
    }
    
    /// @brief 上から順の行の並び
    constexpr auto rows() const
    {
      return std::views::iota( std::size_t( 0 ), _height )
        | std::views::transform( [ *this ]( const std::size_t y ){ return _data.subspan( y * _width, _width ); } )
        ;
    }
  };
  
  template < typename T > using Grid2Ref = GridView2< const T >;
  template < typename T > using Grid2Mut = GridView2< T >;
  
  /// @brief 要素を所有する、行優先の 2 次元グリッド
  template < typename T >
  class Grid2
  {
    static_assert( not std::same_as< T, bool >, "std::vector< bool > is not contiguous; use Grid2< char > or an enum" );
    
    std::vector< T > _data;
    std::size_t _width  = 0;
    std::size_t _height = 0;
    
    Grid2( std::vector< T >&& data, const std::size_t width, const std::size_t height ) noexcept
      : _data( std::move( data ) ), _width( width ), _height( height )
    { }
    
    static auto get_area( const std::size_t width, const std::size_t height )
      -> std::size_t
    {
      if ( const auto area = detail::checked_mul( width, height ) )
        return *area;
      throw std::length_error( "Grid2 dimensions overflowed std::size_t" );
    }
    
  public:
    
    /// @note 失敗した場合、data は元のまま残る
    static auto from_vec( std::vector< T >&& data, const std::size_t width, const std::size_t height )
      -> std::expected< Grid2, GridSizeMismatch >
    {
      if ( detail::checked_mul( width, height ) != data.size() )
        return std::unexpected( GridSizeMismatch{ width, height, data.size() } );
      return Grid2( std::move( data ), width, height );
    }
    
    /// @brief f( x, y ) で要素を作る
    /// @exception std::length_error
    template < std::invocable< std::size_t, std::size_t > F >
    static auto from_fn( const std::size_t width, const std::size_t height, F&& f )
      -> Grid2
    {
      std::vector< T > data;
      data.reserve( get_area( width, height ) );
      for ( std::size_t y = 0; y < height; ++y )
        for ( std::size_t x = 0; x < width; ++x )
          data.push_back( f( x, y ) );
      return Grid2( std::move( data ), width, height );
    }
    
    /// @exception std::length_error
    static auto filled( const std::size_t width, const std::size_t height, const T& value )
      -> Grid2
    { return Grid2( std::vector< T >( get_area( width, height ), value ), width, height ); }
    
    auto operator==( const Grid2& ) const -> bool = default;
    
    auto width()  const noexcept { return _width; }
    auto height() const noexcept { return _height; }
    
    auto as_ref() const noexcept -> Grid2Ref< T > { return *Grid2Ref< T >::from_span( _data, _width, _height ); }
    auto as_mut()       noexcept -> Grid2Mut< T > { return *Grid2Mut< T >::from_span( _data, _width, _height ); }
    
    auto as_span() const noexcept -> std::span< const T > { return _data; }
    auto as_span()       noexcept -> std::span< T >       { return _data; }
    
    auto into_vec() && noexcept
      -> std::vector< T >
    {
      _width = _height = 0;
      return std::move( _data );
    }
    
    /// @return 範囲外なら nullptr
    auto get( const std::size_t x, const std::size_t y ) const noexcept -> const T* { return as_ref().get( x, y ); }
    auto get( const std::size_t x, const std::size_t y )       noexcept -> T*       { return as_mut().get( x, y ); }
    
    /// @exception std::out_of_range
    auto operator()( const std::size_t x, const std::size_t y ) const -> const T& { return as_ref()( x, y ); }
    auto operator()( const std::size_t x, const std::size_t y )       -> T&       { return as_mut()( x, y ); }
    
    /// @exception std::out_of_range
    auto row( const std::size_t y ) const -> std::span< const T > { return as_ref().row( y ); }
    auto row( const std::size_t y )       -> std::span< T >       { return as_mut().row( y ); }
    
    auto rows() const { return as_ref().rows(); }
    auto rows()       { return as_mut().rows(); }
    
    /// @brief f( x, y, value ) の結果で同じ大きさのグリッドを作る
    template < std::invocable< std::size_t, std::size_t, const T& > F >
    auto map( F&& f ) const
    {
      using result_type = std::remove_cvref_t< std::invoke_result_t< F&, std::size_t, std::size_t, const T& > >;
      return Grid2< result_type >::from_fn( _width, _height, [ & ]( const std::size_t x, const std::size_t y ){ return f( x, y, _data[ y * _width + x ] ); } );
    }
    
    auto neighbors4( const std::size_t x, const std::size_t y ) const
      -> Neighbors4
    { return neighbors4_in_bounds( x, y, _width, _height ); }
  };
}
