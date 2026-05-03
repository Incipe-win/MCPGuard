set_project("MCPGuard")
set_version("0.1.0")
set_languages("c++20")

add_rules("mode.debug", "mode.release")

add_requires("nlohmann_json")
add_requires("spdlog")
add_requires("fmt")

target("mcpguard")
    set_kind("binary")
    add_files("src/*.cpp")
    add_files("src/**/*.cpp")
    add_includedirs("include")
    add_packages("nlohmann_json", "spdlog", "fmt")
    add_defines('MCPGUARD_VERSION="0.1.0"')
    set_warnings("all")
