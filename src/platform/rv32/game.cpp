/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "game.h"

#include <algorithm>
#include <cassert>
#include <string>
#include <vector>

#include "army.h"
#include "audio.h"
#include "audio_manager.h"
#include "castle.h"
#include "dialog.h"
#include "difficulty.h"
#include "game_auto_playtest.h"
#include "game_exit.h"
#include "game_hotkeys.h"
#include "game_interface.h"
#include "game_io.h"
#include "game_over.h"
#include "game_static.h"
#include "heroes.h"
#include "kingdom.h"
#include "m82.h"
#include "maps_fileinfo.h"
#include "mus.h"
#include "players.h"
#include "settings.h"
#include "tools.h"
#include "ui_language.h"
#include "world.h"

namespace
{
    std::string lastMapFileName;
    std::vector<Player> savedPlayers;
    uint32_t adventureMapAnimationIndex = 0U;
    bool displayFadeInPending = true;
    bool updateSoundsOnFocusUpdate = false;
}

int Game::getDifficulty()
{
    return Settings::Get().GameDifficulty();
}

void Game::LoadPlayers( const std::string & mapFileName, Players & players )
{
    if ( lastMapFileName != mapFileName || savedPlayers.size() != players.size() ) {
        return;
    }

    const auto newHumanCount = std::count_if( players.begin(), players.end(), []( const Player * player ) { return player->GetControl() == CONTROL_HUMAN; } );
    const auto savedHumanCount = std::count_if( savedPlayers.begin(), savedPlayers.end(), []( const Player & player ) { return player.GetControl() == CONTROL_HUMAN; } );

    if ( newHumanCount != savedHumanCount ) {
        return;
    }

    players.clear();

    for ( const Player & savedPlayer : savedPlayers ) {
        Player * player = new Player( savedPlayer.GetColor() );
        player->SetRace( savedPlayer.GetRace() );
        player->SetControl( savedPlayer.GetControl() );
        player->SetFriends( savedPlayer.GetFriends() );
        player->SetName( savedPlayer.GetName() );
        player->setHandicapStatus( savedPlayer.getHandicapStatus() );

        players.push_back( player );
        Players::Set( savedPlayer.GetColor(), player );
    }
}

void Game::saveDifficulty( const int difficulty )
{
    Settings::Get().SetGameDifficulty( difficulty );
}

void Game::SavePlayers( const std::string & mapFileName, const Players & players )
{
    lastMapFileName = mapFileName;
    savedPlayers.clear();

    for ( const Player * player : players ) {
        assert( player != nullptr );

        Player & savedPlayer = savedPlayers.emplace_back( player->GetColor() );
        savedPlayer.SetRace( player->GetRace() );
        savedPlayer.SetControl( player->GetControl() );
        savedPlayer.SetFriends( player->GetFriends() );
        savedPlayer.SetName( player->GetName() );
        savedPlayer.setHandicapStatus( player->getHandicapStatus() );
    }
}

uint32_t Game::GetRating()
{
    uint32_t rating = 50;

    switch ( Settings::Get().getCurrentMapInfo().difficulty ) {
    case Difficulty::NORMAL:
        rating += 20;
        break;
    case Difficulty::HARD:
        rating += 40;
        break;
    case Difficulty::EXPERT:
    case Difficulty::IMPOSSIBLE:
        rating += 80;
        break;
    default:
        break;
    }

    switch ( Game::getDifficulty() ) {
    case Difficulty::NORMAL:
        rating += 30;
        break;
    case Difficulty::HARD:
        rating += 50;
        break;
    case Difficulty::EXPERT:
        rating += 70;
        break;
    case Difficulty::IMPOSSIBLE:
        rating += 90;
        break;
    default:
        break;
    }

    return rating;
}

uint32_t Game::GetLostTownDays()
{
    return GameStatic::GetGameOverLostDays();
}

uint32_t Game::getAdventureMapAnimationIndex()
{
    return adventureMapAnimationIndex;
}

void Game::updateAdventureMapAnimationIndex()
{
    ++adventureMapAnimationIndex;
}

bool Game::validateDisplayFadeIn()
{
    const bool shouldFadeIn = displayFadeInPending;
    displayFadeInPending = false;
    return shouldFadeIn;
}

void Game::setDisplayFadeIn()
{
    displayFadeInPending = true;
}

bool Game::isFadeInNeeded()
{
    return displayFadeInPending;
}

uint32_t Game::GetWhirlpoolPercent()
{
    return GameStatic::GetLostOnWhirlpoolPercent();
}

PlayerColorsSet Game::GetKingdomColors()
{
    return Settings::Get().GetPlayers().GetColors();
}

PlayerColorsSet Game::GetActualKingdomColors()
{
    return Settings::Get().GetPlayers().GetActualColors();
}

void Game::PlayPickupSound()
{
    AudioManager::PlaySoundAsync( M82::PICKUP01 );
}

bool Game::UpdateSoundsOnFocusUpdate()
{
    return updateSoundsOnFocusUpdate;
}

void Game::SetUpdateSoundsOnFocusUpdate( const bool update )
{
    updateSoundsOnFocusUpdate = update;
}

void Game::EnvironmentSoundMixer() {}

void Game::restoreSoundsForCurrentFocus()
{
    AudioManager::stopSounds();
    if ( const Heroes * hero = Interface::GetFocusHeroes(); hero != nullptr && hero->GetIndex() >= 0 ) {
        AudioManager::PlayMusicAsync( MUS::FromGround( world.getTile( hero->GetIndex() ).GetGround() ), Music::PlaybackMode::RESUME_AND_PLAY_INFINITE );
    }
    else if ( const Castle * castle = Interface::GetFocusCastle() ) {
        AudioManager::PlayMusicAsync( MUS::FromGround( world.getTile( castle->GetIndex() ).GetGround() ), Music::PlaybackMode::RESUME_AND_PLAY_INFINITE );
    }
}

bool Game::isCampaign()
{
    return Settings::Get().isCampaignGameType();
}

fheroes2::GameMode Game::processExitEvent()
{
    return fheroes2::GameMode::QUIT_GAME;
}

std::string Game::formatMonsterCount( const uint32_t count, const bool isDetailedView, const bool abbreviateNumber )
{
    if ( isDetailedView ) {
        return abbreviateNumber ? fheroes2::abbreviateNumber( count ) : std::to_string( count );
    }

    return Army::SizeString( count );
}

fheroes2::AutoPlaytest & fheroes2::AutoPlaytest::instance()
{
    static AutoPlaytest playtest;
    return playtest;
}
