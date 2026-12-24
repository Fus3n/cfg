add_rules("mode.debug", "mode.release")
set_languages("c++23")
set_warnings("all", "error")

add_rules("plugin.compile_commands.autoupdate")

target("file_parsers")
    set_kind("binary")
    add_files("src/*.cpp")
    add_includedirs("src/", { public = true })
    set_policy("build.ccache", true)
    add_defines("NOMINMAX", "UNICODE")
