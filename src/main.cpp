#include <print>
#include "ini.h"

int main(int argc, char **argv) {

    std::string content = "";
    auto _ = cfg::ini::parse(content);
    std::print("Hello {}", "world");
    return 0;
}
