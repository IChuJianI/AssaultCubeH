# AssaultCube for HarmonyOS: AC client sources + SDL3 (openharmony fork) + shims.
cmake_minimum_required(VERSION 3.5.0)
project(assaultcube C CXX)

# Never embed the build machine's output path as DT_RUNPATH.
set(CMAKE_SKIP_RPATH TRUE)

if(DEFINED PACKAGE_FIND_FILE)
    include(${PACKAGE_FIND_FILE})
endif()

set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/SDL)

set(AC_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../AC-master/source)
set(AC_SRC ${AC_ROOT}/src)

set(AC_SOURCES
    ${AC_SRC}/crypto.cpp
    ${AC_SRC}/audiomanager.cpp
    ${AC_SRC}/autodownload.cpp
    ${AC_SRC}/client.cpp
    ${AC_SRC}/clientgame.cpp
    ${AC_SRC}/clients2c.cpp
    ${AC_SRC}/command.cpp
    ${AC_SRC}/console.cpp
    ${AC_SRC}/docs.cpp
    ${AC_SRC}/editing.cpp
    ${AC_SRC}/entities.cpp
    ${AC_SRC}/http.cpp
    ${AC_SRC}/lang.cpp
    ${AC_SRC}/log.cpp
    ${AC_SRC}/main.cpp
    ${AC_SRC}/menus.cpp
    ${AC_SRC}/oggstream.cpp
    ${AC_SRC}/openal.cpp
    ${AC_SRC}/packetqueue.cpp
    ${AC_SRC}/physics.cpp
    ${AC_SRC}/protocol.cpp
    ${AC_SRC}/rendercubes.cpp
    ${AC_SRC}/rendergl.cpp
    ${AC_SRC}/renderhud.cpp
    ${AC_SRC}/rendermodel.cpp
    ${AC_SRC}/renderparticles.cpp
    ${AC_SRC}/rendertext.cpp
    ${AC_SRC}/rndmap.cpp
    ${AC_SRC}/scoreboard.cpp
    ${AC_SRC}/serverms.cpp
    ${AC_SRC}/server.cpp
    ${AC_SRC}/serverbrowser.cpp
    ${AC_SRC}/shadow.cpp
    ${AC_SRC}/soundlocation.cpp
    ${AC_SRC}/soundscheduler.cpp
    ${AC_SRC}/stream.cpp
    ${AC_SRC}/texture.cpp
    ${AC_SRC}/tools.cpp
    ${AC_SRC}/water.cpp
    ${AC_SRC}/weapon.cpp
    ${AC_SRC}/wizard.cpp
    ${AC_SRC}/world.cpp
    ${AC_SRC}/worldio.cpp
    ${AC_SRC}/worldlight.cpp
    ${AC_SRC}/worldocull.cpp
    ${AC_SRC}/worldrender.cpp
    ${AC_SRC}/zip.cpp
    ${AC_SRC}/bot/bot.cpp
    ${AC_SRC}/bot/botmanager.cpp
    ${AC_SRC}/bot/bot_ai.cpp
    ${AC_SRC}/bot/bot_util.cpp
    ${AC_SRC}/bot/bot_waypoint.cpp
    ${AC_SRC}/bot/ac_bot.cpp
    ${AC_SRC}/bot/ac_bot_ai.cpp
)

set(ENET_SOURCES
    ${AC_ROOT}/enet/callbacks.c
    ${AC_ROOT}/enet/compress.c
    ${AC_ROOT}/enet/host.c
    ${AC_ROOT}/enet/list.c
    ${AC_ROOT}/enet/packet.c
    ${AC_ROOT}/enet/peer.c
    ${AC_ROOT}/enet/protocol.c
    ${AC_ROOT}/enet/unix.c
)

add_library(main SHARED
    ${AC_SOURCES}
    ${ENET_SOURCES}
    ohos/gl1.cpp
    ohos/al_emu.cpp
    ohos/vorbis_shim.cpp
    ohos/ac_ttf.cpp
    ohos/ac_surface.cpp
    ohos/ac_sdl_compat.cpp
    ohos/ac_crash.cpp
    ohos/ohos_main.cpp
)

target_include_directories(main PRIVATE
    ${AC_SRC}
    ${AC_SRC}/bot
    ${AC_ROOT}/enet/include
    ${CMAKE_CURRENT_SOURCE_DIR}/ohos
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
)

target_compile_options(main PRIVATE -fsigned-char -fno-strict-aliasing)

# libmain.so is dlopen'ed RTLD_LOCAL but depends on libGLESv3.so which exports
# glClear/glEnable/glBindTexture/...; bind internal calls to our GL1 emulation.
target_link_options(main PRIVATE -Wl,-Bsymbolic-functions)

target_link_libraries(main PUBLIC SDL3::SDL3 EGL GLESv3 z m dl hilog_ndk.z ace_napi.z)
