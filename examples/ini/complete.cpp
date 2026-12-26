// test this example with clang: clang++ -std=c++23 -Wall -Wextra -Wpedantic -Werror -Iinclude examples/ini/complete.cpp -o complete.exe
#include <cfg/ini.h>

#include <cstdlib>
#include <iostream>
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
        std::cerr << "Could not parse configuration: "
                  << parsed.error().msg << '\n';

        // ParseError also exposes the location as separate line and column
        // fields through parsed.error().line and parsed.error().col. Those
        // can be used by an editor or other caller without parsing the message.
        return EXIT_FAILURE;
    }

    auto ini = std::move(*parsed);
    std::cout << "Configuration loaded.\n";

    // Read global entries. The default type is std::string; specify a type
    // when you want the library to convert the stored text.
    auto app_name = ini.get_entry("app_name");
    auto version = ini.get_entry<int>("version");
    auto debug = ini.get_entry<bool>("debug");
    auto telemetry = ini.get_entry<bool>("telemetry");

    if (!app_name || !version || !debug || !telemetry) {
        std::cerr << "Could not read the application settings.\n";
        return EXIT_FAILURE;
    }

    std::cout << *app_name << " v" << *version << '\n';
    std::cout << std::boolalpha;
    std::cout << "Debug: " << *debug << '\n';
    std::cout << "Telemetry: " << *telemetry << '\n';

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
        std::cerr << "Could not read the window or player settings.\n";
        return EXIT_FAILURE;
    }

    std::cout << "Window: " << *width << 'x' << *height
              << ", fullscreen=" << *fullscreen
              << ", scale=" << *scale
              << ", vsync=" << *vsync << '\n';
    std::cout << "Player: " << *player_name
              << " (level " << *player_level << ")\n";
    std::cout << "Subtitle: \"" << *subtitle << "\"\n";

    // A lookup can fail because the section or key does not exist, or because
    // the stored text cannot be converted to the requested type.
    auto missing_section = ini.get_entry<int>("Audio", "volume");
    if (!missing_section) {
        std::cout << "\nAudio setting: " << missing_section.error().msg << '\n';
    }

    auto missing_key = ini.get_entry<int>("Window", "refresh_rate");
    if (!missing_key) {
        std::cout << "Missing window setting: " << missing_key.error().msg << '\n';
    }

    auto invalid_conversion = ini.get_entry<int>("app_name");
    if (!invalid_conversion) {
        std::cout << "Invalid conversion: " << invalid_conversion.error().msg << '\n';
    }

    // set_entry() inserts a new value or replaces an existing one.
    // Its return value tells you which operation happened.
    using SetResult = cfg::ini::IniFile::SetResult;

    const auto inserted = ini.set_entry("theme", "dark");
    if (inserted == SetResult::Inserted) {
        std::cout << "\nAdded the global theme setting.\n";
    }

    const auto updated = ini.set_entry("theme", "light");
    if (updated == SetResult::Updated) {
        std::cout << "Updated the global theme setting.\n";
    }

    ini.set_entry("Window", "width", "1920");
    ini.set_entry("Window", "height", "1080");
    ini.set_entry("Window", "antialiasing", "4");

    // set_entry() does not create a missing section. It reports
    // SectionNotFound, so create the section before inserting into it.
    const auto missing_audio = ini.set_entry("Audio", "volume", "0.8");
    if (missing_audio == SetResult::SectionNotFound) {
        std::cout << "Audio section does not exist yet. Creating it now.\n";
    }

    ini.sections.try_emplace("Audio");
    ini.set_entry("Audio", "volume", "0.8");
    ini.set_entry("Audio", "muted", "false");

    // Sections are publicly accessible. Create one before calling the
    // section-specific set_entry() overload.
    // serialize() converts the current IniFile back into INI text.
    // section_gap controls the number of extra blank lines between sections.
    const std::string serialized = ini.serialize();
    std::cout << "\nSerialized configuration\n";
    std::cout << serialized;

    std::cout << "\nSerialized with no extra blank lines between sections\n";
    std::cout << ini.serialize(0);

    // The serialized text can be parsed again to create another IniFile.
    auto reparsed = cfg::ini::parse(serialized);
    if (!reparsed) {
        std::cerr << "Could not parse the serialized configuration: "
                  << reparsed.error().msg << '\n';
        return EXIT_FAILURE;
    }

    auto saved_width = reparsed->get_entry<int>("Window", "width");
    auto saved_volume = reparsed->get_entry<double>("Audio", "volume");

    if (saved_width && saved_volume) {
        std::cout << "\nRead values back from the serialized configuration\n";
        std::cout << "Window width: " << *saved_width << '\n';
        std::cout << "Audio volume: " << *saved_volume << '\n';
    }

    // Invalid INI input returns ParseError instead of an IniFile.
    const std::string invalid_config = "[Window\nwidth = 1280\n";
    auto invalid = cfg::ini::parse(invalid_config);
    if (!invalid) {
        std::cout << "\nInvalid configuration: " << invalid.error().msg << '\n';
    }

    // Parser is also available directly for callers who need "lower-level"
    // access to its public file, has_err(), and error() members. It stores a
    // string_view, so the source string must outlive the Parser.
    const std::string parser_source = "[Example]\nmessage = Hello\n";
    cfg::ini::Parser parser{std::string_view{parser_source}};
    parser.parse();

    if (parser.has_err()) {
        std::cerr << "Parser error: " << parser.error().msg << '\n';
        return EXIT_FAILURE;
    }

    auto message = parser.file.get_entry("Example", "message");
    if (message) {
        std::cout << "\nDirect Parser result: " << *message << '\n';
    }

    return EXIT_SUCCESS;
}
