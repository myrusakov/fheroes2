/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <cstdint>
#include <vector>

#include "agg.h"
#include "cursor.h"
#include "filesystem.h"
#include "game.h"
#include "game_delays.h"
#include "game_interface.h"
#include "heroes.h"
#include "image_palette.h"
#include "interface_gamearea.h"
#include "kingdom.h"
#include "localevent.h"
#include "maps_fileinfo.h"
#include "screen.h"
#include "settings.h"
#include "world.h"

namespace
{
    constexpr uintptr_t uartDataRegister = 0x10000000U;

    void writeToConsole( const char * text )
    {
        volatile uint32_t * const uart = reinterpret_cast<volatile uint32_t *>( uartDataRegister );
        while ( *text != '\0' ) {
            *uart = static_cast<uint8_t>( *text++ );
        }
    }

    void writeUnsignedToConsole( uint32_t value )
    {
        char digits[10];
        uint32_t count = 0;

        do {
            digits[count++] = static_cast<char>( '0' + value % 10U );
            value /= 10U;
        } while ( value != 0U );

        while ( count != 0U ) {
            volatile uint32_t * const uart = reinterpret_cast<volatile uint32_t *>( uartDataRegister );
            *uart = static_cast<uint8_t>( digits[--count] );
        }
    }

    int fail( const char * message )
    {
        writeToConsole( "fheroes2 RV32 bootstrap failed: " );
        writeToConsole( message );
        writeToConsole( "\n" );
        return 1;
    }

    void showLoadedWorld( const bool waitForExit )
    {
        Settings & settings = Settings::Get();
        const PlayerColor humanColor = static_cast<PlayerColor>( Players::HumanColors() );
        settings.SetCurrentColor( humanColor );
        world.ClearFog( humanColor );
        Interface::GameArea::updateMapFogDirections();

        Interface::AdventureMap & adventureMap = Interface::AdventureMap::Get();
        adventureMap.reset();
        adventureMap.getRadar().Build();
        adventureMap.getRadar().SetHide( false );
        adventureMap.GetIconsPanel().showIcons( ICON_ANY );
        adventureMap.getStatusPanel().Reset();
        adventureMap.ResetFocus( GameFocus::FIRSTHERO, false );
        adventureMap.redraw( Interface::REDRAW_ALL );
        fheroes2::Display::instance().render();
        writeToConsole( "Adventure map frame ready; press Escape to stop\n" );

        if ( !waitForExit ) {
            return;
        }

        LocalEvent & events = LocalEvent::Get();
        while ( events.HandleEvents() ) {
            if ( events.isKeyPressed( fheroes2::Key::KEY_ESCAPE ) ) {
                break;
            }
        }
    }

#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
    int runWorldLoadTest()
    {
        MapsFileInfoList maps = Maps::getAllMapFileInfos( 1 );
        if ( maps.empty() ) {
            return fail( "MP2 lookup" );
        }

        Settings & settings = Settings::Get();
        settings.setCurrentMapInfo( maps.front() );
        settings.GetPlayers().SetStartGame();

        const Maps::FileInfo & mapInfo = settings.getCurrentMapInfo();
        if ( !world.LoadMapMP2( mapInfo.filename, mapInfo.version == GameVersion::SUCCESSION_WARS ) ) {
            return fail( "MP2 world load" );
        }

        writeToConsole( "fheroes2 MP2 world load OK\n" );
        writeToConsole( "map=" );
        writeToConsole( mapInfo.name.c_str() );
        writeToConsole( " width=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.w() ) );
        writeToConsole( " height=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.h() ) );
        writeToConsole( " tiles=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.getSize() ) );
        writeToConsole( " castles=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.getCastleCount() ) );
        writeToConsole( " players=" );
        writeUnsignedToConsole( static_cast<uint32_t>( settings.GetPlayers().size() ) );
        writeToConsole( "\n" );
        showLoadedWorld( false );

        return 0;
    }
#endif
}

int main()
{
    writeToConsole( "fheroes2 RV32 bootstrap\n" );

    if ( rv32_filesystem_mount() != 0 ) {
        return fail( "FAT32 mount" );
    }

    Settings::Get().SetProgramPath( "/fheroes2" );

    const ListFiles archives = Settings::FindFiles( "data", ".agg", false );
    if ( archives.empty() ) {
        return fail( "HEROES2.AGG lookup" );
    }

    AGG::AGGInitializer resources;
    const std::vector<uint8_t> palette = AGG::getDataFromAggFile( "KB.PAL", false );
    if ( palette.size() != 256U * 3U ) {
        return fail( "original palette load" );
    }

    fheroes2::Display & display = fheroes2::Display::instance();
    display.setResolution( { fheroes2::Display::DEFAULT_WIDTH, fheroes2::Display::DEFAULT_HEIGHT } );
    if ( display.empty() ) {
        return fail( "display initialization" );
    }

    fheroes2::setGamePalette( palette );
    display.changePalette( nullptr, true );
    LocalEvent::initEventEngine();
    LocalEvent::Get().setGlobalMouseMotionEventHook( Cursor::updateCursorPosition );
    Game::initAnimateDelays();

#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
    return runWorldLoadTest();
#endif

    writeToConsole( "fheroes2 RV32 original main menu ready\n" );

    fheroes2::GameMode result = fheroes2::GameMode::MAIN_MENU;
    while ( result == fheroes2::GameMode::MAIN_MENU || result == fheroes2::GameMode::NEW_GAME || result == fheroes2::GameMode::SELECT_SCENARIO_ONE_HUMAN_PLAYER ) {
        if ( result == fheroes2::GameMode::MAIN_MENU ) {
            result = Game::MainMenu( false );
        }
        else if ( result == fheroes2::GameMode::NEW_GAME ) {
            result = Game::NewGame( false );
        }
        else {
            result = Game::SelectScenario( 1 );
        }

        if ( result == fheroes2::GameMode::NEW_STANDARD ) {
            result = Game::NewStandard();
        }
    }

    if ( result == fheroes2::GameMode::START_GAME ) {
        writeToConsole( "Selected MP2 world loaded\n" );
        showLoadedWorld( true );
    }
    else {
        writeToConsole( "Menu flow closed\n" );
    }

    return 0;
}
