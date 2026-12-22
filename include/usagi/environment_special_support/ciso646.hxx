/// @file
/// @brief ciso646
/// @note C++言語規格として本来<ciso646>のインクルード無しに使用可能だが、MSVC++では /permissive- を付けない場合に明示的なインクルードが必要となる
/// @note <ciso646> は C++20 で削除されたため、以降の規格でも使える <iso646.h> をインクルードする

#pragma once

#ifndef USAGI_ENVIRONMENT_SPECIAL_SUPPORT_NO_CISO646
#ifdef _MSC_VER
  #include <iso646.h>
#endif
#endif
