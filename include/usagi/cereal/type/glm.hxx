/// @file
/// @brief GLM のベクトル、行列、クォータニオンを cereal で直列化する
/// @note 行列は列ごとに直列化する。2.0.0 より前は、正方行列以外で一部の列が失われる不具合があった
#pragma once

#include <cereal/cereal.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// cereal が ADL で見つけられるように、glm の名前空間へ置く
namespace glm
{
  template < typename ARCHIVE, length_t L, typename T, qualifier Q >
  auto serialize( ARCHIVE& a, vec< L, T, Q >& v )
    -> void
  {
    a( cereal::make_nvp( "x", v.x ) );
    if constexpr ( L >= 2 ) a( cereal::make_nvp( "y", v.y ) );
    if constexpr ( L >= 3 ) a( cereal::make_nvp( "z", v.z ) );
    if constexpr ( L >= 4 ) a( cereal::make_nvp( "w", v.w ) );
  }
  
  template < typename ARCHIVE, typename T, qualifier Q >
  auto serialize( ARCHIVE& a, qua< T, Q >& v )
    -> void
  { a( cereal::make_nvp( "x", v.x ), cereal::make_nvp( "y", v.y ), cereal::make_nvp( "z", v.z ), cereal::make_nvp( "w", v.w ) ); }
  
  template < typename ARCHIVE, length_t C, length_t R, typename T, qualifier Q >
  auto serialize( ARCHIVE& a, mat< C, R, T, Q >& m )
    -> void
  {
    for ( length_t n = 0; n < C; ++n )
      a( m[ n ] );
  }
}
