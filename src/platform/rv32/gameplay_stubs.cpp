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
#include <string>
#include <utility>

#include "audio.h"
#include "audio_manager.h"
#include "cursor.h"
#include "dialog.h"
#include "dialog_resolution.h"
#include "game_io.h"
#include "icn.h"
#include "localevent.h"
#include "maps_fileinfo.h"
#include "mus.h"
#include "screen.h"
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

int AudioManager::PlaySound( const int )
{
    return -1;
}

void AudioManager::PlayMusicAsync( const int, const Music::PlaybackMode ) {}

void AudioManager::PlaySoundAsync( const int ) {}

AudioManager::MusicRestorer::MusicRestorer()
    : _music( MUS::UNKNOWN )
{}

AudioManager::MusicRestorer::~MusicRestorer() = default;

bool AudioManager::isExternalMusicFileAvailable( const int )
{
    return false;
}

void AudioManager::PlayMusic( const int, const Music::PlaybackMode ) {}

void AudioManager::ResetAudio() {}

void AudioManager::PlayCurrentMusic() {}

bool Audio::isValid()
{
    return false;
}

bool Mixer::isPlaying( const int )
{
    return false;
}

void Mixer::setVolume( const int ) {}

bool Music::isPlaying()
{
    return false;
}

void Music::setVolume( const int ) {}

namespace
{
    constexpr std::array<const char *, 6> saveNames{ "SLOT1", "SLOT2", "SLOT3", "SLOT4", "QUICKSAV", "RV32SAVE" };
    constexpr size_t writableSlotCount = 4;
    constexpr int firstSlotAction = 100;

    std::string selectSaveSlot( const bool saving )
    {
        const CursorRestorer cursor( true, Cursor::POINTER );
        const std::string directory = Game::GetSaveDir();
        const std::string extension = Game::GetSaveFileExtension();
        const size_t slotCount = saving ? writableSlotCount : saveNames.size();

        std::array<std::string, saveNames.size()> paths;
        std::array<Maps::FileInfo, saveNames.size()> saveInfo;
        std::array<bool, saveNames.size()> exists{};
        std::array<bool, saveNames.size()> valid{};
        bool anyValid = false;
        for ( size_t i = 0; i < slotCount; ++i ) {
            paths[i] = System::concatPath( directory, std::string( saveNames[i] ) + extension );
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
                label = i == writableSlotCount ? _( "Quick Save" ) : _( "Previous RV32 Save" );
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

bool Dialog::SelectResolution()
{
    return false;
}
