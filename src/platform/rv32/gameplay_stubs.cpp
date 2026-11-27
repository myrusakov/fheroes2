/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <array>
#include <cstdio>
#include <string>
#include <utility>

#include "cursor.h"
#include "dialog.h"
#include "dialog_resolution.h"
#include "game.h"
#include "game_hotkeys.h"
#include "game_io.h"
#include "game_mode.h"
#include "icn.h"
#include "localevent.h"
#include "maps_fileinfo.h"
#include "screen.h"
#include "settings.h"
#include "system.h"
#include "translations.h"
#include "ui_button.h"
#include "ui_dialog.h"
#include "ui_text.h"
#include "ui_window.h"

namespace fheroes2
{
    void interruptAutoPlaytest() {}
}

namespace
{
    constexpr std::array<const char *, 6> saveNames{ "SLOT1", "SLOT2", "SLOT3", "SLOT4", "QUICKSAV", "RV32SAVE" };
    constexpr size_t writableSlotCount = 4;
    constexpr int firstSlotAction = 100;

    std::array<const char *, saveNames.size()> getSlotNames( const int gameType )
    {
        auto names = saveNames;
        if ( gameType & Game::TYPE_CAMPAIGN ) {
            names.back() = "COMPLETE";
        }
        else if ( gameType & Game::TYPE_HOTSEAT ) {
            names.back() = "AUTOSAVE";
        }
        return names;
    }

    std::string selectSaveSlot( const bool saving )
    {
        const CursorRestorer cursor( true, Cursor::POINTER );
        const std::string directory = Game::GetSaveDir();
        const std::string extension = Game::GetSaveFileExtension();
        const auto modeSaveNames = getSlotNames( Settings::Get().GameType() );
        const bool isCampaign = Settings::Get().isCampaignGameType();
        const size_t slotCount = saving ? writableSlotCount : saveNames.size();

        std::array<std::string, saveNames.size()> paths;
        std::array<Maps::FileInfo, saveNames.size()> saveInfo;
        std::array<bool, saveNames.size()> exists{};
        std::array<bool, saveNames.size()> valid{};
        bool anyValid = false;
        for ( size_t i = 0; i < slotCount; ++i ) {
            paths[i] = System::concatPath( directory, std::string( modeSaveNames[i] ) + extension );
            exists[i] = System::IsFile( paths[i] );
            valid[i] = exists[i] && Game::LoadSAV2FileInfo( paths[i], saveInfo[i] );
            anyValid = anyValid || valid[i];
        }

        if ( !saving && !anyValid ) {
            fheroes2::showStandardTextMessage( _( "Load Game" ), _( "No readable save files to load." ), Dialog::OK );
            return {};
        }

        constexpr int32_t width = 360;
        constexpr int32_t rowHeight = 40;
        fheroes2::StandardWindow dialog( width, 80 + static_cast<int32_t>( slotCount ) * rowHeight, true );
        const fheroes2::Rect & area = dialog.activeArea();
        fheroes2::Display & display = fheroes2::Display::instance();
        const fheroes2::Text title( saving ? _( "Select a slot to save" ) : _( "Select a saved game" ), fheroes2::FontType::normalYellow() );
        title.draw( area.x + ( area.width - title.width() ) / 2, area.y + 10, display );

        fheroes2::ButtonGroup buttons;
        for ( size_t i = 0; i < slotCount; ++i ) {
            std::string label;
            if ( i < writableSlotCount ) {
                label = _( "Slot" );
                label += " " + std::to_string( i + 1 );
            }
            else {
                if ( i == writableSlotCount ) {
                    label = _( "Quick Save" );
                }
                else if ( isCampaign ) {
                    label = _( "Campaign Progress" );
                }
                else {
                    label = Settings::Get().IsGameType( Game::TYPE_HOTSEAT ) ? _( "Auto Save" ) : _( "Previous RV32 Save" );
                }
            }
            fheroes2::ButtonSprite button;
            const int32_t y = 28 + static_cast<int32_t>( i ) * rowHeight;
            dialog.renderTextAdaptedButtonSprite( button, label.c_str(), { 12, y }, fheroes2::StandardWindow::Padding::TOP_LEFT );
            if ( !saving && !valid[i] ) {
                button.disable();
            }
            buttons.addButton( std::move( button ), firstSlotAction + static_cast<int>( i ) );

            std::string description;
            if ( valid[i] ) {
                const Maps::FileInfo & info = saveInfo[i];
                description = info.name + " (" + std::to_string( info.worldMonth ) + "/" + std::to_string( info.worldWeek ) + "/" + std::to_string( info.worldDay ) + ")";
            }
            else {
                description = exists[i] ? _( "Unreadable" ) : _( "Empty" );
            }
            const int32_t textX = buttons.button( i ).area().x + buttons.button( i ).area().width + 12;
            fheroes2::Text text( std::move( description ), fheroes2::FontType::smallWhite() );
            text.fitToOneRow( area.x + area.width - 8 - textX );
            text.draw( textX, area.y + y + 8, display );
        }

        fheroes2::ButtonSprite cancel;
        dialog.renderTextAdaptedButtonSprite( cancel, _( "Cancel" ), { 0, 10 }, fheroes2::StandardWindow::Padding::BOTTOM_CENTER );
        buttons.addButton( std::move( cancel ), Dialog::CANCEL );
        buttons.draw();
        dialog.render();

        LocalEvent & events = LocalEvent::Get();
        while ( events.HandleEvents() ) {
            const int action = buttons.processEvents();
            if ( action == Dialog::CANCEL ) {
                break;
            }
            if ( action >= firstSlotAction ) {
                return paths[static_cast<size_t>( action - firstSlotAction )];
            }
        }
        return {};
    }
}

std::string Dialog::SelectFileSave()
{
    return selectSaveSlot( true );
}

std::string Dialog::SelectFileLoad()
{
    return selectSaveSlot( false );
}

fheroes2::GameMode Game::LoadGame()
{
    constexpr std::array<int, 3> gameTypes{ TYPE_STANDARD, TYPE_CAMPAIGN, TYPE_HOTSEAT };
    const std::array<const char *, 3> labels{ _( "Standard Game" ), _( "Campaign Game" ), _( "Hot Seat" ) };
    const std::string directory = GetSaveDir();
    std::array<bool, gameTypes.size()> hasSave{};
    for ( size_t i = 0; i < gameTypes.size(); ++i ) {
        const std::string extension = GetSaveFileExtension( gameTypes[i] );
        for ( const char * name : getSlotNames( gameTypes[i] ) ) {
            if ( System::IsFile( System::concatPath( directory, name + extension ) ) ) {
                hasSave[i] = true;
                break;
            }
        }
    }

    int gameType = TYPE_STANDARD;
    if ( hasSave[1] || hasSave[2] ) {
        const CursorRestorer cursor( true, Cursor::POINTER );
        fheroes2::ButtonGroup modes( { labels[0], labels[1], labels[2], _( "Cancel" ) } );
        fheroes2::StandardWindow window( modes, true, 0 );
        for ( size_t i = 0; i < gameTypes.size(); ++i ) {
            if ( !hasSave[i] ) {
                modes.button( i ).disable();
            }
        }
        window.renderSymmetricButtons( modes, 0, true );
        window.render();
        gameType = 0;
        LocalEvent & events = LocalEvent::Get();
        while ( gameType == 0 && events.HandleEvents() ) {
            modes.drawOnState( events );
            if ( HotKeyPressEvent( HotKeyEvent::DEFAULT_CANCEL ) || events.MouseClickLeft( modes.button( gameTypes.size() ).area() ) ) {
                break;
            }
            for ( size_t i = 0; i < gameTypes.size(); ++i ) {
                if ( hasSave[i] && events.MouseClickLeft( modes.button( i ).area() ) ) {
                    gameType = gameTypes[i];
                    break;
                }
            }
        }
        if ( gameType == 0 ) {
            return fheroes2::GameMode::MAIN_MENU;
        }
    }

    Settings::Get().SetGameType( gameType );
    const std::string path = Dialog::SelectFileLoad();
    if ( path.empty() ) {
        return fheroes2::GameMode::MAIN_MENU;
    }
    const auto result = Game::Load( path );
    if ( result == fheroes2::GameMode::START_GAME ) {
        std::printf( "fheroes2 RV32 loaded save %s\n", path.c_str() );
    }
    return result == fheroes2::GameMode::CANCEL ? fheroes2::GameMode::MAIN_MENU : result;
}

bool Dialog::SelectResolution()
{
    return false;
}
