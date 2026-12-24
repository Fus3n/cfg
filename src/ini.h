#pragma once

#include "string_view"
#include <string>
#include <string_view>
#include <unordered_map>
#include <expected>
#include <vector>
#include <cctype>

namespace cfg::ini {

    struct ParseError {
        size_t line;
        size_t col;
        std::string message;
    };

    struct Sections {
        std::string name;
        std::unordered_map<std::string, std::string> values;
    };

    struct IniFile {
        std::unordered_map<std::string, Sections> sections;
    };

    class Parser {
    public:
        IniFile file{};

        Parser(std::string_view view): src(view) {}

        bool has_err() { return has_errors; }
        ParseError error() { return pe; }

        void advance() {
            curr_idx++;
            if (curr_idx < src.size()) {
                curr_char = src[curr_idx];
                return;
            }
            curr_char = '\0';

            if (curr_char == '\n') {
                line++;
                col = 0;
            } else col++;
        }

        void parse() {
            advance();

            while (curr_char != '\0') {
                while (std::isspace(static_cast<unsigned char>(curr_char))) {
                    advance();
                }

                switch (curr_char) {
                    case '[': {
                        if (!parse_section()) return;
                        break;
                    }
                }
            }
        }

    private:

        size_t col = 0;
        size_t line = 0;

        std::string_view src;
        char curr_char = '\0';
        size_t curr_idx = -1;
        bool has_errors = false;

        ParseError pe{};

        bool parse_section() {
            advance();

            std::string name;

            while (curr_char != ']' && curr_char != '\0' ) {
                name += curr_char;
                advance();
            }

            if (curr_char != ']') {
                has_errors = true;
                return false;
            }

            return true;
        }

    };

    inline std::expected<IniFile, ParseError> parse(std::string& str) {
        auto p = Parser(str);
        p.parse();
        if (p.has_err()) {
            return std::unexpected<ParseError>(p.error());
        }
        return p.file;
    }
}
