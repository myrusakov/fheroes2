/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <string>

#include "audio.h"
#include "audio_manager.h"
#include "dialog.h"
#include "dialog_resolution.h"
#include "mus.h"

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

std::string Dialog::SelectFileSave()
{
    return "/files/save/RV32SAVE.sav";
}

bool Dialog::SelectResolution()
{
    return false;
}
