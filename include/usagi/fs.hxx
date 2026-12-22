/// @file
/// @brief 基準のフォルダーの外へ出ない相対パスの検査 ( アーカイブの展開やアセットの読み込みに )
/// @note 挙動は usagi.rs の usagi::fs と同じ
/// @attention 字句だけの検査であり、シンボリックリンクは辿らない
#pragma once

#include <expected>
#include <filesystem>
#include <string_view>

namespace usagi::fs
{
  enum class SafePathError
  { Empty              ///< 空、または "." だけ
  , AbsoluteOrPrefixed ///< "/" や "C:" 、 "\\server\share" から始まる
  , ParentTraversal    ///< ".." を含む
  };
  
  constexpr auto to_string( const SafePathError e ) noexcept
    -> std::string_view
  {
    switch ( e )
    {
      case SafePathError::Empty:              return "relative path must contain at least one normal component";
      case SafePathError::AbsoluteOrPrefixed: return "path must be relative and must not contain a root or drive/UNC prefix";
      case SafePathError::ParentTraversal:    return "path must not contain `..` parent traversal components";
    }
    return "unknown error";
  }
  
  /// @brief 検査し、"." を除いた相対パスを返す
  /// @note Windows で作られたアーカイブに備え、POSIX でも '\\' と ':' を含む名前を拒む
  inline auto validate_safe_relative_path( const std::filesystem::path& path )
    -> std::expected< std::filesystem::path, SafePathError >
  {
    using char_type = std::filesystem::path::value_type;
    
    if ( path.has_root_path() )
      return std::unexpected( SafePathError::AbsoluteOrPrefixed );
    
    std::filesystem::path out;
    for ( const auto& part : path )
    {
      if ( part.empty() or part == "." )
        continue;
      const auto& name = part.native();
      if ( part == ".." or name.contains( static_cast< char_type >( '\\' ) ) )
        return std::unexpected( SafePathError::ParentTraversal );
      if ( name.contains( static_cast< char_type >( ':' ) ) )
        return std::unexpected( SafePathError::AbsoluteOrPrefixed );
      out /= part;
    }
    
    if ( out.empty() )
      return std::unexpected( SafePathError::Empty );
    return out;
  }
  
  inline auto is_safe_relative_path( const std::filesystem::path& path )
    -> bool
  { return validate_safe_relative_path( path ).has_value(); }
  
  /// @brief relative を検査し、base_dir につなげる
  inline auto resolve_confined_path( const std::filesystem::path& base_dir, const std::filesystem::path& relative )
    -> std::expected< std::filesystem::path, SafePathError >
  { return validate_safe_relative_path( relative ).transform( [ & ]( const auto& r ){ return base_dir / r; } ); }
}
