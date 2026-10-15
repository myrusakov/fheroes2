/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "audio_manager.h"
#include "castle.h"
#include "dialog.h"
#include "game_interface.h"
#include "heroes.h"
#include "heroes_base.h"
#include "mp2.h"
#include "mus.h"
#include "skill.h"
#include "spell_book.h"
#include "ui_dialog.h"
#include "world.h"

int AudioManager::PlaySound( const int )
{
    return -1;
}

void AudioManager::PlayMusicAsync( const int, const Music::PlaybackMode ) {}

void AudioManager::PlaySoundAsync( const int ) {}

int MUS::FromGround( const int )
{
    return MUS::UNKNOWN;
}

void Dialog::ArtifactSetAssembled( const ArtifactSetData & ) {}

int Dialog::LevelUpSelectSkill( const std::string &, const int, const Skill::Secondary & first, const Skill::Secondary & second, Heroes & )
{
    return first.isValid() ? first.Skill() : second.Skill();
}

int fheroes2::showStandardTextMessage( std::string, std::string, const int buttons, const std::vector<const DialogElement *> & )
{
    if ( ( buttons & Dialog::YES ) != 0 ) {
        return Dialog::YES;
    }

    return ( buttons & Dialog::OK ) != 0 ? Dialog::OK : Dialog::ZERO;
}

void Heroes::ScoutRadar() const
{
    Interface::AdventureMap::Get().setRedraw( Interface::REDRAW_RADAR );
}

void Heroes::Action( const int tileIndex )
{
    const MP2::MapObjectType objectType = world.getTile( tileIndex ).getMainObjectType( tileIndex != GetIndex() );
    const bool isActionObject = isShipMaster() ? MP2::isWaterActionObject( objectType ) : MP2::isInGameActionObject( objectType );

    if ( isActionObject || objectType == MP2::OBJ_EVENT ) {
        SetMove( false );
        ShowPath( false );
        SetModes( ACTION );
    }
}

void SpellBook::resetState()
{
    _startSpellIndex = 0;
    _spellFilter = Filter::ADVN;
}

void Dialog::QuickInfoAtPosition( const Castle &, const fheroes2::Point & ) {}

void Dialog::QuickInfoAtPosition( const HeroBase &, const fheroes2::Point & ) {}

void Dialog::QuickInfo( const Maps::Tile & ) {}

void Dialog::QuickInfo( const Castle & ) {}

void Dialog::QuickInfo( const HeroBase &, const std::optional<bool> ) {}
