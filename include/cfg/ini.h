// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Fusen
/**
 * @file ini.h
 * @brief INI file parsing, manipulation, and serialization.
 * @version 0.1.0
 *
 * Provides functionality for parsing INI documents, accessing and
 * modifying entries, and serializing them back into INI format.
 */
#pragma once

#include <ranges>
#include <algorithm>
#include <string>
#include <string_view>
#include <type_traits>
#include <charconv>
#include <unordered_map>
#include <expected>
#include <cctype>
#include <format>

namespace cfg::ini {

    struct ParseError {
        size_t line;
        size_t col;
        std::string msg;
    };

    struct ValueError {
        std::string msg;
    };

    struct Section {
        std::unordered_map<std::string, std::string> entries;
    };

    struct IniFile {
        std::unordered_map<std::string, Section> sections;
        std::unordered_map<std::string, std::string> global_entries;

        enum class SetResult {
            Inserted,
            Updated,
        };

        /// @brief Retrieves an entry from the global scope.
        ///
        /// @tparam T The type to convert the value into. Defaults to std::string.
        ///            Supports strings, booleans, integral types, and floating-point types.
        /// @param key The key of the entry to retrieve.
        /// @return The converted value, or a ValueError if the key is not found
        ///         or the conversion fails.
        template <typename T = std::string>
        std::expected<T, ValueError> get_entry(const std::string& key) const {
            auto s = global_entries.find(key);
            if (s == global_entries.end())
                return std::unexpected<ValueError>{std::format("INI file: Unable to find value of key '{}'", key)};
            return to_value<T>(s->second, key);
        }

        /// @brief Retrieves an entry from the global scope.
        ///
        /// @tparam T The type to convert the value into. Defaults to std::string.
        ///            Supports strings, booleans, integral types, and floating-point types.
        /// @param sect The name of the section.
        /// @param key The key of the entry to retrieve.
        /// @return The converted value, or a ValueError if the key is not found
        ///         or the conversion fails.
        template <typename T = std::string>
        std::expected<T, ValueError> get_entry(const std::string& sect, const std::string& key) const {
             auto s = sections.find(sect);
            if (s == sections.end())
                return std::unexpected<ValueError>{std::format("INI file: Unable to find section '{}'", sect)};

            auto e = s->second.entries.find(key);
            if (e == s->second.entries.end())
                 return std::unexpected<ValueError>{std::format("INI file: Unable to find value of key '{}'", key)};

            return to_value<T>(e->second, key, sect);
        }

        /// @brief Inserts or updates an entry in a specific section.
        ///
        /// @param sect The name of the section to modify.
        /// @param key The key of the entry.
        /// @param value The value to insert or assign.
        ///
        /// @return SetResult::Inserted if a new entry was created,
        ///         SetResult::Updated if an existing entry was modified,
        SetResult set_entry(const std::string& sect, std::string key, std::string value) {
            auto [it, _] = sections.try_emplace(sect);

            auto [__, inserted] = it->second.entries.insert_or_assign( 
                std::move(key),
                std::move(value)
            );
            
            return inserted ? SetResult::Inserted: SetResult::Updated;
        }

        /// @brief Inserts or updates an entry in the global scope.
        ///
        /// @param key The key of the entry.
        /// @param value The value to insert or assign.
        ///
        /// @return SetResult::Inserted if a new entry was created,
        ///         or SetResult::Updated if an existing entry was modified.
        SetResult set_entry(std::string key, std::string value) {
            auto [it, inserted] = global_entries.insert_or_assign(
                std::move(key), std::move(value)
            );
        
            return inserted ? SetResult::Inserted : SetResult::Updated;
        }

        /// @brief Converts the IniFile into INI-formatted text.
        ///
        /// @param section_gap Number of additional newline characters between
        ///                    global entries and sections, and between sections.
        ///                    Defaults to 1.
        ///
        /// @return A string containing the serialized INI document.
        ///
        /// @note Section and entry ordering is unspecified.
        std::string serialize(const size_t section_gap = 1) const {
            std::string output;
            
            for (const auto& [key, val] : global_entries) {
                output.append(key)  
                        .append(" = ")
                        .append(val)
                        .push_back('\n');
            }

            if (!global_entries.empty() && !sections.empty())
                output.append(section_gap, '\n');
            
            bool first = true;
            for (const auto& [name, section] : sections) {
                if (!first)
                    output.append(section_gap, '\n');
            
                first = false;
            
                output.push_back('[');
                output.append(name).append("]\n");
            
                for (const auto& [key, val] : section.entries) {
                    output.append(key)
                          .append(" = ")
                          .append(val)
                          .push_back('\n');
                }
            }
            
            return output;
        }

    private:
        template <typename T = std::string>
        std::expected<T, ValueError> to_value(const std::string& val, const std::string& key = "", const std::string& sect = "") const {
            if constexpr (std::is_same_v<T, std::string>) {
                return val;
            }
            
            else if constexpr (std::is_same_v<T, bool>) {
                const auto eq_ignore_case = [](std::string_view a, std::string_view b) {
                    const auto lower = [](unsigned char c) {
                        return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
                    };
                    return std::ranges::equal(a, b, [lower](char ca, char cb) {
                        return lower(static_cast<unsigned char>(ca)) ==
                                lower(static_cast<unsigned char>(cb));
                    });
                };

                if (eq_ignore_case(val, "true") || eq_ignore_case(val, "1") || eq_ignore_case(val, "on")) return true;
                if (eq_ignore_case(val, "false") || eq_ignore_case(val, "0") || eq_ignore_case(val, "off")) return false;
                
                return std::unexpected<ValueError>{std::format("INI file: could not convert value of '{}' to bool", key)};
            } 
            else if constexpr (std::is_integral_v<T>) {
                T value{};

                auto [ptr, ec] =  std::from_chars(
                    val.data(), val.data() + val.size(), value
                );

                if (ec != std::errc{} || ptr != val.data() + val.size())
                    return std::unexpected<ValueError>{std::format("INI file: could not convert value of '{}' to integer", key)};

                return value;
            }
            else if constexpr (std::is_floating_point_v<T>) {
                T value{};

                auto [ptr, ec] = std::from_chars(
                    val.data(), val.data() + val.size(),
                    value, std::chars_format::general
                );

                if (ec != std::errc{} || ptr != val.data() + val.size())
                    return std::unexpected<ValueError>{std::format("INI file: could not convert value of '{}' to float", key)};

                return value;
            } 
            else {
                return std::unexpected<ValueError>{std::format("INI file: invalid INI value type for {}:{}", sect, key)};
            }
        }
    };

    class Parser {
    public:
        IniFile file{};

        Parser(std::string_view view): src(view) {}

        bool has_err() const { return has_errors; }
        ParseError error() const { return pe; }
        std::string_view source() const { return src; }
        
        void parse() {
            advance();

            while (curr_char != '\0') {
                while (std::isspace(static_cast<unsigned char>(curr_char))) {
                    advance();
                }

                if (curr_char == '\0') break;
                if (curr_char == ';' || curr_char == '#') {
                    while (curr_char != '\n' && curr_char != '\r' && curr_char != '\0') {
                        advance();
                    }
                    continue;
                }

                if (curr_char == '[') {
                    if (!parse_section())
                        return;
                    continue;
                }

                if (!parse_entry())
                    return;
            }
        }

    private:
        void advance() {
            if (curr_idx >= src.size()) {
                curr_char = '\0';
                return;
            }
        
            curr_char = src[curr_idx];
            if (curr_char == '\n') {
                line++;
                col = 0;
            } else {
                col++;
            }
            curr_idx++;
        }
        
        void set_error(size_t line, size_t col, std::string msg) {
            has_errors = true;
            pe.col = col;
            pe.line = line;
            pe.msg = msg;
        }
        
        bool parse_section() {
            advance();

            std::string name;

            auto start_line = line;
            auto start_col = col;

            while (curr_char != ']' && curr_char != '\0') {
                name += curr_char;
                advance();
            }

            if (curr_char != ']') {
                set_error(start_line, start_col,std::format("INI file: Unclosed [ at section name {}:{}", start_line, start_col));
                return false;
            }
            advance();

            auto [it, inserted] = file.sections.try_emplace(std::move(name));
            curr_section = &it->second;
            return true;
        }

        bool parse_entry() {
            std::string key;

            auto start_line = line;
            auto start_col = col;

            while (curr_char != '=' && curr_char != '\n' && curr_char != '\0' &&
                   !std::isspace(static_cast<unsigned char>(curr_char))) {
                key += curr_char;
                advance();
            }

            while (curr_char == ' ' || curr_char == '\t') {
                advance();
            }

            if (curr_char != '=') {
                set_error(start_line, start_col,
                    std::format("INI file: Expected '=' after key at {}:{}", start_line, start_col));
                return false;
            }
            advance();
            
            while (curr_char == ' ' || curr_char == '\t') {
                advance();
            }

            std::string value;

            start_line = line;
            start_col = col;

            size_t valid_len = 0;
            while (curr_char != '\n' && curr_char != '\r' && curr_char != '\0') {
                value += curr_char;
                if (!std::isspace(static_cast<unsigned char>(curr_char))) {
                    valid_len = value.size();
                }
                advance();
            }
            value.resize(valid_len);

            auto& entries = !curr_section
                ? file.global_entries
                : curr_section->entries;
            
            auto [it, inserted] = entries.try_emplace(
                std::move(key),
                std::move(value)
            );
            
            if (!inserted) {
                set_error(start_line, start_col,
                    std::format("INI file: Duplicate key '{}' at {}:{}", it->first, start_line, start_col));
                return false;
            }
            
            return true;
        }

        size_t col = 0;
        size_t line = 1;

        std::string_view src;
        char curr_char = '\0';
        size_t curr_idx = 0;
        bool has_errors = false;

        Section* curr_section = nullptr;

        ParseError pe{};
    };

    /// Parses an INI document.
    ///
    /// @param src The INI document's contents.
    /// @return The parsed IniFile, or a ParseError if parsing fails.
    inline std::expected<IniFile, ParseError> parse(std::string_view src) {
        auto p = Parser(src);
        p.parse();
        if (p.has_err()) {
            return std::unexpected<ParseError>(p.error());
        }
        return std::move(p.file);
    }
}
