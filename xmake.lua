set_project("MCPGuard")
set_version("0.1.0")
set_languages("c++20")

add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = ".", lsp = "clangd"})

add_requires("nlohmann_json")
add_requires("spdlog")
add_requires("fmt")
add_requires("boost", {configs = {asio = true, system = true}})

target("mcpguard")
    set_kind("binary")
    set_rundir(os.projectdir())
    add_files("src/*.cpp")
    add_files("src/**/*.cpp")
    add_includedirs("include")
    add_packages("nlohmann_json", "spdlog", "fmt", "boost")
    if os.isfile("/usr/include/mysql/mysql.h") and os.isfile("/usr/lib/x86_64-linux-gnu/libmysqlclient.so") then
        add_defines("MCPGUARD_WITH_MYSQL")
        add_includedirs("/usr/include/mysql")
        add_linkdirs("/usr/lib/x86_64-linux-gnu")
        add_links("mysqlclient", "zstd", "ssl", "crypto", "resolv", "m")
    end
    if os.isfile("/usr/include/hiredis/hiredis.h") and os.isfile("/usr/lib/x86_64-linux-gnu/libhiredis.so") then
        add_defines("MCPGUARD_WITH_HIREDIS")
        add_includedirs("/usr/include")
        add_linkdirs("/usr/lib/x86_64-linux-gnu")
        add_links("hiredis")
    end
    add_defines('MCPGUARD_VERSION="0.1.0"')
    set_warnings("all")
