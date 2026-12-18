cmake_minimum_required(VERSION 3.20)
project(mapapp_freertos_posix C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

option(ENABLE_MAPSDK "Link mapsdk host library" OFF)
option(ENABLE_QUICKJS "Enable QuickJS runtime" OFF)
option(BUILD_API_TEST "Build command-line mapsdk api test" OFF)

# 直接指定预编译 .a 路径，不需要 mapsdk-rtos 源码树；与 MAPSDK_ROOT 互斥
# 用法: cmake -DENABLE_MAPSDK=ON -DMAPSDK_LIB_PATH=/path/to/libmapsdk_posix.a
set(MAPSDK_LIB_PATH "" CACHE FILEPATH "Path to prebuilt mapsdk static library (.a/.lib)")

# 当使用 MAPSDK_LIB_PATH 时（无 mapsdk-rtos 源码），通过以下选项控制功能宏
# 默认与 build-new.mk 中生产构建保持一致
option(MAPSDK_ENABLE_BVT "Enable BVT tile feature (requires BVT-enabled .a)" ON)
option(MAPSDK_ENABLE_OFFLINE "Enable offline map feature (requires OFFLINE-enabled .a)" ON)
option(MAPSDK_ENABLE_MECP "Enable MECP feature (requires MECP-enabled .a)" ON)

# 模拟器专属开关（与 mapsdk 功能宏无关）：是否绘制表盘视口蒙版（圆角/圆形四角遮罩）
option(DISABLE_WATCH_VIEWPORT_MASK "Disable watch viewport mask overlay in simulator" ON)

# ---------------------------------------------------------------------------
# 默认路径（相对工程目录，可用 -D 覆盖）
# ---------------------------------------------------------------------------
# FreeRTOS Kernel：仅从 libs/freertos 加载，找不到直接报错
# ---------------------------------------------------------------------------
set(_FREERTOS_EMBEDDED "${CMAKE_CURRENT_SOURCE_DIR}/libs/freertos")

if(EXISTS "${_FREERTOS_EMBEDDED}/tasks.c")
    set(KERNEL_DIR "${_FREERTOS_EMBEDDED}")
else()
    message(FATAL_ERROR
        "FreeRTOS Kernel not found: ${_FREERTOS_EMBEDDED}\n"
        "请从 https://github.com/FreeRTOS/FreeRTOS.git 克隆完整仓库，\n"
        "将 FreeRTOS/Source/ 目录内容（含 portable/）复制到 libs/freertos/ 后重试。"
    )
endif()

message(STATUS "FreeRTOS KERNEL_DIR: ${KERNEL_DIR}")

if(WIN32)
    set(MAPSDK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../map_for_simulator/baidu/openmap-client/mapsdk-rtos" CACHE PATH "mapsdk-rtos root")
else()
    set(MAPSDK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../sdk/baidu/openmap-client/mapsdk-rtos" CACHE PATH "mapsdk-rtos root")
endif()
set(QUICKJS_ROOT "${CMAKE_SOURCE_DIR}/third_party/quickjs" CACHE PATH "QuickJS root")

# ---------------------------------------------------------------------------
# 第三方依赖：mac / Windows MSVC(vcpkg) / Windows MSYS(mingw64)
# ---------------------------------------------------------------------------
if(MSVC)
    find_package(SDL2 CONFIG REQUIRED)
    find_package(SDL2_image CONFIG REQUIRED)
    find_package(SDL2_ttf CONFIG REQUIRED)
    find_package(CURL CONFIG REQUIRED)
elseif(WIN32)
    list(APPEND CMAKE_PREFIX_PATH "/mingw64")
    find_package(SDL2 REQUIRED)
    find_package(CURL REQUIRED)
    find_path(SDL2_IMAGE_INCLUDE_DIR SDL_image.h
        HINTS /mingw64/include/SDL2 /mingw64/include)
    find_library(SDL2_IMAGE_LIBRARY SDL2_image
        HINTS /mingw64/lib)
    find_path(SDL2_TTF_INCLUDE_DIR SDL_ttf.h
        HINTS /mingw64/include/SDL2 /mingw64/include)
    find_library(SDL2_TTF_LIBRARY SDL2_ttf
        HINTS /mingw64/lib)
    if(NOT SDL2_IMAGE_INCLUDE_DIR OR NOT SDL2_IMAGE_LIBRARY)
        message(FATAL_ERROR "SDL2_image not found (MSYS2: pacman -S mingw-w64-x86_64-SDL2_image)")
    endif()
    if(NOT SDL2_TTF_INCLUDE_DIR OR NOT SDL2_TTF_LIBRARY)
        message(FATAL_ERROR "SDL2_ttf not found (MSYS2: pacman -S mingw-w64-x86_64-SDL2_ttf)")
    endif()
else()
    find_package(SDL2 REQUIRED)
    find_package(CURL REQUIRED)
    find_path(SDL2_IMAGE_INCLUDE_DIR SDL_image.h
        HINTS /opt/homebrew/include/SDL2
              /opt/homebrew/opt/sdl2_image/include
              /opt/homebrew/opt/sdl2_image/include/SDL2)
    find_library(SDL2_IMAGE_LIBRARY SDL2_image
        HINTS /opt/homebrew/lib
              /opt/homebrew/opt/sdl2_image/lib)
    if(NOT SDL2_IMAGE_INCLUDE_DIR OR NOT SDL2_IMAGE_LIBRARY)
        message(FATAL_ERROR "SDL2_image not found (e.g. brew install sdl2_image)")
    endif()
    find_path(SDL2_TTF_INCLUDE_DIR SDL_ttf.h
        HINTS /opt/homebrew/include/SDL2
              /opt/homebrew/opt/sdl2_ttf/include
              /opt/homebrew/opt/sdl2_ttf/include/SDL2)
    find_library(SDL2_TTF_LIBRARY SDL2_ttf
        HINTS /opt/homebrew/lib
              /opt/homebrew/opt/sdl2_ttf/lib)
    if(NOT SDL2_TTF_INCLUDE_DIR OR NOT SDL2_TTF_LIBRARY)
        message(FATAL_ERROR "SDL2_ttf not found (e.g. brew install sdl2_ttf)")
    endif()
endif()

if(BUILD_API_TEST)
    find_package(re2 CONFIG QUIET)
    if(NOT TARGET re2::re2)
        find_path(RE2_INCLUDE_DIR re2/re2.h
            HINTS /opt/homebrew/include /usr/local/include /mingw64/include)
        find_library(RE2_LIBRARY re2
            HINTS /opt/homebrew/lib /usr/local/lib /mingw64/lib)
        if(NOT RE2_INCLUDE_DIR OR NOT RE2_LIBRARY)
            message(FATAL_ERROR "re2 not found (macOS: brew install re2; MSYS2: pacman -S mingw-w64-x86_64-re2)")
        endif()
        add_library(re2::re2 UNKNOWN IMPORTED)
        set_target_properties(re2::re2 PROPERTIES
            IMPORTED_LOCATION "${RE2_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${RE2_INCLUDE_DIR}")
    endif()
endif()

# ---------------------------------------------------------------------------
# FreeRTOS：按平台选择模拟端口
# ---------------------------------------------------------------------------
# KERNEL_DIR 已在上方设置好

if(WIN32)
    set(PORT_DIR "${KERNEL_DIR}/portable/MSVC-MingW")
    set(FREERTOS_SOURCES
        "${KERNEL_DIR}/tasks.c"
        "${KERNEL_DIR}/queue.c"
        "${KERNEL_DIR}/list.c"
        "${KERNEL_DIR}/timers.c"
        "${KERNEL_DIR}/event_groups.c"
        "${KERNEL_DIR}/stream_buffer.c"
        "${KERNEL_DIR}/portable/MemMang/heap_3.c"
        "${PORT_DIR}/port.c"
    )
else()
    set(PORT_DIR "${KERNEL_DIR}/portable/ThirdParty/GCC/Posix")
    set(FREERTOS_SOURCES
        "${KERNEL_DIR}/tasks.c"
        "${KERNEL_DIR}/queue.c"
        "${KERNEL_DIR}/list.c"
        "${KERNEL_DIR}/timers.c"
        "${KERNEL_DIR}/event_groups.c"
        "${KERNEL_DIR}/stream_buffer.c"
        "${KERNEL_DIR}/portable/MemMang/heap_3.c"
        "${PORT_DIR}/port.c"
        "${PORT_DIR}/utils/wait_for_event.c"
    )
endif()

# ---------------------------------------------------------------------------
# 平台适配层：实现放在 src/adapter/src/，头文件布局与 mapsdk-rtos 对齐
#   includes/              ← mapsdk-rtos/includes（公开 API，由 sync_includes.sh 同步）
#   src/adapter/common/    ← mapsdk-rtos/src/adapter/common（接入契约，同步）
#   src/adapter/src/       ← 模拟器适配实现（含 bd_map_* 契约 platform_adapter_impl.c）
#   src/adapter/simulator/ ← 模拟器自有适配头（MapCanvasImpl.h 等）
# ---------------------------------------------------------------------------
set(ADAPTER_DIR "${CMAKE_SOURCE_DIR}/src/adapter/src")

# 公开 API / 接入契约头须连同所有子目录一起加入 -I（与 app-sdk 接入规范一致）
file(GLOB_RECURSE _MAPSDK_INC_ENTRIES LIST_DIRECTORIES true CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/includes/*")
file(GLOB_RECURSE _ADAPTER_INC_ENTRIES LIST_DIRECTORIES true CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/adapter/common/*")
set(MAPSDK_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/includes")
foreach(_d ${_MAPSDK_INC_ENTRIES})
    if(IS_DIRECTORY "${_d}")
        list(APPEND MAPSDK_INCLUDE_DIRS "${_d}")
    endif()
endforeach()
set(ADAPTER_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/src/adapter/common")
foreach(_d ${_ADAPTER_INC_ENTRIES})
    if(IS_DIRECTORY "${_d}")
        list(APPEND ADAPTER_INCLUDE_DIRS "${_d}")
    endif()
endforeach()
set(SIMULATOR_ADAPTER_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/src/adapter/simulator")
set(ADAPTER_SHARED_SOURCES
    "${ADAPTER_DIR}/MapClockImpl.cpp"
    "${ADAPTER_DIR}/MapEventImpl.cpp"
    "${ADAPTER_DIR}/MapFileImpl.cpp"
    "${ADAPTER_DIR}/MapFileUtilImpl.cpp"
    "${ADAPTER_DIR}/MapMsgQueueImpl.cpp"
    "${ADAPTER_DIR}/MapMutexImpl.cpp"
    "${ADAPTER_DIR}/MapPlatformUtilImpl.cpp"
    "${ADAPTER_DIR}/MapSemaphoreImpl.cpp"
    "${ADAPTER_DIR}/MapThreadImpl.cpp"
    "${ADAPTER_DIR}/MapTimerImpl.cpp"
    "${ADAPTER_DIR}/map_canvas_impl.cpp"
    "${ADAPTER_DIR}/mapsdk_network_stub.cpp"
    "${ADAPTER_DIR}/mapsdk_websocket_stub.cpp"
    "${ADAPTER_DIR}/ws_frame.cpp"
    "${ADAPTER_DIR}/platform_adapter_impl.c"
)
if(WIN32)
    set(ADAPTER_PLATFORM_SOURCES
        "${ADAPTER_DIR}/windows/win_map_adapter.cpp"
        "${ADAPTER_DIR}/windows/win_ws_socket.cpp"
    )
else()
    set(ADAPTER_PLATFORM_SOURCES
        "${ADAPTER_DIR}/posix/posix_map_adapter.cpp"
        "${ADAPTER_DIR}/posix/posix_ws_socket.cpp"
    )
endif()
set(ADAPTER_SOURCES ${ADAPTER_PLATFORM_SOURCES} ${ADAPTER_SHARED_SOURCES})

set(APP_SOURCES
    src/main.cpp
    src/crash_handler.cpp
    src/freertos_app.cpp
    src/freertos_hooks.c
    src/map_runtime.cpp
    src/image_provider_impl.cpp
    src/offline_runtime.cpp
    src/reverse_geocode_runtime.cpp
    src/route_search_runtime.cpp
    src/route_navi_demo.cpp
    src/poi_search_runtime.cpp
    src/geocode_search_runtime.cpp
    src/route_tile_runtime.cpp
    src/utils.cpp
    src/demo/default_map_page.cpp
    src/demo/draw_marker_page.cpp
    src/demo/walking_route_plan_page.cpp
    src/demo/offline_download_page.cpp
    src/demo/route_tile_download_page.cpp
    src/demo/reverse_geocode_page.cpp
    src/demo/route_search_page.cpp
    src/demo/poi_search_page.cpp
    src/demo/geocode_search_page.cpp
    src/demo/multi_map_page.cpp
    src/demo/mecp_page.cpp
    src/mecp_runtime.cpp
    src/js_runtime.cpp
    ${ADAPTER_SOURCES}
)

if(NOT WIN32)
    list(APPEND APP_SOURCES
        src/command/map_command_server.cpp
    )
endif()

add_executable(mapapp_demo ${APP_SOURCES} ${FREERTOS_SOURCES})

if(NOT WIN32)
    add_executable(mapapp_command
        src/command/map_command_client.cpp
    )
endif()

if(BUILD_API_TEST)
    set(API_TEST_ADAPTER_SOURCES
        ${ADAPTER_PLATFORM_SOURCES}
        "${ADAPTER_DIR}/MapClockImpl.cpp"
        "${ADAPTER_DIR}/MapFileImpl.cpp"
        "${ADAPTER_DIR}/MapFileUtilImpl.cpp"
        "${ADAPTER_DIR}/MapMsgQueueImpl.cpp"
        "${ADAPTER_DIR}/MapMutexImpl.cpp"
        "${ADAPTER_DIR}/MapPlatformUtilImpl.cpp"
        "${ADAPTER_DIR}/MapThreadImpl.cpp"
        "${ADAPTER_DIR}/mapsdk_network_stub.cpp"
        "${ADAPTER_DIR}/mapsdk_websocket_stub.cpp"
        "${ADAPTER_DIR}/ws_frame.cpp"
        "${ADAPTER_DIR}/platform_adapter_impl.c"
    )

    add_executable(api_test
        src/api_test.cpp
        ${API_TEST_ADAPTER_SOURCES}
    )

    target_compile_definitions(api_test PRIVATE ENABLE_MAPSDK=1)

    target_include_directories(api_test PRIVATE
        src
        ${CMAKE_SOURCE_DIR}
        "${ADAPTER_DIR}"
        "${ADAPTER_DIR}/posix"
        "${ADAPTER_DIR}/windows"
        "${SIMULATOR_ADAPTER_INCLUDE_DIR}"
        ${MAPSDK_INCLUDE_DIRS}
        ${ADAPTER_INCLUDE_DIRS}
    )
endif()

# ---------------------------------------------------------------------------
# Include 目录
# ---------------------------------------------------------------------------
target_include_directories(mapapp_demo PRIVATE
    src
    ${CMAKE_SOURCE_DIR}
    ${KERNEL_DIR}/include
    ${PORT_DIR}
    "${ADAPTER_DIR}"
    "${ADAPTER_DIR}/posix"
    "${ADAPTER_DIR}/windows"
    "${SIMULATOR_ADAPTER_INCLUDE_DIR}"
)

if(NOT WIN32)
    target_include_directories(mapapp_demo PRIVATE
        "${PORT_DIR}/utils"
        ${SDL2_TTF_INCLUDE_DIR}
        ${SDL2_IMAGE_INCLUDE_DIR}
    )
elseif(NOT MSVC)
    target_include_directories(mapapp_demo PRIVATE
        ${SDL2_TTF_INCLUDE_DIR}
        ${SDL2_IMAGE_INCLUDE_DIR}
    )
endif()

if(TARGET mapapp_command)
    target_include_directories(mapapp_command PRIVATE
        src
        ${CMAKE_SOURCE_DIR}
    )
endif()

if(DEFINED FREERTOS_ROOT AND EXISTS "${FREERTOS_ROOT}/FreeRTOS/Demo/Common/include")
    target_include_directories(mapapp_demo PRIVATE "${FREERTOS_ROOT}/FreeRTOS/Demo/Common/include")
endif()

# ---------------------------------------------------------------------------
# 链接库
# ---------------------------------------------------------------------------
if(MSVC)
    target_link_libraries(mapapp_demo PRIVATE
        SDL2::SDL2
        SDL2::SDL2main
        $<IF:$<TARGET_EXISTS:SDL2_image::SDL2_image>,SDL2_image::SDL2_image,SDL2_image::SDL2_image-static>
        $<IF:$<TARGET_EXISTS:SDL2_ttf::SDL2_ttf>,SDL2_ttf::SDL2_ttf,SDL2_ttf::SDL2_ttf-static>
        CURL::libcurl
        winmm
        ws2_32
        dbghelp
    )
elseif(WIN32)
    target_link_libraries(mapapp_demo PRIVATE
        SDL2::SDL2
        "${SDL2_TTF_LIBRARY}"
        "${SDL2_IMAGE_LIBRARY}"
        pthread
        CURL::libcurl
        winmm
        ws2_32
        dbghelp
    )
    target_compile_definitions(mapapp_demo PRIVATE _WIN32_WINNT=0x0600)
    target_link_options(mapapp_demo PRIVATE "-Wl,--subsystem,console")
else()
    target_link_libraries(mapapp_demo PRIVATE
        SDL2::SDL2
        "${SDL2_TTF_LIBRARY}"
        "${SDL2_IMAGE_LIBRARY}"
        pthread
        CURL::libcurl
    )
endif()

if(BUILD_API_TEST)
    target_link_libraries(api_test PRIVATE CURL::libcurl re2::re2)
    if(MSVC)
        target_link_libraries(api_test PRIVATE winmm ws2_32 dbghelp)
    elseif(WIN32)
        target_link_libraries(api_test PRIVATE pthread winmm ws2_32 dbghelp)
        target_compile_definitions(api_test PRIVATE _WIN32_WINNT=0x0600)
        target_link_options(api_test PRIVATE "-Wl,--subsystem,console")
    else()
        target_link_libraries(api_test PRIVATE pthread)
    endif()
endif()

# ---------------------------------------------------------------------------
# 编译选项 / 宏定义
# ---------------------------------------------------------------------------
if(MSVC)
    target_compile_definitions(mapapp_demo PRIVATE
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        _USE_MATH_DEFINES
        MAPAPP_DEBUG_CRASH_HANDLER=1
    )
    target_compile_options(mapapp_demo PRIVATE /EHsc /utf-8 /wd4819)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_options(mapapp_demo PRIVATE /Zi)
    endif()
else()
    target_compile_definitions(mapapp_demo PRIVATE MAPAPP_DEBUG_CRASH_HANDLER=1)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_options(mapapp_demo PRIVATE -fno-omit-frame-pointer)
    endif()
endif()

if(DISABLE_WATCH_VIEWPORT_MASK)
    target_compile_definitions(mapapp_demo PRIVATE DISABLE_WATCH_VIEWPORT_MASK=1)
    message(STATUS "DISABLE_WATCH_VIEWPORT_MASK=1, watch viewport mask disabled")
else()
    message(STATUS "DISABLE_WATCH_VIEWPORT_MASK=0, watch viewport mask enabled")
endif()

# ---------------------------------------------------------------------------
# MAPSDK（可选）
# ---------------------------------------------------------------------------
function(mapsdk_read_mk_flag MK_PATH FLAG_NAME OUT_VAR)
    set(${OUT_VAR} "0" PARENT_SCOPE)
    if(NOT EXISTS "${MK_PATH}")
        return()
    endif()
    file(READ "${MK_PATH}" _mk_content)
    # 兼容 build-new.mk 里的三种写法：FLAG = 1 / FLAG ?= 1 / FLAG := 1
    string(REGEX MATCH "${FLAG_NAME}[ \t]*[?:]?=[ \t]*([01])" _m "${_mk_content}")
    if(CMAKE_MATCH_1)
        set(${OUT_VAR} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    endif()
endfunction()

if(ENABLE_MAPSDK)
    # 优先使用直接指定的 .a 路径，否则从 MAPSDK_ROOT 推导
    if(MAPSDK_LIB_PATH)
        set(MAPSDK_LIB "${MAPSDK_LIB_PATH}")
        set(_MAPSDK_LIB_FROM_PATH TRUE)
    else()
        set(_MAPSDK_LIB_FROM_PATH FALSE)
        if(MSVC)
            set(MAPSDK_LIB "${MAPSDK_ROOT}/build/lib/mapsdk.lib")
        elseif(WIN32)
            set(MAPSDK_LIB "${MAPSDK_ROOT}/build/lib/libmapsdk.a")
        else()
            set(MAPSDK_LIB "${MAPSDK_ROOT}/build/lib/libmapsdk_posix.a")
        endif()
    endif()

    set(MAPSDK_LOCAL_HEADERS_ROOT "${CMAKE_SOURCE_DIR}/includes")

    if(EXISTS "${MAPSDK_LIB}")
        if(NOT EXISTS "${MAPSDK_LOCAL_HEADERS_ROOT}")
            message(FATAL_ERROR "Local SDK headers not found: ${MAPSDK_LOCAL_HEADERS_ROOT}")
        endif()
        if(NOT EXISTS "${CMAKE_SOURCE_DIR}/src/adapter/common")
            message(FATAL_ERROR "Local adapter contract headers not found: ${CMAKE_SOURCE_DIR}/src/adapter/common")
        endif()
        target_compile_definitions(mapapp_demo PRIVATE ENABLE_MAPSDK=1 RTOS_SIMULATOR=1)

        # 功能宏：MAPSDK_LIB_PATH 模式直接用 CMake option；否则读 build-new.mk
        if(_MAPSDK_LIB_FROM_PATH)
            set(_BVT_ENABLED ${MAPSDK_ENABLE_BVT})
            set(_OFFLINE_ENABLED ${MAPSDK_ENABLE_OFFLINE})
            set(_MECP_ENABLED ${MAPSDK_ENABLE_MECP})
            set(_LAMP_ENABLED OFF)
            set(_WEBSOCKET_ENABLED OFF)
            if(NOT _BVT_ENABLED)
                set(_OFFLINE_ENABLED OFF)
                set(_MECP_ENABLED OFF)
            endif()
        else()
            mapsdk_read_mk_flag("${MAPSDK_ROOT}/src/build-new.mk" "ENABLE_BVT" _bvt_val)
            mapsdk_read_mk_flag("${MAPSDK_ROOT}/src/build-new.mk" "ENABLE_OFFLINE" _offline_val)
            mapsdk_read_mk_flag("${MAPSDK_ROOT}/src/build-new.mk" "ENABLE_MECP" _mecp_val)
            mapsdk_read_mk_flag("${MAPSDK_ROOT}/src/build-new.mk" "ENABLE_LAMP" _lamp_val)
            set(_LAMP_ENABLED FALSE)
            if(_lamp_val STREQUAL "1")
                set(_LAMP_ENABLED TRUE)
            endif()
            mapsdk_read_mk_flag("${MAPSDK_ROOT}/src/build-new.mk" "ENABLE_WEBSOCKET" _websocket_val)
            set(_WEBSOCKET_ENABLED FALSE)
            if(_websocket_val STREQUAL "1" AND _LAMP_ENABLED)
                set(_WEBSOCKET_ENABLED TRUE)
            endif()
            set(_BVT_ENABLED FALSE)
            set(_OFFLINE_ENABLED FALSE)
            set(_MECP_ENABLED FALSE)
            if(_bvt_val STREQUAL "1")
                set(_BVT_ENABLED TRUE)
            endif()
            if(_offline_val STREQUAL "1" AND _BVT_ENABLED)
                set(_OFFLINE_ENABLED TRUE)
            endif()
            if(_mecp_val STREQUAL "1" AND _BVT_ENABLED)
                set(_MECP_ENABLED TRUE)
            endif()
        endif()

        if(_BVT_ENABLED)
            target_compile_definitions(mapapp_demo PRIVATE ENABLE_BVT=1 BD_ZLIB_PREFIX=1)
            message(STATUS "mapsdk ENABLE_BVT=1")
        else()
            message(STATUS "mapsdk ENABLE_BVT=0")
        endif()

        if(_OFFLINE_ENABLED)
            target_compile_definitions(mapapp_demo PRIVATE ENABLE_OFFLINE=1)
            message(STATUS "mapsdk ENABLE_OFFLINE=1, offline demo uses MapOfflineApi")
        else()
            message(STATUS "mapsdk ENABLE_OFFLINE=0, offline demo stubbed")
        endif()

        if(_MECP_ENABLED)
            target_compile_definitions(mapapp_demo PRIVATE ENABLE_MECP=1)
            message(STATUS "mapsdk ENABLE_MECP=1, mecp demo uses mecp API")
        else()
            message(STATUS "mapsdk ENABLE_MECP=0, mecp demo stubbed")
        endif()

        if(_LAMP_ENABLED)
            target_compile_definitions(mapapp_demo PRIVATE ENABLE_LAMP=1)
            message(STATUS "mapsdk ENABLE_LAMP=1, lamp countdown demo enabled")
        else()
            message(STATUS "mapsdk ENABLE_LAMP=0, lamp countdown demo stubbed")
        endif()

        # 巡航演示随 ENABLE_LAMP 开启；ENABLE_WEBSOCKET 只决定 SDK 内部走长连接还是 webapi
        if(_WEBSOCKET_ENABLED)
            target_compile_definitions(mapapp_demo PRIVATE ENABLE_WEBSOCKET=1)
            message(STATUS "mapsdk ENABLE_WEBSOCKET=1, cruise uses long connection")
        else()
            message(STATUS "mapsdk ENABLE_WEBSOCKET=0, cruise uses webapi")
        endif()

        target_include_directories(mapapp_demo PRIVATE
            ${MAPSDK_INCLUDE_DIRS}
            ${ADAPTER_INCLUDE_DIRS}
        )
        target_link_libraries(mapapp_demo PRIVATE "${MAPSDK_LIB}")
        if(BUILD_API_TEST)
            target_compile_definitions(api_test PRIVATE ENABLE_MAPSDK=1 RTOS_SIMULATOR=1)
            if(_BVT_ENABLED)
                target_compile_definitions(api_test PRIVATE ENABLE_BVT=1 BD_ZLIB_PREFIX=1)
            endif()
            if(_OFFLINE_ENABLED)
                target_compile_definitions(api_test PRIVATE ENABLE_OFFLINE=1)
            endif()
            target_link_libraries(api_test PRIVATE "${MAPSDK_LIB}")
        endif()
    else()
        if(BUILD_API_TEST)
            message(FATAL_ERROR "mapsdk host library not found: ${MAPSDK_LIB}")
        else()
            message(WARNING "mapsdk host library not found: ${MAPSDK_LIB}")
        endif()
    endif()
endif()

# ---------------------------------------------------------------------------
# QuickJS（可选）
# ---------------------------------------------------------------------------
if(ENABLE_QUICKJS)
    if(MSVC)
        set(QUICKJS_LIB "${QUICKJS_ROOT}/quickjs.lib")
    elseif(WIN32)
        set(QUICKJS_LIB "${QUICKJS_ROOT}/libquickjs_windows.a")
    else()
        set(QUICKJS_LIB "${QUICKJS_ROOT}/libquickjs_macos.a")
    endif()

    if(EXISTS "${QUICKJS_LIB}" AND EXISTS "${QUICKJS_ROOT}/include/quickjs/quickjs.h")
        target_compile_definitions(mapapp_demo PRIVATE ENABLE_QUICKJS=1)
        target_include_directories(mapapp_demo PRIVATE "${QUICKJS_ROOT}/include")
        if(WIN32 AND NOT MSVC)
            target_link_libraries(mapapp_demo PRIVATE "${QUICKJS_LIB}")
        elseif(WIN32)
            target_link_libraries(mapapp_demo PRIVATE "${QUICKJS_LIB}")
        else()
            target_link_libraries(mapapp_demo PRIVATE "${QUICKJS_LIB}" m dl)
        endif()
    else()
        message(WARNING "QuickJS not found, build with script stub mode")
    endif()
endif()

# ---------------------------------------------------------------------------
# Windows：构建后拷贝 app/ 与 scripts/demo.js 到 exe 目录
# ---------------------------------------------------------------------------
if(WIN32)
    set(EXE_OUTPUT_DIR "$<TARGET_FILE_DIR:mapapp_demo>")

    if(EXISTS "${CMAKE_SOURCE_DIR}/app")
        add_custom_command(TARGET mapapp_demo POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/app"
                "${EXE_OUTPUT_DIR}/app"
            COMMENT "Copying app/ resources to exe directory"
        )
    endif()

    if(EXISTS "${CMAKE_SOURCE_DIR}/scripts/demo.js")
        add_custom_command(TARGET mapapp_demo POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${EXE_OUTPUT_DIR}/scripts"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_SOURCE_DIR}/scripts/demo.js"
                "${EXE_OUTPUT_DIR}/scripts/demo.js"
            COMMENT "Copying scripts/demo.js to exe directory"
        )
    endif()
endif()
