# USAGI

This is the library for modern C++ projects presented by Usagi Ito<usagi@WonderRabbitProject.net> since 2015.

## Note

This library will be under development forever, maybe. It integrates features that were implemented in the author's older libraries.

It was written in 2015-2017. In December 2026, the part that depends only on the standard library was updated and tested with GCC 15, Clang 21 and Visual Studio 2022.

| Part | Depends on | State |
| --- | --- | --- |
| `base64`, `chrono`, `compiler`, `environment`, `flag`, `iterator`, `log`, `math`, `memory`, `mutex`, `url_encode`, `container/indices_2d` | C++17 standard library | Updated and tested in 2026 |
| `bullet`, `brotli`, `cereal`, `container/circular_tile`, `external_library`, `gl`, `hash`, `http`, `imgui`, `json`, `keyboard`, `task_system`, `zip` | Boost, picojson, LibreSSL, GLM, Dear ImGui and others | As of 2017, not verified with current versions |

In particular, `http` was written for a 2017 version of LibreSSL. Please do not use it for new projects without reviewing it.

## Usage

This library is header-only and requires C++17 or later. Add `include` to your include path, or use CMake:

```cmake
add_subdirectory( usagi.cxx )
target_link_libraries( your_target PRIVATE usagi::usagi )
```

To build and run the tests:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Concept

- Include useful helper free functions and types.
- Subdivide a feature unit.
- Documentation by the Doxygen.
- Support header only usage as much as possible.

## features

### usagi::chrono

- to_string_iso8601_gmt: convert from a `time_point` to a ISO8601-`string` in GMT
- to_string_iso8601_jst: convert from a `time_point` to a ISO8601-`string` in the local time zone of the environment (JST in Japan)
- from_iso8601: convert from a ISO8601-`string` to a `time_point`
- time_zone_difference: get a time zone difference in the standard time

### usagi::container

- circular_tile: a container type as a 2d-circular buffer

### usagi::flag

- wrapper: a wrapper to use an `enum class`, an `enum` or an integer as flags

### usagi::log

- easy_logger: `LOGI`, `LOGD`, `LOGW` and `LOGE` for small applications

### usagi::math

- circular_modulus: modulus for get an unified sequence in all negative or positive values

### usagi::memory

#### Macros

- ARRAY_ELEMENTSOF: get a count of elements in an array type.
- ELEMENTSOF: get a count of elements in a type.
- OFFSETOF: get a memory address offset of element in a type.

### usagi/environment_special_support.hxx

Have an easy development for several strange environment if include it.

#### For the Windows Environment

- usagi/environment_special_support/winsock.hxx
- usagi/environment_special_support/windows.hxx
- usagi/environment_special_support/ciso646.hxx
- usagi/environment_special_support/use_math_defines.hxx

#### For the Emscripten Environment

- usagi/environment_special_support/emscripten.hxx

## License

- [MIT](LICENSE)

## Author

- Usagi Ito<usagi@WonderRabbitProject.net>
