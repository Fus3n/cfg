// test this example with clang: clang++ -std=c++23 -Wall -Wextra -Wpedantic -Werror -Iinclude examples/ini/complete.cpp -o complete.exe
#include <cfg/ini.h>

#include <cstdio>
#include <cstdlib>
#include <print>
#include <string>
#include <string_view>
#include <utility>

int main() {
    // An INI document can contain global entries, comments, and named sections.
    // Repeated section names add entries to the existing section.
    const std::string config = R"ini(
# Application settings
app_name = Notes
version = 2
debug = false
telemetry = 0

[Window]
width = 1280
height = 720
fullscreen = false
scale = 1.25
vsync = on

[Player]
name = John
level = 15
subtitle =
)ini";

    // Parse the document. The returned expected contains either an IniFile
    // or a ParseError.
    auto parsed = cfg::ini::parse(config);
    if (!parsed) {
        std::println(stderr, "Could not parse configuration: {}", parsed.error().msg);

        // ParseError also exposes the location as separate line and column
        // fields through parsed.error().line and parsed.error().col. Those
        // can be used by an editor or other caller without parsing the message.
        return EXIT_FAILURE;
    }

    auto ini = std::move(*parsed);
    std::println("Configuration loaded.");

    // Read global entries. The default type is std::string; specify a type
    // when you want the library to convert the stored text.
    auto app_name = ini.get_entry("app_name");
    auto version = ini.get_entry<int>("version");
    auto debug = ini.get_entry<bool>("debug");
    auto telemetry = ini.get_entry<bool>("telemetry");

    if (!app_name || !version || !debug || !telemetry) {
        std::println(stderr, "Could not read the application settings.");
        return EXIT_FAILURE;
    }

    std::println("{} v{}", *app_name, *version);
    std::println("Debug: {}", *debug);
    std::println("Telemetry: {}", *telemetry);

    // Read values from a section. Integer, floating-point, and boolean
    // conversions are supported in addition to strings.
    auto width = ini.get_entry<int>("Window", "width");
    auto height = ini.get_entry<int>("Window", "height");
    auto fullscreen = ini.get_entry<bool>("Window", "fullscreen");
    auto scale = ini.get_entry<double>("Window", "scale");
    auto vsync = ini.get_entry<bool>("Window", "vsync");
    auto player_name = ini.get_entry("Player", "name");
    auto player_level = ini.get_entry<int>("Player", "level");
    auto subtitle = ini.get_entry("Player", "subtitle");

    if (!width || !height || !fullscreen || !scale || !vsync ||
        !player_name || !player_level || !subtitle) {
        std::println(stderr, "Could not read the window or player settings.");
        return EXIT_FAILURE;
    }

    std::println("Window: {}x{}, fullscreen={}, scale={}, vsync={}", *width, *height, *fullscreen, *scale, *vsync);
    std::println("Player: {} (level {})", *player_name, *player_level);
    std::println("Subtitle: \"{}\"", *subtitle);

    // A lookup can fail because the section or key does not exist, or because
    // the stored text cannot be converted to the requested type.
    auto missing_section = ini.get_entry<int>("Audio", "volume");
    if (!missing_section) {
        std::println("\nAudio setting: {}", missing_section.error().msg);
    }

    auto missing_key = ini.get_entry<int>("Window", "refresh_rate");
    if (!missing_key) {
        std::println("Missing window setting: {}", missing_key.error().msg);
    }

    auto invalid_conversion = ini.get_entry<int>("app_name");
    if (!invalid_conversion) {
        std::println("Invalid conversion: {}", invalid_conversion.error().msg);
    }

    // set_entry() inserts a new value or replaces an existing one.
    // Its return value tells you which operation happened.
    using SetResult = cfg::ini::IniFile::SetResult;

    const auto inserted = ini.set_entry("theme", "dark");
    if (inserted == SetResult::Inserted) {
        std::println("\nAdded the global theme setting.");
    }

    const auto updated = ini.set_entry("theme", "light");
    if (updated == SetResult::Updated) {
        std::println("Updated the global theme setting.");
    }

    ini.set_entry("Window", "width", "1920");
    ini.set_entry("Window", "height", "1080");
    ini.set_entry("Window", "antialiasing", "4");

    // set_entry() does not create a missing section. It reports
    // SectionNotFound, so create the section before inserting into it.
    const auto missing_audio = ini.set_entry("Audio", "volume", "0.8");
    if (missing_audio == SetResult::SectionNotFound) {
        std::println("Audio section does not exist yet. Creating it now.");
    }

    // Sections are publicly accessible. Create one before calling the
    // section-specific set_entry() overload.
    ini.sections.try_emplace("Audio");
    ini.set_entry("Audio", "volume", "0.8");
    ini.set_entry("Audio", "muted", "false");

    // serialize() converts the current IniFile back into INI text.
    // section_gap controls the number of extra blank lines between sections.
    const std::string serialized = ini.serialize();
    std::println("\nSerialized configuration");
    std::print("{}", serialized);

    std::println("\nSerialized with no extra blank lines between sections");
    std::print("{}", ini.serialize(0));

    // Invalid INI input returns ParseError instead of an IniFile.
    const std::string invalid_config = "[Window\nwidth = 1280\n";
    auto invalid = cfg::ini::parse(invalid_config);
    if (!invalid) {
        std::println("\nInvalid configuration: {}", invalid.error().msg);
    }

    // Parser is also available directly for callers who need "lower-level"
    // access to its public file, has_err(), and error() members. It stores a
    // string_view, so the source string must outlive the Parser.
    const std::string parser_source = "[Example]\nmessage = Hello\n";
    cfg::ini::Parser parser{std::string_view{parser_source}};
    parser.parse();

    if (parser.has_err()) {
        std::println(stderr, "Parser error: {}", parser.error().msg);
        return EXIT_FAILURE;
    }

    auto message = parser.file.get_entry("Example", "message");
    if (message) {
        std::println("\nDirect Parser result: {}", *message);
    }

    return EXIT_SUCCESS;
}
