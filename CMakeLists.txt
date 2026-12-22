cmake_minimum_required(VERSION 3.21)

project(uw2_pc_portable
    VERSION 0.1.0
    DESCRIPTION "Work-in-progress native port of Uncharted Waters: New Horizons (MS-DOS, 1994)"
    LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(UW2_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# SDL3 ships a CMake package. Point CMAKE_PREFIX_PATH or SDL3_DIR at an SDL3
# development package (see docs/building.md). A system SDL3 package is also
# discovered automatically.
find_package(SDL3 3.2 REQUIRED CONFIG)

set(UW2_PORT_SOURCES
    src/main.c
    src/uw2_arch.c
    src/uw2_bdata.c
    src/uw2_bldact.c
    src/uw2_building.c
    src/uw2_char.c
    src/uw2_citizen.c
    src/uw2_common.c
    src/uw2_crewlist.c
    src/uw2_dialog.c
    src/uw2_duel.c
    src/uw2_duelart.c
    src/uw2_fleet.c
    src/uw2_fleetinfo.c
    src/uw2_font.c
    src/uw2_harbor.c
    src/uw2_heroinfo.c
    src/uw2_img.c
    src/uw2_info.c
    src/uw2_item.c
    src/uw2_itemshop.c
    src/uw2_journal.c
    src/uw2_kao.c
    src/uw2_kbd.c
    src/uw2_list.c
    src/uw2_loadsave.c
    src/uw2_market.c
    src/uw2_matecard.c
    src/uw2_menu.c
    src/uw2_nai.c
    src/uw2_nameentry.c
    src/uw2_nbattle.c
    src/uw2_nbdata.c
    src/uw2_nbenc.c
    src/uw2_nbflow.c
    src/uw2_nbplan.c
    src/uw2_nbresult.c
    src/uw2_nbstat.c
    src/uw2_nbsupport.c
    src/uw2_nbwithdraw.c
    src/uw2_newgame.c
    src/uw2_newparty.c
    src/uw2_nsettle.c
    src/uw2_palette.c
    src/uw2_panel.c
    src/uw2_platform.c
    src/uw2_portmap.c
    src/uw2_portmenu.c
    src/uw2_portpanel.c
    src/uw2_pub.c
    src/uw2_save.c
    src/uw2_savegame.c
    src/uw2_scrap.c
    src/uw2_sea.c
    src/uw2_seamap.c
    src/uw2_select.c
    src/uw2_shipinfo.c
    src/uw2_shipyard.c
    src/uw2_splash.c
    src/uw2_splash_events.c
    src/uw2_storyduel.c
    src/uw2_storyhost.c
    src/uw2_storyui.c
    src/uw2_tavern.c
    src/uw2_text.c
    src/uw2_time.c
    src/uw2_transfer.c
    src/uw2_vm.c
    src/uw2_world.c
    src/uw2_yesno.c)

add_executable(uw2_port ${UW2_PORT_SOURCES})
target_include_directories(uw2_port PRIVATE src)
target_link_libraries(uw2_port PRIVATE SDL3::SDL3)

if(MSVC)
    target_compile_options(uw2_port PRIVATE /W3)
else()
    target_compile_options(uw2_port PRIVATE
        -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion)
endif()

# GCC 16 emits -Wformat-truncation for an snprintf in the long-standing
# building-action code.  Keep this snapshot's default build warning-clean while
# the underlying buffer sizing is reviewed separately.
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(uw2_port PRIVATE -Wno-format-truncation)
endif()

if(UW2_WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(uw2_port PRIVATE /WX)
    else()
        target_compile_options(uw2_port PRIVATE -Werror)
    endif()
endif()

# Put the executable in a predictable place for local runs. SDL3's runtime
# library must be discoverable by the operating system (or copied beside it).
set_target_properties(uw2_port PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

install(TARGETS uw2_port RUNTIME DESTINATION .)
