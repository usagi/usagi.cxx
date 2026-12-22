# usagi.cxx

**[English](README.md)** | **[日本語](README.ja.md)**

[![CI](https://github.com/usagi/usagi.cxx/actions/workflows/ci.yml/badge.svg)](https://github.com/usagi/usagi.cxx/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Header-only building blocks for C++23, started in 2015 and rebuilt in 2026 as the C++ counterpart of [`usagi.rs`](https://github.com/usagi/usagi.rs).

- **No dependencies by default.** Everything in `#include <usagi.hxx>` uses only the standard library.
- **Same results as Rust.** `coords`, `math`, `wgs84` and `web_mercator` are tested against values produced by running `usagi.rs` 1.0.0.
- **Optional integrations** for picojson (with JSON-RPC 2.0), Dear ImGui, and cereal with GLM.

## Quick start

```cmake
include( FetchContent )
FetchContent_Declare( usagi GIT_REPOSITORY https://github.com/usagi/usagi.cxx.git GIT_TAG 2.0.0 )
FetchContent_MakeAvailable( usagi )
target_link_libraries( your_target PRIVATE usagi::usagi )
```

Or just add `include` to your include path. With MSVC, use `/std:c++latest /utf-8`.

```cpp
#include <usagi.hxx>
#include <usagi/log/easy_logger.hxx>

#include <array>

auto main() -> int
{
  // Clean up speech recognition or OCR output, and make a file name that is safe on every OS
  const auto text = usagi::text::normalize_interstitial_cjk_spaces( "Rust と WebGL で 地 形 を 描 画" );
  LOGI << text;                                            // Rust と WebGL で地形を描画
  LOGI << usagi::text::sanitize_filename( "Map: 1/2.png" ); // Map_ 1_2.png

  // The map tile that contains Mt. Yotei, Hokkaido
  const auto tile = usagi::web_mercator::angle_to_tile( 140.8114, 42.8267, 14 );
  LOGI << tile.x << '/' << tile.y;                         // 14600/6031

  // 10 m east, 20 m north and 5 m up, in the Unity coordinate system
  using usagi::coords::CoordFrame3;
  const auto p = CoordFrame3::GIS_ENU.convert_to( CoordFrame3::UNITY_Y_UP_LH, std::array{ 10.0, 20.0, 5.0 } );
  LOGI << p[ 0 ] << ", " << p[ 1 ] << ", " << p[ 2 ];      // 10, 5, 20
}
```

## Modules

| Header (`usagi/…`) | What it does |
| --- | --- |
| `coords.hxx` | Lossless conversion between OpenGL, glTF, Unity, Blender, GIS (ENU, NED) and Unreal Engine axes |
| `wgs84.hxx`, `web_mercator.hxx` | Ellipsoid constants, great-circle distance, map tile and pixel coordinates |
| `math.hxx` | Interpolation, `smoothstep`, frame-rate-independent `exp_decay_lerp`, angle wrapping, `circular_modulus`, 1€ Filter |
| `nd.hxx` | View a flat range as fixed-size groups; `Grid2`, `Grid2Ref`, `Grid2Mut` |
| `container/circular_tile.hxx` | A 2D ring buffer that scrolls in four directions |
| `text.hxx` | Unicode-aware `trim`, `split_n_optional`, removal of stray spaces between Japanese characters, `sanitize_filename` |
| `env.hxx`, `fs.hxx`, `sync.hxx` | Environment variables without the empty-string trap, relative paths that cannot escape a folder, `CancelLatch` |
| `chrono.hxx` | ISO 8601 parsing and formatting |
| `task_system/yieldable_task_system.hxx` | A small round-robin scheduler for C++20 coroutines |
| `base64.hxx`, `url_encode.hxx`, `hash/sha1.hxx` | Encoding, strict decoding, SHA-1 for protocols that require it |
| `flag.hxx`, `memory/*.hxx`, `mutex.hxx`, `iterator.hxx`, `compiler.hxx`, `environment.hxx` | Small helpers |
| `log/easy_logger.hxx` | `LOGI`, `LOGD`, `LOGW`, `LOGE` for small applications (defines macros, so include it separately) |

| Optional header | Requires |
| --- | --- |
| `json/picojson.hxx` | [picojson](https://github.com/kazuho/picojson) |
| `imgui.hxx` | [Dear ImGui](https://github.com/ocornut/imgui) |
| `cereal/type/glm.hxx` | [cereal](https://github.com/USCiLab/cereal) and [GLM](https://github.com/g-truc/glm) |

The comments in the headers are in Japanese.

## Requirements

A compiler and standard library with C++23 support. Tested with GCC 15, Clang 21 (with libstdc++) and Visual Studio 2022 17.14.

```sh
cmake -S . -B build -DUSAGI_BUILD_INTEGRATION_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

`USAGI_BUILD_INTEGRATION_TESTS` downloads picojson, Dear ImGui, cereal and GLM. Leave it off to test only the parts that use the standard library.

## Upgrading from 1.0.0

Tag [`1.0.0`](https://github.com/usagi/usagi.cxx/tree/1.0.0) keeps the previous version, which works with C++17.

**Removed**: `http`, `gl`, `bullet`, `zip`, `brotli`, `keyboard` and `external_library`. Please do not take `http` or `zip` from 1.0.0 for new code: the HTTPS client uses TLS 1.0 and does not verify certificates, and `unzip` does not stop files from being written outside the destination folder.

**Changed**:

| Part | Change |
| --- | --- |
| Boost | No longer used. `boost::optional` became `std::optional`, `boost::filesystem::path` became `std::filesystem::path` |
| `json/picojson` | `get_value_optional` returns a pointer. Strings are converted to numbers only when the whole string is a number, and out-of-range numbers throw |
| `jsonrpc20::server_type` | `connect` returns `connection_type`. A request without a method is now `-32600`. `serve` handles notifications and batches |
| `task_system` | Tasks are C++20 coroutines: return `task_type` and write `co_await yield;`. They do not start until the first `consume_one` |
| `base64::decode` | Throws on invalid input instead of returning the part before it |
| `chrono` | `to_string_iso8601_jst` is deprecated in favor of `to_string_iso8601_local`. `to_string_iso8601` and `windows_query_performance_counter_clock` were removed. `time_zone_difference` includes daylight saving time |
| `log/easy_logger` | The options for Boost.Timer and Boost.Chrono were removed. It no longer includes `windows.h` |
| `container/circular_tile` | No longer derives from `boost::circular_buffer`; `operate_cols`, `begin` and `end` were removed |
| `imgui` | Callbacks run after the menu or the buttons are drawn, so they can modify them |
| `cereal/type/glm` | Non-square matrices keep all columns. Data of such matrices written by older versions cannot be read |

## Special thanks

- Sapporo C++ study group (札幌C++勉強会 / もくもく会)
- ignis

## License

- [MIT](LICENSE)

## Author

- USAGI.NETWORK / Usagi Ito <https://usagi.network> — Made in Sapporo, Hokkaido, Japan.
