/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                             *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "agg.h"
#include "audio.h"
#include "audio_manager.h"
#include "audio_pcm.h"
#include "m82.h"
#include "mus.h"
#include "settings.h"
#include "system.h"

namespace
{
    std::vector<uint8_t> effectSamples;
    std::vector<uint8_t> musicSamples;
    int currentTrack = MUS::UNKNOWN;
    Music::PlaybackMode currentMode = Music::PlaybackMode::PLAY_ONCE;

    std::string trackPath( const int track )
    {
        if ( track <= MUS::DATATRACK || track >= MUS::UNKNOWN ) {
            return {};
        }
        return "/music/" + MUS::getFileName( track, MUS::ExternalMusicNamingScheme::WIN_VERSION, ".pcm" );
    }
}

bool Audio::isValid()
{
    return rv32_audio_present();
}

int AudioManager::PlaySound( const int sound )
{
    const int volume = Settings::Get().SoundVolume() * 10;
    if ( volume == 0 || sound == M82::UNKNOWN || !Audio::isValid() ) {
        return -1;
    }
    auto samples = AGG::getDataFromAggFile( M82::GetString( sound ), false );
    if ( samples.empty() || samples.size() > RV32_AUDIO_MAX_BYTES ) {
        return -1;
    }
    rv32_audio_stop( RV32_AUDIO_EFFECT );
    effectSamples.swap( samples );
    rv32_audio_play( RV32_AUDIO_EFFECT, effectSamples.data(), static_cast<uint32_t>( effectSamples.size() ), 22050, volume, false );
    return RV32_AUDIO_EFFECT;
}

void AudioManager::PlaySoundAsync( const int sound )
{
    PlaySound( sound );
}

void AudioManager::stopSounds()
{
    if ( Audio::isValid() ) {
        rv32_audio_stop( RV32_AUDIO_EFFECT );
    }
    effectSamples.clear();
}

bool Mixer::isPlaying( const int channel )
{
    return ( channel == -1 || channel == RV32_AUDIO_EFFECT ) && Audio::isValid() && rv32_audio_playing( RV32_AUDIO_EFFECT );
}

void Mixer::setVolume( const int volume )
{
    if ( volume == 0 ) {
        AudioManager::stopSounds();
    }
}

bool AudioManager::isExternalMusicFileAvailable( const int track )
{
    const std::string path = trackPath( track );
    return !path.empty() && System::IsFile( path );
}

void AudioManager::PlayMusic( const int track, const Music::PlaybackMode mode )
{
    const int volume = Settings::Get().MusicVolume() * 10;
    if ( volume == 0 || !Audio::isValid() ) {
        return;
    }
    if ( track == currentTrack && mode == Music::PlaybackMode::RESUME_AND_PLAY_INFINITE && Music::isPlaying() ) {
        return;
    }
    const std::string path = trackPath( track );
    if ( path.empty() ) {
        return;
    }
    std::FILE * const file = std::fopen( path.c_str(), "rb" );
    if ( file == nullptr ) {
        return;
    }

    const bool seeked = std::fseek( file, 0, SEEK_END ) == 0;
    const long size = seeked ? std::ftell( file ) : -1;
    std::vector<uint8_t> samples;
    if ( size > 0 && size <= RV32_AUDIO_MAX_BYTES && std::fseek( file, 0, SEEK_SET ) == 0 ) {
        samples.resize( static_cast<size_t>( size ) );
        if ( std::fread( samples.data(), 1, samples.size(), file ) != samples.size() ) {
            samples.clear();
        }
    }
    std::fclose( file );
    if ( samples.empty() ) {
        return;
    }

    rv32_audio_stop( RV32_AUDIO_MUSIC );
    musicSamples.swap( samples );
    rv32_audio_play( RV32_AUDIO_MUSIC, musicSamples.data(), static_cast<uint32_t>( musicSamples.size() ), 8000, volume, mode != Music::PlaybackMode::PLAY_ONCE );
    currentTrack = track;
    currentMode = mode;
}

void AudioManager::PlayMusicAsync( const int track, const Music::PlaybackMode mode )
{
    PlayMusic( track, mode );
}

void AudioManager::PlayCurrentMusic()
{
    PlayMusic( currentTrack, Music::PlaybackMode::RESUME_AND_PLAY_INFINITE );
}

void AudioManager::ResetAudio()
{
    stopSounds();
    if ( Audio::isValid() ) {
        rv32_audio_stop( RV32_AUDIO_MUSIC );
    }
    currentTrack = MUS::UNKNOWN;
    musicSamples.clear();
}

AudioManager::MusicRestorer::MusicRestorer()
    : _music( currentTrack )
{}

AudioManager::MusicRestorer::~MusicRestorer()
{
    PlayMusic( _music, Music::PlaybackMode::RESUME_AND_PLAY_INFINITE );
}

bool Music::isPlaying()
{
    return Audio::isValid() && rv32_audio_playing( RV32_AUDIO_MUSIC );
}

void Music::setVolume( const int volume )
{
    if ( !Audio::isValid() || currentTrack == MUS::UNKNOWN ) {
        return;
    }
    if ( volume == 0 ) {
        rv32_audio_stop( RV32_AUDIO_MUSIC );
    }
    else if ( !musicSamples.empty() ) {
        rv32_audio_play( RV32_AUDIO_MUSIC, musicSamples.data(), static_cast<uint32_t>( musicSamples.size() ), 8000, volume,
                         currentMode != PlaybackMode::PLAY_ONCE );
    }
}
