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
#include "difficulty.h"
#include "game_auto_playtest.h"
#include "game_hotkeys.h"
#include "game_static.h"
#include "maps_fileinfo.h"
#include "players.h"
#include "settings.h"
#include "tools.h"

namespace
{
    std::string lastMapFileName;
    std::vector<Player> savedPlayers;
    uint32_t adventureMapAnimationIndex = 0U;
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

bool Game::UpdateSoundsOnFocusUpdate()
{
    return false;
}

void Game::EnvironmentSoundMixer() {}

void Game::OpenCastleDialog( Castle &, const bool, const bool ) {}

void Game::OpenHeroesDialog( Heroes &, const bool, const bool, const bool ) {}

bool Game::HotKeyHoldEvent( const HotKeyEvent )
{
    return false;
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
