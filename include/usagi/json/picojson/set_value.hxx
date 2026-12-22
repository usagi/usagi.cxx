/// @file
/// @brief "a.b.c" のようなパスによる値の設定
#pragma once

#include "make_value.hxx"

#include <string>
#include <string_view>
#include <utility>

namespace usagi::json::picojson
{
  namespace detail
  {
    /// @brief object_type に対しドット区切りのパスで object_type の階層を必要なら作成しながら辿り末梢の要素の参照を返す
    /// @note 途中に object_type 以外の値があれば、object_type で置き換える
    inline auto make_object_path( object_type& root_object, std::string_view dot_separated_path )
      -> value_type&
    {
      auto peripheral = &root_object;
      for ( auto p = dot_separated_path.find( '.' ); p != std::string_view::npos; p = dot_separated_path.find( '.' ) )
      {
        auto& v = (*peripheral)[ std::string( dot_separated_path.substr( 0, p ) ) ];
        if ( not v.is< object_type >() )
          v = value_type( object_type() );
        peripheral = &v.get< object_type >();
        dot_separated_path.remove_prefix( p + 1 );
      }
      return (*peripheral)[ std::string( dot_separated_path ) ];
    }
  }
  
  /// @brief object_type に対しドット区切りのパスで object_type の階層を辿り value_type を放り込む
  /// @param element_value make_value で value_type にできる値。省略すると null
  template < typename T = null_type >
  auto set_value( object_type& root_object, const std::string_view dot_separated_path, T&& element_value = T() )
    -> void
  {
    // element_value が root_object の一部でもよいように、先に値を作る
    auto v = make_value( std::forward< T >( element_value ) );
    detail::make_object_path( root_object, dot_separated_path ) = std::move( v );
  }
  
  /// @brief root_value が object_type を内包する value_type の場合に対応する set_value の syntax sugar ラッパー
  /// @exception std::runtime_error root_value が object_type ではない
  template < typename T = null_type >
  auto set_value( value_type& root_value, const std::string_view dot_separated_path, T&& element_value = T() )
    -> void
  { set_value( root_value.get< object_type >(), dot_separated_path, std::forward< T >( element_value ) ); }
}
