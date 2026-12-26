# cfg - Lightweight C++23 configuration file parsers.

All the parsers available
| Format | Status |
| :--- | :--- |
| INI | Completed &#10003;|
| DOTENV (`.env`) | Not completed &#10007;|
| CSV / TSV | Not completed &#10007;|
| TOML | Not completed &#10007;|
| YAML | Planned |
| XML subset | Planned |

## Build & Test

```bash
cmake --preset default
cmake --build --preset tests
ctest --preset tests
```

# Examples

Ini file

```c++
#include <cfg/ini.h>
#include <iostream>

int main() {
    auto ini = cfg::ini::parse(R"(
        [window]
        width = 1280
        height = 720
    )");

    if (!ini) return 1;

    auto width = ini->get_entry<int>("window", "width");
    if (width) std::cout << "Width: " << *width << '\n';

    ini->set_entry("window", "width", "1920");

    std::cout << ini->serialize();
}
```

[Complete INI example](examples/ini/complete.cpp)
