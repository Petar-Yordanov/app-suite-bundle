set_project("SSDHealth")
set_version("0.10.0")
set_languages("c++20")
set_policy("package.requires_lock", true)
add_rules("mode.debug", "mode.release")

if is_plat("windows") then
    add_defines("NOMINMAX", "WIN32_LEAN_AND_MEAN")
end

add_requires("qt6quick 6.9.1")
add_requires("sqlite3 3.53.0+400", {configs = {shared = false}})

target("SSDHealthCore")
    set_kind("static")
    add_files("src/core/*.cpp")
    add_packages("sqlite3")
    add_headerfiles("src/core/*.hpp")
    add_includedirs("src/core", {public = true})
    if is_plat("windows") then
        add_files("src/platform/windows/*.cpp")
        add_syslinks("setupapi", "kernel32", "psapi", "advapi32")
    elseif is_plat("macosx") then
        add_files("src/platform/macos/*.cpp")
        add_frameworks("IOKit", "CoreFoundation", "DiskArbitration")
    else
        add_files("src/platform/linux/*.cpp")
    end

target("SSDHealth")
    add_rules("qt.quickapp")
    add_frameworks("QtWidgets")
    add_deps("SSDHealthCore")
    add_packages("qt6quick", "sqlite3")
    add_files("src/app/*.cpp")
    -- MOC explicitly consumes Q_OBJECT headers, not just add_headerfiles
    add_files("src/app/controller.hpp")
    add_files("src/app/desktop_integration.hpp")
    add_headerfiles("src/app/*.hpp")
    add_files("src/qml/qml.qrc")
    -- Shared Findex-style theme and controls (repository-level SharedUI/).
    add_files("../SharedUI/SharedUI.qrc")
    add_includedirs("src/app", "src/core")
    if is_plat("windows") then
        add_syslinks("ole32", "shell32", "user32")
    end

target("ssdhealth_tests")
    set_kind("binary")
    add_deps("SSDHealthCore")
    add_packages("sqlite3")
    add_files("tests/unit/*.cpp")
    add_includedirs("src/core")
    -- Fixtures are loaded relative to the project root (tests/fixtures).
    set_rundir("$(projectdir)")
    if is_plat("linux") then
        add_includedirs("src/platform/linux")
    end

-- Independent read-only diagnostics binary: no Qt/QML runtime needed.
target("ssdhealth_probe")
    set_kind("binary")
    add_deps("SSDHealthCore")
    add_packages("sqlite3")
    add_files("src/cli/probe.cpp")
    add_includedirs("src/core")

-- Independent tracing diagnostics: no core, Qt runtime or SQLite.
if is_plat("windows") then
    target("ssdhealth_trace")
        set_kind("binary")
        add_files("src/cli/trace_windows.cpp")
        add_includedirs("src/core")
        add_syslinks("tdh", "advapi32")
elseif is_plat("linux") then
    target("ssdhealth_trace")
        set_kind("binary")
        add_files("src/cli/trace_linux.cpp")
        add_includedirs("src/core")
end
