# Sources which currently form the bare-metal RV32 port.  This manifest lives
# in the fheroes2 repository so the port grows together with the game rather
# than becoming a second implementation in the emulator repository.

get_filename_component( FHEROES2_RV32_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE )
set( FHEROES2_RV32_SOURCE_ROOT "${FHEROES2_RV32_ROOT}/src" )
set( FHEROES2_RV32_GAME_ROOT "${FHEROES2_RV32_SOURCE_ROOT}/fheroes2" )

set( FHEROES2_RV32_PORT_SOURCES
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/main.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/ai.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/dir.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/icn_decoder.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/logging.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/screen.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/game.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/system.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/timing.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32/translations.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/agg_file.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/image.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/image_color_conversion.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/image_palette.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/localevent.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/math_tools.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/pal.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/serialize.cpp"
    "${FHEROES2_RV32_SOURCE_ROOT}/engine/tools.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/agg/agg.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/agg/icn.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/dialog/dialog_selectscenario.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/game/difficulty.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/game/game_assets.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/game/game_delays.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/game/game_mainmenu.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/game/game_mainmenu_ui.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/game/game_newgame.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/game/game_scenarioinfo.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/cursor.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/player_info.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/ui_base.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/ui_button.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/ui_scrollbar.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/ui_text.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/ui_tool.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/gui/ui_window.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/kingdom/color.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/kingdom/race.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/maps/maps_fileinfo.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/maps/mp2_helper.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/system/players.cpp"
    "${FHEROES2_RV32_GAME_ROOT}/system/settings.cpp"
)

file( GLOB FHEROES2_RV32_GAME_INCLUDE_CANDIDATES LIST_DIRECTORIES true "${FHEROES2_RV32_GAME_ROOT}/*" )
set( FHEROES2_RV32_PORT_INCLUDE_DIRECTORIES
    "${FHEROES2_RV32_SOURCE_ROOT}/engine"
    "${FHEROES2_RV32_SOURCE_ROOT}/platform/rv32"
)
foreach( include_candidate IN LISTS FHEROES2_RV32_GAME_INCLUDE_CANDIDATES )
    if( IS_DIRECTORY "${include_candidate}" )
        list( APPEND FHEROES2_RV32_PORT_INCLUDE_DIRECTORIES "${include_candidate}" )
    endif()
endforeach()

