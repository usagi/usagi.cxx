# usagi.cxx

**[English](README.md)** | **[日本語](README.ja.md)**

[![CI](https://github.com/usagi/usagi.cxx/actions/workflows/ci.yml/badge.svg)](https://github.com/usagi/usagi.cxx/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

C++23 のための、ヘッダーオンリーの小さな部品集です。2015 年に始まり、2026 年に [`usagi.rs`](https://github.com/usagi/usagi.rs) と対になる C++ 版として作り直しました。

- **既定では依存なし**: `#include <usagi.hxx>` で使えるものは、標準ライブラリーだけで動きます。
- **Rust 版と同じ結果**: `coords` 、 `math` 、 `wgs84` 、 `web_mercator` は、`usagi.rs` 1.0.0 を実行して得た値と照合しています。
- **任意の連携**: picojson ( JSON-RPC 2.0 を含む ) 、Dear ImGui 、cereal + GLM 。

## 使い方

```cmake
include( FetchContent )
FetchContent_Declare( usagi GIT_REPOSITORY https://github.com/usagi/usagi.cxx.git GIT_TAG 2.0.0 )
FetchContent_MakeAvailable( usagi )
target_link_libraries( your_target PRIVATE usagi::usagi )
```

`include` をインクルードパスに加えるだけでも使えます。MSVC では `/std:c++latest /utf-8` を指定してください。

```cpp
#include <usagi.hxx>
#include <usagi/log/easy_logger.hxx>

#include <array>

auto main() -> int
{
  // 音声認識や OCR の結果を整え、どの OS でも使えるファイル名を作る
  const auto text = usagi::text::normalize_interstitial_cjk_spaces( "Rust と WebGL で 地 形 を 描 画" );
  LOGI << text;                                            // Rust と WebGL で地形を描画
  LOGI << usagi::text::sanitize_filename( "Map: 1/2.png" ); // Map_ 1_2.png

  // 羊蹄山を含む地図タイル
  const auto tile = usagi::web_mercator::angle_to_tile( 140.8114, 42.8267, 14 );
  LOGI << tile.x << '/' << tile.y;                         // 14600/6031

  // 東へ 10 m 、北へ 20 m 、上へ 5 m の点を Unity の座標系へ
  using usagi::coords::CoordFrame3;
  const auto p = CoordFrame3::GIS_ENU.convert_to( CoordFrame3::UNITY_Y_UP_LH, std::array{ 10.0, 20.0, 5.0 } );
  LOGI << p[ 0 ] << ", " << p[ 1 ] << ", " << p[ 2 ];      // 10, 5, 20
}
```

## 機能

| ヘッダー ( `usagi/…` ) | 内容 |
| --- | --- |
| `coords.hxx` | OpenGL 、glTF 、Unity 、Blender 、GIS ( ENU 、NED ) 、Unreal Engine の座標系の、誤差の無い相互変換 |
| `wgs84.hxx` 、`web_mercator.hxx` | 準拠楕円体の定数、大圏距離、地図タイルとピクセルの座標 |
| `math.hxx` | 補間、`smoothstep` 、フレームレートに依存しない `exp_decay_lerp` 、角度の正規化、`circular_modulus` 、1€ Filter |
| `nd.hxx` | 連続した要素を固定長の組として見る。`Grid2` 、`Grid2Ref` 、`Grid2Mut` |
| `container/circular_tile.hxx` | 上下左右へずらせる 2 次元の循環バッファー |
| `text.hxx` | Unicode の空白に対応した `trim` 、`split_n_optional` 、日本語の文字間の余計な空白の除去、`sanitize_filename` |
| `env.hxx` 、`fs.hxx` 、`sync.hxx` | 空文字列に惑わされない環境変数、フォルダーの外へ出ない相対パス、`CancelLatch` |
| `chrono.hxx` | ISO 8601 の読み書き |
| `task_system/yieldable_task_system.hxx` | C++20 のコルーチンを順番に少しずつ進める、小さなスケジューラー |
| `base64.hxx` 、`url_encode.hxx` 、`hash/sha1.hxx` | 符号化と厳密な復号、仕様が求める場合のための SHA-1 |
| `flag.hxx` 、`memory/*.hxx` 、`mutex.hxx` 、`iterator.hxx` 、`compiler.hxx` 、`environment.hxx` | 小さな補助 |
| `log/easy_logger.hxx` | 小さなアプリのための `LOGI` 、`LOGD` 、`LOGW` 、`LOGE` ( マクロを定義するため、個別に読み込む ) |

| 任意のヘッダー | 必要なもの |
| --- | --- |
| `json/picojson.hxx` | [picojson](https://github.com/kazuho/picojson) |
| `imgui.hxx` | [Dear ImGui](https://github.com/ocornut/imgui) |
| `cereal/type/glm.hxx` | [cereal](https://github.com/USCiLab/cereal) と [GLM](https://github.com/g-truc/glm) |

## 必要な環境

C++23 に対応したコンパイラーと標準ライブラリー。GCC 15 、Clang 21 ( libstdc++ ) 、Visual Studio 2022 17.14 で検査しています。

```sh
cmake -S . -B build -DUSAGI_BUILD_INTEGRATION_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

`USAGI_BUILD_INTEGRATION_TESTS` は picojson 、Dear ImGui 、cereal 、GLM をダウンロードします。標準ライブラリーだけで動く部分のテストには不要です。

## 1.0.0 からの移行

以前の版はタグ [`1.0.0`](https://github.com/usagi/usagi.cxx/tree/1.0.0) に残してあり、C++17 で使えます。

**外したもの**: `http` 、`gl` 、`bullet` 、`zip` 、`brotli` 、`keyboard` 、`external_library` 。1.0.0 の `http` と `zip` は、新しいコードには使わないでください。HTTPS クライアントは TLS 1.0 を使い、証明書を検証しません。`unzip` は、展開先のフォルダーの外への書き込みを防ぎません。

**変わったもの**:

| 部分 | 変更 |
| --- | --- |
| Boost | 使わなくなった。`boost::optional` は `std::optional` に、`boost::filesystem::path` は `std::filesystem::path` になった |
| `json/picojson` | `get_value_optional` はポインターを返す。文字列から数値へは、全体が数値の場合だけ変換する。範囲外の数値は例外になる |
| `jsonrpc20::server_type` | `connect` は `connection_type` を返す。メソッドの無い要求は `-32600` になる。`serve` は通知とバッチも扱う |
| `task_system` | タスクは C++20 のコルーチンになった。`task_type` を返し、`co_await yield;` と書く。最初の `consume_one` までは始まらない |
| `base64::decode` | 不正な入力は、手前までの結果を返さずに例外になる |
| `chrono` | `to_string_iso8601_jst` は非推奨になり、`to_string_iso8601_local` に改名した。`to_string_iso8601` と `windows_query_performance_counter_clock` は無くなった。`time_zone_difference` は夏時間を含む |
| `log/easy_logger` | Boost.Timer と Boost.Chrono を使う設定は無くなった。`windows.h` を読み込まなくなった |
| `container/circular_tile` | `boost::circular_buffer` を継承しなくなり、`operate_cols` 、`begin` 、`end` は無くなった |
| `imgui` | 登録した関数はメニューやボタンの描画が終わってから呼ぶため、その中で項目を変更できる |
| `cereal/type/glm` | 正方行列以外でもすべての列を保存する。以前の版で保存した、正方行列以外のデータは読めない |

## 謝辞

- 札幌C++勉強会 / もくもく会
- ignis さん

## ライセンス

- [MIT](LICENSE)

## 作者

- USAGI.NETWORK / Usagi Ito <https://usagi.network> — 北海道札幌市より
