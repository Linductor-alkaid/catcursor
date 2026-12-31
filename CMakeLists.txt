cmake_minimum_required(VERSION 3.18)
project(CatCursor VERSION 0.4.2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(EUI_DEPS_MODE bundled CACHE STRING "")
set(EUI_ENABLE_INSTALL OFF CACHE BOOL "")
set(EUI_ENABLE_MODULES OFF CACHE BOOL "")
set(EUI_ENABLE_MARKDOWN OFF CACHE BOOL "")
set(EUI_ENABLE_TRAY OFF CACHE BOOL "")
set(EUI_WINDOW_BACKEND glfw CACHE STRING "")
set(EUI_RENDER_BACKEND opengl CACHE STRING "")
# 开启后清单带上 uiAccess="true"，配合 build.ps1 -UiAccess 的签名与
# Program Files 安装，可把浮层建进 ZBID_UIACCESS band，盖住开始菜单等系统面板。
# 未签名或不在安全目录运行时 Windows 不会授予 UIAccess，程序仍可正常运行并回退。
option(CATCURSOR_UIACCESS "Request the UIAccess token for the desktop overlay" OFF)

# On Linux both executables use the same private engine, including the animation
# controller, audio and rasterizer. Compile its bundled static dependencies as PIC too.
set(engine_type STATIC)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(engine_type SHARED)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    add_compile_options(-ffunction-sections -fdata-sections)
    add_link_options(LINKER:--gc-sections)
endif()

# v0.6.9. Reuse a sibling source checkout only when it matches the pinned release.
set(eui_commit 153c4d4d7ed6d98bbaf905de41cbd3a0a118bb37)
set(EUI_NEO_DIR "" CACHE PATH "Use a local EUI-NEO v0.6.9 source tree")
set(sibling "${CMAKE_CURRENT_SOURCE_DIR}/../EUI-NEO")
if(NOT EUI_NEO_DIR AND EXISTS "${sibling}/.git")
    execute_process(COMMAND git -C "${sibling}" rev-parse HEAD
        OUTPUT_VARIABLE revision OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(revision STREQUAL eui_commit)
        set(EUI_NEO_DIR "${sibling}")
    endif()
endif()
if(EUI_NEO_DIR)
    add_subdirectory("${EUI_NEO_DIR}" eui-neo EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(euineo GIT_REPOSITORY https://github.com/sudoevolve/EUI-NEO.git
        GIT_TAG ${eui_commit} GIT_SUBMODULES "")
    FetchContent_MakeAvailable(euineo)
    set(EUI_NEO_DIR "${euineo_SOURCE_DIR}")
endif()

# Deploy just the two fonts used by the UI, without the Gallery's example assets.
set_property(GLOBAL PROPERTY EUI_NEO_APP_ASSETS_DIR "")
set_property(GLOBAL PROPERTY EUI_NEO_APP_ICON_RESOURCE "")
set(native src/native)

include(FetchContent)
# Kairo v0.7.4. SerialExecutionContext is self-contained. Import just the
# header so the app needs neither a global executor nor GPU backends.
FetchContent_Declare(kairo GIT_REPOSITORY https://github.com/Linductor-alkaid/kairo.git
    GIT_TAG 10e870bcb94b109a1a1f32eab8ef0d3d9f01055b GIT_SUBMODULES "" SOURCE_SUBDIR unused)
FetchContent_MakeAvailable(kairo)
find_package(Threads REQUIRED)
FetchContent_Declare(plutovg GIT_REPOSITORY https://github.com/sammycage/plutovg.git
    GIT_TAG e37550c3e921957a62b369d9315897c5695ab050 SOURCE_SUBDIR unused)
FetchContent_MakeAvailable(plutovg)
set(PLUTOVG_BUILD_EXAMPLES OFF CACHE BOOL "")
set(PLUTOVG_ENABLE_IMAGE_WRITE OFF CACHE BOOL "")
set(PLUTOVG_DISABLE_FONT_FACE_CACHE_LOAD ON CACHE BOOL "")
add_subdirectory("${plutovg_SOURCE_DIR}" "${plutovg_BINARY_DIR}" EXCLUDE_FROM_ALL)
# Dense, overlapping shadow paths exhaust the default 8 KiB cell pool. Give
# the scan converter more stack space to avoid decomposing the same outlines
# again for every narrow band. This changes neither coverage nor precision.
target_compile_definitions(plutovg PRIVATE PVG_FT_MINIMUM_POOL_SIZE=65536)

set(animation_sources ${native}/gait.cpp ${native}/motion.cpp ${native}/controller.cpp
    ${native}/gesture.cpp ${native}/scene.cpp
    ${native}/keyframes.cpp ${native}/clips.cpp
    ${native}/canvas.cpp ${native}/layers.cpp ${native}/effects.cpp ${native}/bubble.cpp
    ${native}/pose.cpp ${native}/samples.cpp ${native}/face.cpp
    ${native}/small_pet.cpp ${native}/dog.cpp ${native}/markings.cpp ${native}/stripes.cpp ${native}/yarn.cpp ${native}/yarn_physics.cpp)
add_library(cat_engine ${engine_type} ${native}/engine.cpp ${native}/render.cpp ${native}/workshop.cpp ${native}/model.cpp ${native}/gltf.cpp
    ${native}/diagnostics.cpp
    ${animation_sources} ${native}/field.cpp ${native}/shadow.cpp ${native}/rim.cpp)
# Match the separate binary64 multiply/add operations in the reference rig.
if(MSVC)
    set_source_files_properties(${animation_sources} PROPERTIES COMPILE_OPTIONS /fp:precise)
else()
    set_source_files_properties(${animation_sources} PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
endif()
target_include_directories(cat_engine PUBLIC ${native} PRIVATE "${kairo_SOURCE_DIR}/include")
target_link_libraries(cat_engine PRIVATE eui::neo plutovg png_static eui_zlib Threads::Threads)
if(engine_type STREQUAL "SHARED")
    # libstdc++ 10 ships <charconv> but lacks floating-point to_chars.
    include(CheckCXXSourceCompiles)
    check_cxx_source_compiles("#include <charconv>
        int main() {
            char buf[64];
            std::to_chars(buf, buf + sizeof(buf), 0.5, std::chars_format::fixed);
        }" CAT_HAS_FLOAT_TO_CHARS)
    if(NOT CAT_HAS_FLOAT_TO_CHARS)
        find_path(DOUBLE_CONVERSION_INCLUDE_DIR double-conversion/double-conversion.h REQUIRED)
        find_library(DOUBLE_CONVERSION_LIBRARY double-conversion REQUIRED)
        target_include_directories(cat_engine PRIVATE "${DOUBLE_CONVERSION_INCLUDE_DIR}")
        target_link_libraries(cat_engine PRIVATE "${DOUBLE_CONVERSION_LIBRARY}")
        target_compile_definitions(cat_engine PRIVATE CAT_USE_DOUBLE_CONVERSION=1)
    endif()
    set_target_properties(cat_engine PROPERTIES OUTPUT_NAME catcursor_engine NO_SONAME ON)
    # Keep bundled third-party symbols private to the engine.
    target_link_options(cat_engine PRIVATE LINKER:--exclude-libs,ALL)
    install(TARGETS cat_engine LIBRARY DESTINATION .)
endif()
if(MSVC)
    target_compile_options(cat_engine PUBLIC /utf-8 /EHsc)
    target_compile_definitions(cat_engine PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
endif()
add_executable(CatCursorStudio ${native}/studio.cpp)
eui_neo_configure_app(CatCursorStudio)
target_link_libraries(CatCursorStudio PRIVATE cat_engine)
if(WIN32)
    # 自己生成清单并作为 RT_MANIFEST 资源嵌入，避免链接器再嵌入一份默认清单。
    file(READ "${native}/CatCursor.manifest.in" cat_manifest)
    if(CATCURSOR_UIACCESS)
        string(REPLACE "@UIACCESS@" "true" cat_manifest "${cat_manifest}")
        set(cat_manifest_file "${CMAKE_CURRENT_BINARY_DIR}/CatCursor.uiaccess.manifest")
    else()
        string(REPLACE "@UIACCESS@" "false" cat_manifest "${cat_manifest}")
        set(cat_manifest_file "${CMAKE_CURRENT_BINARY_DIR}/CatCursor.plain.manifest")
    endif()
    file(WRITE "${cat_manifest_file}" "${cat_manifest}")
    set(icon "${CMAKE_CURRENT_BINARY_DIR}/cat.rc")
    file(WRITE "${icon}" "101 ICON \"${CMAKE_CURRENT_SOURCE_DIR}/src/cat.ico\"\n")
    # 清单文件名随 -UiAccess 切换，保证资源脚本内容变化、rc 会重新编译并嵌入新清单。
    set(overlay "${CMAKE_CURRENT_BINARY_DIR}/overlay.rc")
    file(WRITE "${overlay}"
        "101 ICON \"${CMAKE_CURRENT_SOURCE_DIR}/src/cat.ico\"\n"
        "1 24 \"${cat_manifest_file}\"\n")
    # Studio 不需要 UIAccess，只带图标；清单只嵌入桌面浮层进程。
    target_sources(CatCursorStudio PRIVATE "${icon}")
    set(tray_sources ${native}/win_tray.cpp ${native}/tray.rc)
    add_executable(CatCursor WIN32 ${native}/main.cpp ${native}/windows.cpp ${tray_sources} "${overlay}")
    target_link_options(CatCursor PRIVATE /MANIFEST:NO)
    target_link_libraries(CatCursor PRIVATE cat_engine user32 gdi32 gdiplus shlwapi shell32 ole32 uuid wtsapi32 dwmapi shcore comctl32)
    add_executable(tray_test tests/tray.cpp ${tray_sources})
    target_link_libraries(tray_test PRIVATE cat_engine gdiplus shlwapi dwmapi shcore)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LINUX_DESKTOP REQUIRED IMPORTED_TARGET gtk+-3.0 ayatana-appindicator3-0.1
        xi xfixes x11 libpulse-mainloop-glib)
    add_executable(CatCursor src/linux/main.cpp src/linux/desktop.cpp src/linux/volume.cpp)
    target_link_libraries(CatCursor PRIVATE cat_engine PkgConfig::LINUX_DESKTOP Threads::Threads)
    set_target_properties(CatCursor PROPERTIES OUTPUT_NAME catcursor)
    set_target_properties(CatCursor CatCursorStudio PROPERTIES INSTALL_RPATH "$ORIGIN")
endif()

enable_testing()
add_test(NAME native_only COMMAND "${CMAKE_COMMAND}"
    "-Ddesktop=$<TARGET_FILE:CatCursor>" "-Dstudio=$<TARGET_FILE:CatCursorStudio>"
    "-Dengine=$<TARGET_FILE:cat_engine>" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/native-only.cmake")
if(WIN32)
    add_test(NAME tray COMMAND tray_test)
    set_tests_properties(tray PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(cat_replay EXCLUDE_FROM_ALL tests/replay.cpp)
    target_link_libraries(cat_replay PRIVATE cat_engine)
endif()
add_executable(motion_test tests/motion.cpp)
target_link_libraries(motion_test PRIVATE cat_engine)
add_test(NAME motion COMMAND motion_test)
add_executable(audio_test tests/audio.cpp)
target_include_directories(audio_test PRIVATE "${kairo_SOURCE_DIR}/include")
target_link_libraries(audio_test PRIVATE cat_engine Threads::Threads)
add_test(NAME audio COMMAND audio_test)
set_tests_properties(audio PROPERTIES TIMEOUT 10 ENVIRONMENT
    "XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/audio-test;LOCALAPPDATA=${CMAKE_CURRENT_BINARY_DIR}/audio-test")
add_executable(workshop_test tests/workshop.cpp)
target_link_libraries(workshop_test PRIVATE cat_engine)
add_test(NAME workshop COMMAND workshop_test)
set_tests_properties(workshop PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(cat_test tests/native.cpp)
target_link_libraries(cat_test PRIVATE cat_engine)
add_test(NAME engine COMMAND cat_test)
set_tests_properties(engine PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/dist")
install(TARGETS CatCursor CatCursorStudio RUNTIME DESTINATION .)
install(FILES LICENSE packaging/README.md DESTINATION .)
install(FILES docs/workshop.md docs/workshop.schema.json DESTINATION docs)
install(FILES "${EUI_NEO_DIR}/LICENSE" DESTINATION . RENAME EUI-NEO-LICENSE.txt)
install(FILES "${plutovg_SOURCE_DIR}/LICENSE" DESTINATION . RENAME PlutoVG-LICENSE.txt)
install(FILES "${kairo_SOURCE_DIR}/LICENSE" DESTINATION . RENAME Kairo-LICENSE.txt)
install(FILES "${EUI_NEO_DIR}/assets/JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf"
    "${EUI_NEO_DIR}/assets/Font Awesome 7 Free-Solid-900.otf" DESTINATION assets)
install(DIRECTORY assets/ DESTINATION assets FILES_MATCHING PATTERN "*.png" PATTERN "*.mp3" PATTERN "manifest.json" PATTERN "*.glb")
