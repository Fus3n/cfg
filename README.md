# cfg - Lightweight C++23 config parsers

`cfg` is a collection of hand-written, header-only config parsers. The goal is to provide a modern C++23 API with zero external dependencies that is easy to drop into any project.

All the parsers available
| Format | Status |
| :--- | :--- |
| INI | Completed &#10003;|
| DOTENV (`.env`) | In progress &#10007;|
| CSV / TSV | Not completed &#10007;|
| TOML | Not completed &#10007;|
| YAML | Planned |
| XML subset | Planned |

# Examples

<details>
<summary><b>INI</b></summary>

```cpp
#include <cfg/ini.h>
#include <print>

int main() {
    auto ini = cfg::ini::parse(R"(
        [window]
        width = 1280
        height = 720
    )");

    if (!ini) return 1;

    auto width = ini->get_entry<int>("window", "width");
    if (width) std::println("Width: {}", *width);

    ini->set_entry("window", "width", "1920");

    std::cout << ini->serialize();
}
```

[Complete INI example](examples/ini/complete.cpp)

</details>

<details>
<summary><b>DOTENV</b></summary>

Coming soon.

</details>

## Build & Test

```bash
cmake --preset default
cmake --build --preset tests
ctest --preset tests
```

## Installation

Each parser is one header with no dependencies. Copy the ones you use, or pull the repo with CMake.

You need a C++23 compiler: GCC 14+, Clang 18+, or MSVC 19.52+

### Copy the header

Keep `ini.h` inside a `cfg` directory so `#include <cfg/ini.h>` resolves:

```
your_project/
├── external/
│   └── cfg/
│       └── ini.h
└── main.cpp
```

```bash
mkdir -p external/cfg
curl -L -o external/cfg/ini.h \
  https://raw.githubusercontent.com/Fus3n/cfg/v0.1.0/include/cfg/ini.h
```

Add `external` to your include path:

```cmake
target_include_directories(app PRIVATE external)
```

Or pass `-Iexternal` if you compile from the command line.

### FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(cfg
    URL https://github.com/Fus3n/cfg/archive/refs/tags/v0.1.0.tar.gz
)
FetchContent_MakeAvailable(cfg)

target_link_libraries(app PRIVATE cfg::cfg)
```

### Submodule

```bash
git submodule add https://github.com/Fus3n/cfg.git external/cfg
```

```cmake
add_subdirectory(external/cfg)
target_link_libraries(app PRIVATE cfg::cfg)
```
