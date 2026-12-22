#pragma once

namespace usagi
{
  namespace compiler
  {
    enum class type : unsigned
    { UNKNOWN
    , MSVC
    , CLANG
    , GCC
    , ICC
    };
    
    constexpr auto compile_time =
// ICC は _MSC_VER や __GNUC__ も定義するため最初に判定する
#if defined ( __INTEL_COMPILER ) || defined ( __ICC )
      type::ICC
#elif defined ( _MSC_VER )
      type::MSVC
#elif defined ( __clang__ )
      type::CLANG
#elif defined ( __GNUC__ )
      type::GCC
#else
      type::UNKNOWN
#endif
    ;
  }
}
