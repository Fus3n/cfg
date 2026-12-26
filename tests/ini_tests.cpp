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
    CHECK(*val == "Hello World    ");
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
