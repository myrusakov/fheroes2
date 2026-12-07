/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <algorithm>
#include <array>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "cursor.h"
#include "dialog.h"
#include "dialog_resolution.h"
#include "dir.h"
#include "game.h"
#include "game_assets.h"
#include "game_hotkeys.h"
#include "game_io.h"
#include "game_mode.h"
#include "icn.h"
#include "interface_list.h"
#include "localevent.h"
#include "maps_fileinfo.h"
#include "screen.h"
#include "settings.h"
#include "system.h"
#include "tools.h"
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
    constexpr int32_t writableSlotCount = 1004;
    constexpr int32_t quickSaveSlot = writableSlotCount + 1;
    constexpr int32_t specialSaveSlot = writableSlotCount + 2;

    const char * getSpecialSaveName( const int gameType )
    {
        if ( gameType & Game::TYPE_CAMPAIGN ) {
            return "COMPLETE";
        }
        if ( gameType & Game::TYPE_HOTSEAT ) {
            return "AUTOSAVE";
        }
        return "RV32SAVE";
    }

    int32_t getSlotNumber( const std::string & path, const std::string_view extension, const std::string_view specialName )
    {
        const std::string filename = StringUpper( System::GetFileName( path ) );
        const auto dot = filename.rfind( '.' );
        if ( dot == std::string::npos || std::string_view( filename ).substr( dot ) != extension ) {
            return 0;
        }

        const std::string_view stem( filename.data(), dot );
        if ( stem == "QUICKSAV" ) {
            return quickSaveSlot;
        }
        if ( stem == specialName ) {
            return specialSaveSlot;
        }
        if ( stem.size() < 5 || stem.size() > 8 || stem.substr( 0, 4 ) != "SLOT" || stem[4] == '0' ) {
            return 0;
        }

        int32_t number = 0;
        for ( const char digit : stem.substr( 4 ) ) {
            if ( digit < '0' || digit > '9' ) {
                return 0;
            }
            number = number * 10 + digit - '0';
        }
        return number <= writableSlotCount ? number : 0;
    }

    ListFiles readSaveFiles()
    {
        ListFiles files;
        files.ReadDir( Game::GetSaveDir(), "" );
        return files;
    }

    struct SaveSlot
    {
        int32_t number;
        std::string path{};
        mutable std::optional<std::string> description{};
        mutable bool readable{ false };

        const std::string & getDescription() const
        {
            if ( !description ) {
                Maps::FileInfo info;
                readable = !path.empty() && Game::LoadSAV2FileInfo( path, info );
                if ( readable ) {
                    description = info.name + " (" + std::to_string( info.worldMonth ) + "/" + std::to_string( info.worldWeek ) + "/"
                                  + std::to_string( info.worldDay ) + ")";
                }
                else {
                    description = path.empty() ? _( "Empty" ) : _( "Unreadable" );
                }
            }

            return *description;
        }
    };

    class SaveSlotList final : public Interface::ListBox<SaveSlot>
    {
    public:
        SaveSlotList( const fheroes2::Rect & pane, std::vector<SaveSlot> & slots, const bool evil, const int gameType )
            : _background( fheroes2::Display::instance(), pane.x, pane.y, pane.width, pane.height )
            , _specialLabel( gameType & Game::TYPE_CAMPAIGN ? _( "Campaign Progress" )
                             : gameType & Game::TYPE_HOTSEAT ? _( "Auto Save" )
                                                           : _( "Previous RV32 Save" ) )
        {
            const int32_t scrollbarX = pane.x + pane.width - 16;
            const int icon = evil ? ICN::SCROLLE : ICN::SCROLL;
            SetScrollButtonUp( icon, 0, 1, { scrollbarX + 1, pane.y + 1 } );
            SetScrollButtonDn( icon, 2, 3, { scrollbarX + 1, pane.y + pane.height - 15 } );
            setScrollBarArea( { scrollbarX + 3, pane.y + 19, 10, pane.height - 38 } );
            setScrollBarImage( Assets::getImage( icon, 4 ) );
            SetAreaItems( { pane.x, pane.y, pane.width - 20, pane.height } );
            SetAreaMaxItems( pane.height / 20 );
            SetListContent( slots );
            updateScrollBarImage();
        }

        void RedrawItem( const SaveSlot & slot, const int32_t x, const int32_t y, const bool current ) override
        {
            auto & display = fheroes2::Display::instance();
            const auto font = current ? fheroes2::FontType::smallYellow() : fheroes2::FontType::smallWhite();
            std::string name = slot.number <= writableSlotCount ? std::string( _( "Slot" ) ) + " " + std::to_string( slot.number )
                               : slot.number == quickSaveSlot  ? _( "Quick Save" )
                                                               : _specialLabel;
            fheroes2::Text( std::move( name ), font ).draw( x + 6, y + 4, display );
            constexpr int32_t descriptionOffset = 126;
            fheroes2::Text value( slot.getDescription(), font );
            value.fitToOneRow( rtAreaItems.width - descriptionOffset - 4 );
            value.draw( x + descriptionOffset, y + 4, display );
        }

        void RedrawBackground( const fheroes2::Point & ) override
        {
            _background.restore();
        }

        void ActionCurrentUp() override {}
        void ActionCurrentDn() override {}
        void ActionListSingleClick( SaveSlot & ) override {}
        void ActionListPressRight( SaveSlot & ) override {}

        void ActionListDoubleClick( SaveSlot & ) override
        {
            _accepted = true;
        }

        bool takeAcceptance()
        {
            return std::exchange( _accepted, false );
        }

    private:
        fheroes2::ImageRestorer _background;
        const char * _specialLabel;
        bool _accepted{ false };
    };

    std::string selectSaveSlot( const bool saving, const ListFiles & files )
    {
        const CursorRestorer cursor( true, Cursor::POINTER );
        const std::string directory = Game::GetSaveDir();
        const std::string extension = Game::GetSaveFileExtension();
        const std::string uppercaseExtension = StringUpper( extension );
        const int gameType = Settings::Get().GameType();
        const char * specialName = getSpecialSaveName( gameType );

        std::vector<SaveSlot> slots;
        if ( saving ) {
            slots.reserve( writableSlotCount );
            for ( int32_t number = 1; number <= writableSlotCount; ++number ) {
                slots.push_back( { number } );
            }
        }

        for ( const std::string & file : files ) {
            const int32_t number = getSlotNumber( file, uppercaseExtension, specialName );
            if ( number == 0 ) {
                continue;
            }
            if ( !saving ) {
                slots.push_back( { number, file } );
            }
            else if ( number <= writableSlotCount ) {
                slots[static_cast<size_t>( number - 1 )].path = file;
            }
        }

        if ( slots.empty() ) {
            fheroes2::showStandardTextMessage( _( "Load Game" ), _( "No saved games to load." ), Dialog::OK );
            return {};
        }
        if ( !saving ) {
            std::sort( slots.begin(), slots.end(), []( const SaveSlot & left, const SaveSlot & right ) { return left.number < right.number; } );
        }

        fheroes2::StandardWindow dialog( 360, 302, true );
        const fheroes2::Rect & area = dialog.activeArea();
        fheroes2::Display & display = fheroes2::Display::instance();
        const fheroes2::Text title( saving ? _( "Select a slot to save" ) : _( "Select a saved game" ), fheroes2::FontType::normalYellow() );
        title.draw( area.x + ( area.width - title.width() ) / 2, area.y + 10, display );

        const fheroes2::Rect pane( area.x + 10, area.y + 32, area.width - 20, 220 );
        const bool evil = Settings::Get().isEvilInterfaceEnabled();
        dialog.renderScrollbarBackground( { pane.x + pane.width - 16, pane.y, 16, pane.height }, evil );
        SaveSlotList list( pane, slots, evil, gameType );
        if ( saving ) {
            const auto empty = std::find_if( slots.begin(), slots.end(), []( const SaveSlot & slot ) { return slot.path.empty(); } );
            if ( empty != slots.end() ) {
                list.SetCurrent( static_cast<size_t>( empty - slots.begin() ) );
            }
        }

        fheroes2::ButtonSprite okay;
        dialog.renderTextAdaptedButtonSprite( okay, saving ? _( "SAVE" ) : _( "LOAD" ), { 12, 10 }, fheroes2::StandardWindow::Padding::BOTTOM_LEFT );
        fheroes2::ButtonSprite cancel;
        dialog.renderTextAdaptedButtonSprite( cancel, _( "CANCEL" ), { 12, 10 }, fheroes2::StandardWindow::Padding::BOTTOM_RIGHT );
        fheroes2::ButtonSprite jump;
        if ( saving ) {
            dialog.renderTextAdaptedButtonSprite( jump, _( "GO TO SLOT" ), { 0, 10 }, fheroes2::StandardWindow::Padding::BOTTOM_CENTER );
        }

        const auto redraw = [&]( const fheroes2::Rect & roi ) {
            list.Redraw();
            if ( saving || list.GetCurrent().readable ) {
                okay.enable();
            }
            else {
                okay.disable();
            }
            okay.draw();
            cancel.draw();
            if ( saving ) {
                jump.draw();
            }
            display.render( roi );
        };
        redraw( { 0, 0, display.width(), display.height() } );

        LocalEvent & events = LocalEvent::Get();
        while ( events.HandleEvents() ) {
            okay.drawOnState( events.isMouseLeftButtonPressedAndHeldInArea( okay.area() ) );
            cancel.drawOnState( events.isMouseLeftButtonPressedAndHeldInArea( cancel.area() ) );
            if ( Game::HotKeyPressEvent( Game::HotKeyEvent::DEFAULT_CANCEL ) || events.MouseClickLeft( cancel.area() ) ) {
                break;
            }

            if ( saving ) {
                jump.drawOnState( events.isMouseLeftButtonPressedAndHeldInArea( jump.area() ) );
                if ( events.MouseClickLeft( jump.area() ) ) {
                    int32_t number = list.GetCurrent().number;
                    if ( Dialog::SelectCount( _( "Go to Slot" ), 1, writableSlotCount, number ) ) {
                        list.SetCurrent( static_cast<size_t>( number - 1 ) );
                    }
                    redraw( dialog.totalArea() );
                    continue;
                }
            }

            const bool listChanged = list.QueueEventProcessing();
            if ( list.takeAcceptance() || Game::HotKeyPressEvent( Game::HotKeyEvent::DEFAULT_OKAY ) || events.MouseClickLeft( okay.area() ) ) {
                const SaveSlot & slot = list.GetCurrent();
                if ( saving ) {
                    return slot.path.empty() ? System::concatPath( directory, "SLOT" + std::to_string( slot.number ) + extension ) : slot.path;
                }
                slot.getDescription();
                if ( slot.readable ) {
                    return slot.path;
                }
            }
            if ( listChanged || list.IsNeedRedraw() ) {
                redraw( dialog.totalArea() );
            }
        }

        return {};
    }
}

std::string Dialog::SelectFileSave()
{
    return selectSaveSlot( true, readSaveFiles() );
}

std::string Dialog::SelectFileLoad()
{
    return selectSaveSlot( false, readSaveFiles() );
}

fheroes2::GameMode Game::LoadGame()
{
    constexpr std::array<int, 3> gameTypes{ TYPE_STANDARD, TYPE_CAMPAIGN, TYPE_HOTSEAT };
    const std::array<const char *, 3> labels{ _( "STANDARD GAME" ), _( "CAMPAIGN GAME" ), _( "HOT SEAT" ) };
    const ListFiles files = readSaveFiles();
    std::array<bool, gameTypes.size()> hasSave{};
    for ( size_t i = 0; i < gameTypes.size(); ++i ) {
        const std::string extension = StringUpper( GetSaveFileExtension( gameTypes[i] ) );
        const std::string_view specialName = getSpecialSaveName( gameTypes[i] );
        hasSave[i] = std::any_of( files.begin(), files.end(),
                                  [&extension, specialName]( const std::string & file ) { return getSlotNumber( file, extension, specialName ) != 0; } );
    }

    int gameType = TYPE_STANDARD;
    if ( hasSave[1] || hasSave[2] ) {
        const CursorRestorer cursor( true, Cursor::POINTER );
        fheroes2::ButtonGroup modes( { labels[0], labels[1], labels[2], _( "CANCEL" ) } );
        fheroes2::StandardWindow window( modes, true, 0 );
        for ( size_t i = 0; i < gameTypes.size(); ++i ) {
            if ( !hasSave[i] ) {
                modes.button( i ).disable();
            }
        }
        window.renderSymmetricButtons( modes, 0, true );
        fheroes2::Display::instance().render();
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
    const std::string path = selectSaveSlot( false, files );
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
