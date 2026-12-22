#pragma once

#include <iostream>

/// @brief 外部のテストフレームワークに頼らない最小限の検査
inline int failures = 0;

#define CHECK( ... ) \
  do \
  { \
    if ( not ( __VA_ARGS__ ) ) \
    { \
      ++failures; \
      std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " << #__VA_ARGS__ << "\n"; \
    } \
  } \
  while ( false )

#define CHECK_EQ( ACTUAL, EXPECTED ) \
  do \
  { \
    const auto actual_   = ACTUAL; \
    const auto expected_ = EXPECTED; \
    if ( not ( actual_ == expected_ ) ) \
    { \
      ++failures; \
      std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " << #ACTUAL << " == " << expected_ << ", actual: " << actual_ << "\n"; \
    } \
  } \
  while ( false )

#define CHECK_THROWS( ... ) \
  do \
  { \
    auto thrown_ = false; \
    try { (void)( __VA_ARGS__ ); } catch ( const std::exception& ) { thrown_ = true; } \
    CHECK( thrown_ && #__VA_ARGS__ ); \
  } \
  while ( false )
