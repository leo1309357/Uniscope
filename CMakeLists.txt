cmake_minimum_required(VERSION 3.15)

# Uniscope-2D.
#
# This directory holds the whole engine: the graphics and platform layers, the
# script runtimes that used to be the cdlg and pv libraries, the UI widget
# framework that used to be complexui, and the facade that drives them.
#
# Two targets come out of it, and the second links the first:
#
#   uniscope-2d  the engine proper - gfx, platform, pal, render, lighting,
#                animation, physics, the .cdlg and .pv runtimes and
#                the engine facade
#   complexui    the widget framework, built against the engine alone: its
#                screens speak engine types and host contracts (ICxSettings,
#                ICxSaveRepository), never the host's own types
#
# Uniscope::Uniscope2D is an alias of uniscope-2d; the former cdlg and pv
# libraries are part of the same engine target now.
#
# The engine builds both as a subdirectory of a host project (the parent
# provides third-party targets if it wants to) and standalone (this file
# resolves them itself). It has no knowledge of any particular host game.

project(uniscope-2d
    VERSION 0.1.1
    DESCRIPTION "Uniscope 2D engine: renderer, platform layer, script driving and UI"
    LANGUAGES C CXX)

find_package(Threads REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Sources carry UTF-8 string literals (language native names, CJK sample
# text). Without /utf-8, MSVC decodes them in the system codepage: on a
# non-UTF-8 locale (cp936 and friends) a multibyte tail byte swallows the
# closing quote and the build dies with C2001/C2143 in Localization.cpp.
if(MSVC)
    add_compile_options(/utf-8)
endif()

################################################################################
# THIRD-PARTY DEPENDENCIES
################################################################################
# When built as a subdirectory of a host project, the parent may already
# define glad, glfw and stb_image; a standalone engine build resolves them
# here. Local 3rdParty copies win (engine-local first, then the repo-level
# one), otherwise find_package.

set(UNISCOPE2D_3RDPARTY "")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/3rdParty")
    set(UNISCOPE2D_3RDPARTY "${CMAKE_CURRENT_SOURCE_DIR}/3rdParty")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdParty")
    get_filename_component(UNISCOPE2D_3RDPARTY
        "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdParty" ABSOLUTE)
endif()

if(NOT TARGET glad)
    if(UNISCOPE2D_3RDPARTY AND EXISTS "${UNISCOPE2D_3RDPARTY}/GLAD/src/glad.c")
        add_library(glad STATIC "${UNISCOPE2D_3RDPARTY}/GLAD/src/glad.c")
        target_include_directories(glad PUBLIC "${UNISCOPE2D_3RDPARTY}/GLAD/include")
        if(MSVC)
            target_compile_options(glad PRIVATE /W0)
        endif()
    else()
        find_package(glad CONFIG REQUIRED)
    endif()
endif()

if(NOT TARGET stb_image)
    if(UNISCOPE2D_3RDPARTY AND EXISTS "${UNISCOPE2D_3RDPARTY}/stb/include/stb/stb_image.h")
        set(_uniscope_stb_impl "")
        if(EXISTS "${UNISCOPE2D_3RDPARTY}/stb/include/stb/stb_image.c")
            set(_uniscope_stb_impl "${UNISCOPE2D_3RDPARTY}/stb/include/stb/stb_image.c")
        elseif(EXISTS "${UNISCOPE2D_3RDPARTY}/stb/stb_image.c")
            set(_uniscope_stb_impl "${UNISCOPE2D_3RDPARTY}/stb/stb_image.c")
        else()
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/stb_image_impl.c"
                "#define STB_IMAGE_IMPLEMENTATION\n#include \"stb_image.h\"\n")
            set(_uniscope_stb_impl "${CMAKE_CURRENT_BINARY_DIR}/stb_image_impl.c")
        endif()
        add_library(stb_image STATIC ${_uniscope_stb_impl})
        target_include_directories(stb_image PUBLIC
            "${UNISCOPE2D_3RDPARTY}/stb/include"
            "${UNISCOPE2D_3RDPARTY}/stb/include/stb")
        # The shipped stb_image.c defines the implementation macro itself;
        # only the generated wrapper needs it injected.
        if(_uniscope_stb_impl STREQUAL "${CMAKE_CURRENT_BINARY_DIR}/stb_image_impl.c")
            target_compile_definitions(stb_image PRIVATE STB_IMAGE_IMPLEMENTATION)
        endif()
        if(MSVC)
            target_compile_options(stb_image PRIVATE /W0)
        endif()
    else()
        find_package(stb_image CONFIG REQUIRED)
    endif()
endif()

if(NOT ANDROID AND NOT TARGET glfw)
    if(UNISCOPE2D_3RDPARTY AND EXISTS "${UNISCOPE2D_3RDPARTY}/glfw-3.4/CMakeLists.txt")
        set(GLFW_BUILD_DOCS OFF CACHE INTERNAL "")
        set(GLFW_BUILD_TESTS OFF CACHE INTERNAL "")
        set(GLFW_BUILD_EXAMPLES OFF CACHE INTERNAL "")
        set(GLFW_INSTALL OFF CACHE INTERNAL "")
        if(MSVC)
            set(GLFW_USE_MSVC_RUNTIME_LIBRARY_DLL ON CACHE INTERNAL "")
        endif()
        add_subdirectory("${UNISCOPE2D_3RDPARTY}/glfw-3.4" "${CMAKE_CURRENT_BINARY_DIR}/glfw")
    else()
        find_package(glfw3 CONFIG REQUIRED)
    endif()
endif()

################################################################################
# OPTIONAL FFMPEG BACKEND (VIDEO)
################################################################################
# VideoPlayer decodes through FFmpeg shared libraries (LGPL, dynamically linked
# only; see 3rdParty/ffmpeg/README.md). When the prebuilt libraries are missing
# or UNISCOPE2D_ENABLE_VIDEO is OFF, VideoPlayer.cpp compiles as a stub that
# reports video support as unavailable, so the rest of the engine is unchanged.

option(UNISCOPE2D_ENABLE_VIDEO "Build the FFmpeg-backed video module" ON)
set(UNISCOPE2D_FFMPEG_ROOT "${UNISCOPE2D_3RDPARTY}/ffmpeg" CACHE PATH
    "FFmpeg directory containing include/ and per-platform library folders")

set(UNISCOPE2D_FFMPEG_FOUND FALSE)
set(UNISCOPE2D_FFMPEG_INCLUDE_DIR "${UNISCOPE2D_FFMPEG_ROOT}/include")
set(UNISCOPE2D_FFMPEG_RUNTIME_DLLS "")
set(UNISCOPE2D_FFMPEG_RUNTIME_LIBS "")

if(UNISCOPE2D_ENABLE_VIDEO)
    set(_uniscope_ffmpeg_libs avformat avcodec swscale swresample avutil)
    set(_uniscope_ffmpeg_ok TRUE)
    if(NOT EXISTS "${UNISCOPE2D_FFMPEG_INCLUDE_DIR}/libavcodec/avcodec.h")
        set(_uniscope_ffmpeg_ok FALSE)
    endif()

    if(_uniscope_ffmpeg_ok AND WIN32 AND NOT ANDROID)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(_uniscope_ffmpeg_platform "windows/x64")
        else()
            set(_uniscope_ffmpeg_platform "windows/x86")
        endif()
        set(_uniscope_ffmpeg_lib_dir "${UNISCOPE2D_FFMPEG_ROOT}/${_uniscope_ffmpeg_platform}/lib")
        set(_uniscope_ffmpeg_bin_dir "${UNISCOPE2D_FFMPEG_ROOT}/${_uniscope_ffmpeg_platform}/bin")
        set(_uniscope_ffmpeg_dll_avformat "avformat-62.dll")
        set(_uniscope_ffmpeg_dll_avcodec "avcodec-62.dll")
        set(_uniscope_ffmpeg_dll_swscale "swscale-9.dll")
        set(_uniscope_ffmpeg_dll_swresample "swresample-6.dll")
        set(_uniscope_ffmpeg_dll_avutil "avutil-60.dll")
        foreach(_lib IN LISTS _uniscope_ffmpeg_libs)
            if(MSVC)
                set(_implib "${_uniscope_ffmpeg_lib_dir}/${_lib}.lib")
            else()
                set(_implib "${_uniscope_ffmpeg_lib_dir}/lib${_lib}.dll.a")
            endif()
            if(NOT EXISTS "${_implib}"
               OR NOT EXISTS "${_uniscope_ffmpeg_bin_dir}/${_uniscope_ffmpeg_dll_${_lib}}")
                set(_uniscope_ffmpeg_ok FALSE)
            endif()
        endforeach()
        if(_uniscope_ffmpeg_ok)
            foreach(_lib IN LISTS _uniscope_ffmpeg_libs)
                list(APPEND UNISCOPE2D_FFMPEG_RUNTIME_DLLS
                    "${_uniscope_ffmpeg_bin_dir}/${_uniscope_ffmpeg_dll_${_lib}}")
            endforeach()
        endif()
    elseif(_uniscope_ffmpeg_ok AND ANDROID)
        set(_uniscope_ffmpeg_platform "android/${ANDROID_ABI}")
        set(_uniscope_ffmpeg_lib_dir "${UNISCOPE2D_FFMPEG_ROOT}/${_uniscope_ffmpeg_platform}")
        foreach(_lib IN LISTS _uniscope_ffmpeg_libs)
            if(NOT EXISTS "${_uniscope_ffmpeg_lib_dir}/lib${_lib}.so")
                set(_uniscope_ffmpeg_ok FALSE)
            endif()
        endforeach()
        if(_uniscope_ffmpeg_ok)
            foreach(_lib IN LISTS _uniscope_ffmpeg_libs)
                list(APPEND UNISCOPE2D_FFMPEG_RUNTIME_LIBS
                    "${_uniscope_ffmpeg_lib_dir}/lib${_lib}.so")
            endforeach()
            if(EXISTS "${_uniscope_ffmpeg_lib_dir}/libc++_shared.so")
                list(APPEND UNISCOPE2D_FFMPEG_RUNTIME_LIBS
                    "${_uniscope_ffmpeg_lib_dir}/libc++_shared.so")
            endif()
        endif()
    else()
        set(_uniscope_ffmpeg_ok FALSE)
    endif()

    if(_uniscope_ffmpeg_ok)
        set(UNISCOPE2D_FFMPEG_FOUND TRUE)
        foreach(_lib IN LISTS _uniscope_ffmpeg_libs)
            add_library(uniscope_ffmpeg_${_lib} SHARED IMPORTED)
            if(ANDROID)
                set_target_properties(uniscope_ffmpeg_${_lib} PROPERTIES
                    IMPORTED_LOCATION "${_uniscope_ffmpeg_lib_dir}/lib${_lib}.so"
                    INTERFACE_INCLUDE_DIRECTORIES "${UNISCOPE2D_FFMPEG_INCLUDE_DIR}")
            else()
                if(MSVC)
                    set(_implib "${_uniscope_ffmpeg_lib_dir}/${_lib}.lib")
                else()
                    set(_implib "${_uniscope_ffmpeg_lib_dir}/lib${_lib}.dll.a")
                endif()
                set_target_properties(uniscope_ffmpeg_${_lib} PROPERTIES
                    IMPORTED_LOCATION "${_uniscope_ffmpeg_bin_dir}/${_uniscope_ffmpeg_dll_${_lib}}"
                    IMPORTED_IMPLIB "${_implib}"
                    INTERFACE_INCLUDE_DIRECTORIES "${UNISCOPE2D_FFMPEG_INCLUDE_DIR}")
            endif()
        endforeach()
    endif()
endif()

################################################################################
# SOURCES
################################################################################

set(UNISCOPE2D_GFX_SOURCES
    src/gfx/Renderer2D.cpp
    src/gfx/ShaderProgram.cpp
    src/gfx/ShaderLibrary.cpp
    src/gfx/Texture2D.cpp
    src/gfx/Texture2DArray.cpp
    src/gfx/SdfFont.cpp
    src/gfx/FontAssets.cpp
    src/gfx/FontRegistry.cpp
    src/gfx/FontPlatformPaths.cpp
    src/gfx/Context2D.cpp
    src/gfx/GlCompat.cpp
    src/gfx/GpuTimerQuery.cpp
    src/gfx/AndroidAssetReader.cpp
)

set(UNISCOPE2D_CORE_SOURCES
    src/core/AssetPaths.cpp
    src/platform/GlSurface.cpp
    src/pal/PlatformFactory.cpp
    src/pal/common/StdClock.cpp
    src/pal/common/StdLogSink.cpp
    src/pal/common/FileSystemAssetSource.cpp
    src/pal/common/StdPathProvider.cpp
    src/Device.cpp
    src/render/RenderTarget.cpp
    src/render/RenderPass.cpp
    src/lighting/ShadowCaster.cpp
    src/animation/Skeleton.cpp
    src/animation/AnimationClip.cpp
    src/animation/AnimationPlayer.cpp
    src/animation/Material2D.cpp
    src/animation/Rig2D.cpp
    src/animation/RigProportions2D.cpp
    src/animation/RigSkeletonBuilder2D.cpp
    src/animation/RigGeometry2D.cpp
    src/animation/RigOverlay2D.cpp
    src/animation/RigClipSet2D.cpp
    src/animation/HumanoidCollapse2D.cpp
    src/animation/RigAtlas2D.cpp
    src/animation/RigAttachment2D.cpp
    src/animation/SecondaryChain2D.cpp
    src/animation/Timeline.cpp
    src/VisualFeatureRegistry.cpp
)

if(ANDROID)
    list(APPEND UNISCOPE2D_CORE_SOURCES src/pal/android/AndroidPlatform.cpp)
else()
    list(APPEND UNISCOPE2D_CORE_SOURCES src/pal/glfw/GlfwPlatform.cpp)
endif()

# The script runtimes the engine drives. They were separate libraries; they are
# part of the engine now, so a host no longer has to find and link two more
# things to run a cutscene.
set(UNISCOPE2D_SCRIPT_SOURCES
    src/cdlg/Database.cpp
    src/cdlg/Localization.cpp
    src/cdlg/Parser.cpp
    src/cdlg/Session.cpp
    src/pv/Database.cpp
    src/pv/Parser.cpp
    src/pv/Session.cpp
)

# The facade: what owns the platform, the device and the scripts, and hands the
# host one frame.
set(UNISCOPE2D_ENGINE_SOURCES
    src/engine/Engine.cpp
    src/engine/Localization.cpp
    src/engine/Scripting.cpp
    src/engine/UiStack.cpp
)

# Video playback. The file always compiles; UNISCOPE2D_HAS_VIDEO selects the
# FFmpeg backend or the stub that reports video as unavailable.
set(UNISCOPE2D_VIDEO_SOURCES
    src/video/VideoPlayer.cpp
)

################################################################################
# ENGINE TARGET
################################################################################

add_library(uniscope-2d STATIC
    ${UNISCOPE2D_GFX_SOURCES}
    ${UNISCOPE2D_CORE_SOURCES}
    ${UNISCOPE2D_SCRIPT_SOURCES}
    ${UNISCOPE2D_ENGINE_SOURCES}
    ${UNISCOPE2D_VIDEO_SOURCES}
)

add_library(Uniscope::Uniscope2D ALIAS uniscope-2d)

add_library(uniscope-2d-physics STATIC
    src/physics/Collision.cpp
    src/physics/PhysicalObject.cpp
    src/physics/PhysicsWorld.cpp
)
target_include_directories(uniscope-2d-physics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(uniscope-2d PUBLIC uniscope-2d-physics)

target_include_directories(uniscope-2d
    PUBLIC
        # uniscope/..., and the cdlg/ and pv/ namespaces of the runtimes that
        # moved in here.
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform
        ${CMAKE_CURRENT_SOURCE_DIR}/src/render
        ${CMAKE_CURRENT_SOURCE_DIR}/src/lighting
        ${CMAKE_CURRENT_SOURCE_DIR}/src/animation
        ${CMAKE_CURRENT_SOURCE_DIR}/src/cdlg
        ${CMAKE_CURRENT_SOURCE_DIR}/src/pv
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(uniscope-2d
    PUBLIC glad
    PRIVATE stb_image Threads::Threads
)

if(UNISCOPE2D_FFMPEG_FOUND)
    target_link_libraries(uniscope-2d PRIVATE
        uniscope_ffmpeg_avformat
        uniscope_ffmpeg_avcodec
        uniscope_ffmpeg_swscale
        uniscope_ffmpeg_swresample
        uniscope_ffmpeg_avutil
    )
    target_compile_definitions(uniscope-2d PUBLIC UNISCOPE2D_HAS_VIDEO=1)
    if(ANDROID)
        # Android packaging picks native libraries up next to the built engine
        # library; copying them here keeps the FFmpeg .so files (and the shared
        # libc++ runtime they need) in the APK's lib/<abi>/ folder.
        add_custom_command(TARGET uniscope-2d POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${UNISCOPE2D_FFMPEG_RUNTIME_LIBS}
                "$<TARGET_FILE_DIR:uniscope-2d>"
            COMMENT "Copying FFmpeg shared libraries for Android"
        )
    endif()
else()
    message(STATUS "Uniscope-2D: video support disabled (FFmpeg shared libraries not found or UNISCOPE2D_ENABLE_VIDEO=OFF)")
endif()

if(UNISCOPE2D_3RDPARTY AND EXISTS "${UNISCOPE2D_3RDPARTY}/stb/include")
    target_include_directories(uniscope-2d
        PRIVATE
            ${UNISCOPE2D_3RDPARTY}/stb/include
            ${UNISCOPE2D_3RDPARTY}/stb/include/stb
    )
endif()

# The host project supplies its resource namespace through the
# UNISCOPE2D_ASSET_NAMESPACE CMake variable. The font manifest writes its
# pack-relative font paths as resources/assets/@asset_namespace@/fonts/...,
# and FontAssets.cpp expands that placeholder with this macro, so the
# configured spelling has to reach it. Standalone builds use a generic
# namespace; the engine itself carries no host game's name.
if(NOT DEFINED UNISCOPE2D_ASSET_NAMESPACE OR UNISCOPE2D_ASSET_NAMESPACE STREQUAL "")
    set(UNISCOPE2D_ASSET_NAMESPACE "uniscope")
endif()
target_compile_definitions(uniscope-2d PRIVATE
    UNISCOPE2D_ASSET_NAMESPACE="${UNISCOPE2D_ASSET_NAMESPACE}")

if(ANDROID)
    # android_native_app_glue.h (android_app lifecycle struct) lives in the
    # NDK's native_app_glue sources; the glue .c is compiled into the app's
    # shared library, so the engine only needs the header here.
    target_include_directories(uniscope-2d PRIVATE
        ${CMAKE_ANDROID_NDK}/sources/android/native_app_glue
    )
    target_link_libraries(uniscope-2d PUBLIC EGL GLESv3 android log)
elseif(TARGET glfw)
    target_link_libraries(uniscope-2d PUBLIC glfw)
endif()

################################################################################
# COMPLEXUI
################################################################################

# The widget framework is its own archive, but it is compiled against the
# engine alone: its context speaks engine input, renderer and host contracts
# (ICxSettings, ICxSaveRepository, the localization hook), never the host's
# own types. It links the engine; the engine never links it back, which is
# what keeps the engine usable without a widget tree.
file(GLOB_RECURSE COMPLEXUI_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/complexui/*.cpp"
)

add_library(complexui STATIC ${COMPLEXUI_SOURCES})
add_library(Uniscope::ComplexUI ALIAS complexui)

target_include_directories(complexui
    PUBLIC
        # complexui/... resolves here.
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

target_link_libraries(complexui PUBLIC uniscope-2d)

################################################################################
# TOOLS
################################################################################

option(CDLG_BUILD_TOOLS "Build the CDLG command-line tools" ON)
option(PV_BUILD_TOOLS "Build the PV command-line tools" ON)

if(CDLG_BUILD_TOOLS)
    add_executable(cdlg-cli tools/cdlg_cli.cpp)
    target_link_libraries(cdlg-cli PRIVATE uniscope-2d)
endif()

if(PV_BUILD_TOOLS)
    add_executable(pv-cli tools/pv_cli.cpp)
    target_link_libraries(pv-cli PRIVATE uniscope-2d)
endif()

################################################################################
# SELF-CHECKS
################################################################################

option(UNISCOPE2D_BUILD_TESTS "Build Uniscope-2D self-check executables" ON)

function(uniscope2d_copy_shaders target)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
            "$<TARGET_FILE_DIR:${target}>/shaders"
            COMMENT "Copying Uniscope-2D shaders for ${target}"
        )
    endif()
endfunction()

# Copies the FFmpeg runtime DLLs next to a Windows executable that links the
# video module (directly or through Context2D::drawVideo). No-op elsewhere.
function(uniscope2d_copy_ffmpeg_runtime target)
    if(UNISCOPE2D_FFMPEG_FOUND AND WIN32 AND NOT ANDROID)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${UNISCOPE2D_FFMPEG_RUNTIME_DLLS}
                "$<TARGET_FILE_DIR:${target}>"
            COMMENT "Copying FFmpeg runtime DLLs for ${target}"
        )
    endif()
endfunction()

if(UNISCOPE2D_BUILD_TESTS)
    add_executable(Uniscope2D-Physics tests/PhysicsTest.cpp)
    target_link_libraries(Uniscope2D-Physics PRIVATE uniscope-2d-physics)

    add_executable(Uniscope2D-Smoke tests/SmokeTest.cpp)
    target_link_libraries(Uniscope2D-Smoke PRIVATE uniscope-2d)
    uniscope2d_copy_shaders(Uniscope2D-Smoke)

    # The script driving and the UI stack are pure CPU, so they are checked
    # without a GL context.
    add_executable(Uniscope2D-Scripts tests/ScriptDrivingTest.cpp)
    target_link_libraries(Uniscope2D-Scripts PRIVATE uniscope-2d)

    # The host-facing surface: public gfx/animation/pal headers must compile
    # and be safe without a GL context, linking only the public include root.
    add_executable(Uniscope2D-Surface tests/PublicSurfaceTest.cpp)
    target_link_libraries(Uniscope2D-Surface PRIVATE uniscope-2d)

    # Video decode self-check: synthesizes a small AVI through the same FFmpeg
    # libraries and plays it back through VideoPlayer (no GL context needed).
    if(UNISCOPE2D_FFMPEG_FOUND)
        add_executable(Uniscope2D-Video tests/VideoTest.cpp)
        target_link_libraries(Uniscope2D-Video PRIVATE uniscope-2d)
        target_include_directories(Uniscope2D-Video PRIVATE
            "${UNISCOPE2D_FFMPEG_INCLUDE_DIR}")
        uniscope2d_copy_ffmpeg_runtime(Uniscope2D-Video)
    endif()
endif()

################################################################################
# INSTALL
################################################################################

install(TARGETS uniscope-2d uniscope-2d-physics complexui
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)

install(DIRECTORY include/ DESTINATION include)

install(DIRECTORY src/ui/complexui/
    DESTINATION include/complexui
    FILES_MATCHING PATTERN "*.h"
)

if(UNISCOPE2D_FFMPEG_FOUND)
    if(ANDROID)
        install(FILES ${UNISCOPE2D_FFMPEG_RUNTIME_LIBS} DESTINATION lib)
    elseif(WIN32)
        install(FILES ${UNISCOPE2D_FFMPEG_RUNTIME_DLLS} DESTINATION bin)
    endif()
    if(EXISTS "${UNISCOPE2D_FFMPEG_ROOT}/LICENSE.txt")
        install(FILES
            "${UNISCOPE2D_FFMPEG_ROOT}/LICENSE.txt"
            "${UNISCOPE2D_FFMPEG_ROOT}/LICENSE.ffmpeg-kit.txt"
            "${UNISCOPE2D_FFMPEG_ROOT}/README.md"
            DESTINATION share/licenses/uniscope-2d/ffmpeg
        )
    endif()
endif()
