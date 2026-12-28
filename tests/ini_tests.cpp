#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN

#include <doctest/doctest.h>
#include <cfg/ini.h>


TEST_CASE("Basic INI parsing") {
    std::string input = R"(
app = My Application

[User]
name = John
age = 25
)";

    auto parsed = cfg::ini::parse(input);

    REQUIRE(parsed.has_value());

    auto name = parsed->get_entry("User", "name");
    auto age = parsed->get_entry<int>("User", "age");

    REQUIRE(name.has_value());
    REQUIRE(age.has_value());

    CHECK(*name == "John");
    CHECK(*age == 25);
}

TEST_CASE("Value whitespace handling") {
    std::string input = "[Test]\nname =    Hello World    ";

    auto parsed = cfg::ini::parse(input);

    REQUIRE(parsed.has_value());

    auto val = parsed->get_entry("Test", "name");

    REQUIRE(val.has_value());
    CHECK(*val == "Hello World");
}

TEST_CASE("Empty value") {
    std::string input = "[User]\nname =\nage=25";

    auto parsed = cfg::ini::parse(input);
    REQUIRE(parsed.has_value());

    auto name = parsed->get_entry("User", "name");
    auto age = parsed->get_entry<int>("User", "age");

    REQUIRE(name.has_value());
    REQUIRE(age.has_value());
    
    CHECK(*name == "");
    CHECK(*age == 25);
}


TEST_CASE("Type conversions") {
    std::string input = R"(
[Test]
integer = 344
floating = 3.14
enabled = true
disabled = false

text_bool = ON
binary_bool = 0
)";

    auto parsed = cfg::ini::parse(input);
    REQUIRE(parsed.has_value());

    auto integer = parsed->get_entry<int>("Test", "integer");
    auto floating = parsed->get_entry<float>("Test", "floating");
    auto enabled = parsed->get_entry<bool>("Test", "enabled");
    auto disabled = parsed->get_entry<bool>("Test", "disabled");

    REQUIRE(integer.has_value());
    REQUIRE(floating.has_value());
    REQUIRE(enabled.has_value());
    REQUIRE(integer.has_value());

    CHECK(*integer == 344);
    CHECK(*floating == doctest::Approx(3.14));
    CHECK(*enabled == true);
    CHECK(*disabled == false);

    SUBCASE("Case-insensitive bool parsing") {
         auto text_bool = parsed->get_entry<bool>("Test", "text_bool");
         auto binary_bool = parsed->get_entry<bool>("Test", "binary_bool");

        REQUIRE(text_bool.has_value());
        REQUIRE(binary_bool.has_value());
        
        CHECK(*text_bool == true);
        CHECK(*binary_bool == false);
    }
}

TEST_CASE("Invalid section syntax") {
    std::string input = "[Hello\nkey = value";
    auto parsed = cfg::ini::parse(input);
    CHECK_FALSE(parsed.has_value());
}

TEST_CASE("Comments") {
    std::string input = R"(
# Application settings
; Another comment

[User]
name = John
)";

    auto parsed = cfg::ini::parse(input);

    REQUIRE(parsed.has_value());

    auto name = parsed->get_entry("User", "name");

    REQUIRE(name.has_value());
    CHECK(*name == "John");
}

TEST_CASE("Setting an existing entry") {
    std::string input = "[User]\nname = Joe";

    auto parsed = cfg::ini::parse(input);
    REQUIRE(parsed.has_value());

    auto& config = *parsed;

    CHECK(config.set_entry("User", "name", "John"));

    auto name = config.get_entry("User", "name");

    REQUIRE(name.has_value());
    CHECK(*name == "John");
}

TEST_CASE("Handle non-existing sections & keys") {
    using SetResult = cfg::ini::IniFile::SetResult;

    cfg::ini::IniFile ini{};

    SUBCASE("section is created on first insert") {
        const auto result = ini.set_entry("Audio", "volume", "0.8");

        CHECK(result == SetResult::Inserted);
        CHECK(ini.sections.contains("Audio"));

        auto volume = ini.get_entry("Audio", "volume");
        REQUIRE(volume);
        CHECK(*volume == "0.8");
    }

    SUBCASE("existing key is updated, not duplicated") {
        ini.set_entry("Audio", "volume", "0.8");
        const auto result = ini.set_entry("Audio", "volume", "1.0");

        CHECK(result == SetResult::Updated);
        CHECK(ini.sections.at("Audio").entries.size() == 1);
        CHECK(ini.sections.at("Audio").entries.at("volume") == "1.0");
    }

    SUBCASE("earlier keys survive when the section gains a new one") {
        ini.set_entry("Audio", "volume", "0.8");
        ini.set_entry("Audio", "muted", "false");

        CHECK(ini.sections.at("Audio").entries.size() == 2);
        CHECK(ini.sections.at("Audio").entries.at("volume") == "0.8");
        CHECK(ini.sections.at("Audio").entries.at("muted") == "false");
    }

    SUBCASE("global entries follow the same inserted/updated rules") {
        const auto inserted = ini.set_entry("theme", "dark");
        CHECK(inserted == SetResult::Inserted);

        const auto updated = ini.set_entry("theme", "light");
        CHECK(updated == SetResult::Updated);

        CHECK(ini.global_entries.size() == 1);
        CHECK(ini.global_entries.at("theme") == "light");
    }

    SUBCASE("created section survives a serialize round trip") {
        ini.set_entry("Audio", "volume", "0.8");

        auto reparsed = cfg::ini::parse(ini.serialize());
        REQUIRE(reparsed);
        CHECK(reparsed->sections.contains("Audio"));

        auto volume = reparsed->get_entry("Audio", "volume");
        REQUIRE(volume);
        CHECK(*volume == "0.8");
    }
}


TEST_CASE("Serialize with section_gap") {
    std::string input =
        "app = demo\n"
        "[First]\n"
        "first = 1\n"
        "[Second]\n"
        "second = 2\n";

    auto parsed = cfg::ini::parse(input);
    REQUIRE(parsed.has_value());

    auto matches_gap = [](const std::string& output, std::size_t gap) {
        const std::string spacing(gap, '\n');
        const std::string prefix = "app = demo\n" + spacing;

        const std::string first_then_second =
            prefix + "[First]\nfirst = 1\n" + spacing +
            "[Second]\nsecond = 2\n";

        const std::string second_then_first =
            prefix + "[Second]\nsecond = 2\n" + spacing +
            "[First]\nfirst = 1\n";

        return output == first_then_second ||
               output == second_then_first;
    };

    SUBCASE("No additional spacing") {
        CHECK(matches_gap(parsed->serialize(0), 0));
    }

    SUBCASE("One additional newline") {
        CHECK(matches_gap(parsed->serialize(1), 1));
    }

    SUBCASE("Two additional newlines") {
        CHECK(matches_gap(parsed->serialize(2), 2));
    }
}

TEST_CASE("serialize without global entries") {
    auto parsed = cfg::ini::parse(
        "[User]\n"
        "name = John\n"
    );

    REQUIRE(parsed.has_value());

    CHECK(parsed->serialize() ==
        "[User]\n"
        "name = John\n");
}

TEST_CASE("Serialize round trip") {
    std::string input =
        "app = demo\n"
        "[User]\n"
        "name = John\n"
        "age = 25\n"
        "empty =\n"
        "[Display]\n"
        "theme = dark\n";

    auto parsed = cfg::ini::parse(input);
    REQUIRE(parsed.has_value());

    auto output = parsed->serialize();

    auto reparsed = cfg::ini::parse(output);
    REQUIRE(reparsed.has_value());

    auto app = reparsed->get_entry("app");
    auto name = reparsed->get_entry("User", "name");
    auto age = reparsed->get_entry<int>("User", "age");
    auto empty = reparsed->get_entry("User", "empty");
    auto theme = reparsed->get_entry("Display", "theme");

    REQUIRE(app.has_value());
    REQUIRE(name.has_value());
    REQUIRE(age.has_value());
    REQUIRE(empty.has_value());
    REQUIRE(theme.has_value());

    CHECK(*app == "demo");
    CHECK(*name == "John");
    CHECK(*age == 25);
    CHECK(*empty == "");
    CHECK(*theme == "dark");
}
