#pragma once

#include <string>
#include <locale>
#include <sstream>
#include <iomanip>

namespace usagi
{
  namespace url_encode
  {
    /// @reference http://stackoverflow.com/a/17708801/1211392
    template < typename T = std::string >
    static inline auto encode( const T& in )
      -> T
    {
      using value_type = typename T::value_type;
      
      // ロケールや char の符号の有無に左右されないように、ASCII の範囲だけを見る
      const auto is_alphabet_or_digit = []( const value_type c )
      {
        return ( c >= value_type( '0' ) and c <= value_type( '9' ) )
            or ( c >= value_type( 'A' ) and c <= value_type( 'Z' ) )
            or ( c >= value_type( 'a' ) and c <= value_type( 'z' ) )
            ;
      };
      
      std::basic_ostringstream< value_type > escaped;
      escaped.imbue( std::locale::classic() );
      escaped.fill( value_type( '0' ) );
      escaped << std::hex;
      
      for ( const auto c : in )
      {
        if
        (    is_alphabet_or_digit( c )
          or c == value_type( '-' )
          or c == value_type( '_' )
          or c == value_type( '.' )
          or c == value_type( '~' )
        )
        {
          escaped << c;
          continue;
        }
        
        escaped
          << std::uppercase
          << value_type( '%' )
          << std::setw( 2 )
          << static_cast< int >( *reinterpret_cast< const unsigned char* >( &c ) )
          << std::nouppercase
          ;
      }
      
      return escaped.str();
    }
    
  }
}
