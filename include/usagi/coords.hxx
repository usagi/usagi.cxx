/// @file
/// @brief 3 次元の直交座標系の定義と、誤差の無い相互変換
/// @note 名前と値は usagi.rs の usagi::coords と同じ
#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace usagi::coords
{
  enum class Axis3 : std::uint8_t { X, Y, Z };
  
  enum class SignedAxis3 : std::uint8_t { PosX, NegX, PosY, NegY, PosZ, NegZ };
  
  constexpr auto axis( const SignedAxis3 a ) noexcept
    -> Axis3
  { return static_cast< Axis3 >( static_cast< std::uint8_t >( a ) >> 1 ); }
  
  constexpr auto index( const Axis3 a ) noexcept
    -> std::size_t
  { return static_cast< std::size_t >( a ); }
  
  constexpr auto is_negative( const SignedAxis3 a ) noexcept
    -> bool
  { return static_cast< std::uint8_t >( a ) & 1; }
  
  constexpr auto operator-( const SignedAxis3 a ) noexcept
    -> SignedAxis3
  { return static_cast< SignedAxis3 >( static_cast< std::uint8_t >( a ) ^ 1 ); }
  
  constexpr auto unit_vec( const SignedAxis3 a ) noexcept
    -> std::array< double, 3 >
  {
    std::array< double, 3 > r{ };
    r[ index( axis( a ) ) ] = is_negative( a ) ? -1.0 : 1.0;
    return r;
  }
  
  /// @brief 右 ( 東 )、上 ( 天頂 )、前 ( 北 ) がどの軸かで表す座標系
  struct CoordFrame3
  {
    SignedAxis3 right;
    SignedAxis3 up;
    SignedAxis3 forward;
    
    /// OpenGL, WebGL, Three.js: 右手系、+X 右、+Y 上、-Z 前
    static const CoordFrame3 OPENGL_Y_UP_RH;
    /// glTF 2.0, VRM 1.0: 右手系、-X がキャラクターの右、+Y 上、+Z 前
    static const CoordFrame3 GLTF_Y_UP_RH;
    /// Unity, DirectX, VMC: 左手系、+X 右、+Y 上、+Z 前
    static const CoordFrame3 UNITY_Y_UP_LH;
    /// Blender, CAD: 右手系、+X 右、+Y 前、+Z 上
    static const CoordFrame3 BLENDER_Z_UP_RH;
    /// GIS の East-North-Up: BLENDER_Z_UP_RH と同じ
    static const CoordFrame3 GIS_ENU;
    /// 航空、船舶の North-East-Down: 右手系、+X 北、+Y 東、+Z 下
    static const CoordFrame3 GIS_NED;
    /// Unreal Engine: 左手系、+X 前、+Y 右、+Z 上
    static const CoordFrame3 UNREAL_Z_UP_LH;
    
    /// @return 3 つの向きが別々の軸でなければ nullopt
    static constexpr auto try_new( const SignedAxis3 right, const SignedAxis3 up, const SignedAxis3 forward ) noexcept
      -> std::optional< CoordFrame3 >
    {
      const auto r = CoordFrame3{ right, up, forward };
      if ( r.is_orthogonal() )
        return r;
      return std::nullopt;
    }
    
    constexpr auto operator==( const CoordFrame3& ) const noexcept -> bool = default;
    
    constexpr auto is_orthogonal() const noexcept
      -> bool
    { return axis( right ) != axis( up ) and axis( up ) != axis( forward ) and axis( right ) != axis( forward ); }
    
    /// @brief right × forward == up なら右手系
    constexpr auto is_right_handed() const noexcept
      -> bool
    {
      const auto r = unit_vec( right );
      const auto f = unit_vec( forward );
      const auto u = unit_vec( up );
      return ( r[ 1 ] * f[ 2 ] - r[ 2 ] * f[ 1 ] ) * u[ 0 ]
           + ( r[ 2 ] * f[ 0 ] - r[ 0 ] * f[ 2 ] ) * u[ 1 ]
           + ( r[ 0 ] * f[ 1 ] - r[ 1 ] * f[ 0 ] ) * u[ 2 ]
           > 0.0
           ;
    }
    
    /// @brief この座標系の点を target の座標系へ変換する。並べ替えと符号の反転だけなので誤差は無い
    /// @pre 両方とも is_orthogonal()
    template < std::floating_point T >
    constexpr auto convert_to( const CoordFrame3& target, const std::array< T, 3 >& point ) const noexcept
      -> std::array< T, 3 >
    {
      std::array< T, 3 > out{ };
      const auto move = [ & ]( const SignedAxis3 from, const SignedAxis3 to )
      {
        const auto v = point[ index( axis( from ) ) ];
        out[ index( axis( to ) ) ] = is_negative( from ) != is_negative( to ) ? -v : v;
      };
      move( right  , target.right   );
      move( up     , target.up      );
      move( forward, target.forward );
      return out;
    }
  };
  
  inline constexpr CoordFrame3 CoordFrame3::OPENGL_Y_UP_RH { SignedAxis3::PosX, SignedAxis3::PosY, SignedAxis3::NegZ };
  inline constexpr CoordFrame3 CoordFrame3::GLTF_Y_UP_RH   { SignedAxis3::NegX, SignedAxis3::PosY, SignedAxis3::PosZ };
  inline constexpr CoordFrame3 CoordFrame3::UNITY_Y_UP_LH  { SignedAxis3::PosX, SignedAxis3::PosY, SignedAxis3::PosZ };
  inline constexpr CoordFrame3 CoordFrame3::BLENDER_Z_UP_RH{ SignedAxis3::PosX, SignedAxis3::PosZ, SignedAxis3::PosY };
  inline constexpr CoordFrame3 CoordFrame3::GIS_ENU        { SignedAxis3::PosX, SignedAxis3::PosZ, SignedAxis3::PosY };
  inline constexpr CoordFrame3 CoordFrame3::GIS_NED        { SignedAxis3::PosY, SignedAxis3::NegZ, SignedAxis3::PosX };
  inline constexpr CoordFrame3 CoordFrame3::UNREAL_Z_UP_LH { SignedAxis3::PosY, SignedAxis3::PosZ, SignedAxis3::PosX };
}
