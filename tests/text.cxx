#include "check.hxx"

#include <usagi/text.hxx>

#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>

using namespace std::literals;

auto main() -> int
{
  using namespace usagi::text;
  
  static_assert( trim( " \t\u3000羊蹄山\u00A0\r\n" ) == "羊蹄山" );
  static_assert( trim( "\xFF \xE3\x81" ) == "\xFF \xE3\x81" ); // 不正な UTF-8 は空白とみなさない
  static_assert( trim( " \u3000 " ).empty() );
  static_assert( not non_empty_trimmed( "   \t\n " ) );
  static_assert( none_if_empty( "ok" ) == "ok" );
  static_assert( not none_if_empty( "" ) );
  
  static_assert( split_n_optional< 0 >( "a:b", ":" ).empty() );
  static_assert( split_n_optional< 1 >( "a:b", ":" )[ 0 ] == "a:b" );
  {
    constexpr auto r = split_n_optional< 4 >( "a:b:c:d:e", ":" );
    static_assert( r[ 0 ] == "a" and r[ 1 ] == "b" and r[ 2 ] == "c" and r[ 3 ] == "d:e" );
    constexpr auto s = split_n_trimmed< 3 >( " alpha , beta ", "," );
    static_assert( s[ 0 ] == "alpha" and s[ 1 ] == "beta" and not s[ 2 ] );
    constexpr auto u = split_n_trimmed< 2 >( "  untouched  ", "," );
    static_assert( u[ 0 ] == "  untouched  " and not u[ 1 ] );
    constexpr auto e = split_n_optional< 3 >( "::", ":" );
    static_assert( e[ 0 ] == "" and e[ 1 ] == "" and e[ 2 ] == "" );
  }
  
  const auto n = normalize_interstitial_cjk_spaces;
  CHECK_EQ( n( "実 は　今 誤 認識 に つい て" ), "実は今誤認識について"s );
  CHECK_EQ( n( "OpenAI と Gemini 4 で 試 験 す る" ), "OpenAI と Gemini 4 で試験する"s );
  CHECK_EQ( n( "Rust と WebGL 1 で 地 形 を 描 画" ), "Rust と WebGL 1 で地形を描画"s );
  CHECK_EQ( n( "  先頭 　 末尾  " ), "  先頭末尾  "s );
  CHECK_EQ( n( "a  b" ), "a  b"s );
  CHECK_EQ( n( "" ), ""s );
  
  const auto f = []( const std::string_view s, const char32_t r = U'_' ){ return sanitize_filename( s, r ); };
  CHECK_EQ( f( "  羊蹄山:CS2/Map*.png. " ), "羊蹄山_CS2_Map_.png"s );
  CHECK_EQ( f( "  Tokyo:Bay/Map?.png. " ), "Tokyo_Bay_Map_.png"s );
  CHECK_EQ( f( "con.json" ), "_con.json"s );
  CHECK_EQ( f( "LPT9" ), "_LPT9"s );
  CHECK_EQ( f( "LPT0" ), "LPT0"s );
  CHECK_EQ( f( "..." ), "_"s );
  CHECK_EQ( f( "" ), "_"s );
  CHECK_EQ( f( "a\nb\u0085c", U'・' ), "a・b・c"s );
  CHECK_EQ( f( "a/b", U'/' ), "a_b"s );
  CHECK_EQ( f( "a\xFF" "b" ), "a_b"s );
  
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
