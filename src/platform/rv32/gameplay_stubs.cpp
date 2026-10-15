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
#include "mus.h"
#include "skill.h"
#include "spell_book.h"
#include "ui_dialog.h"

int AudioManager::PlaySound( const int )
{
    return -1;
}

void AudioManager::PlayMusicAsync( const int, const Music::PlaybackMode ) {}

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

void Heroes::ScoutRadar() const {}

void SpellBook::resetState()
{
    _startSpellIndex = 0;
    _spellFilter = Filter::ADVN;
}

void Dialog::QuickInfoAtPosition( const Castle &, const fheroes2::Point & ) {}

void Dialog::QuickInfoAtPosition( const HeroBase &, const fheroes2::Point & ) {}

void Interface::AdventureMap::mouseCursorAreaClickLeft( const int32_t ) {}

void Interface::AdventureMap::mouseCursorAreaPressRight( const int32_t ) const {}

void Interface::AdventureMap::mouseCursorAreaLongPressLeft( const int32_t ) {}

void Interface::AdventureMap::updateCursor( const int32_t ) {}
