/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "ai_personality.h"
#include "ai_planner.h"
#include "skill.h"

AI::Personality AI::getRandomPersonality()
{
    // Scenario setup only needs a valid initial personality. The gameplay
    // random generator is introduced together with world initialization.
    return Personality::WARRIOR;
}

AI::Planner & AI::Planner::Get()
{
    static Planner planner;
    return planner;
}

void AI::Planner::revealFog( const Maps::Tile &, const Kingdom & ) {}

void AI::Planner::HeroesBeginMovement( Heroes & ) {}

void AI::Planner::HeroesActionNewPosition( Heroes & ) {}

Skill::Secondary AI::Planner::pickSecondarySkill( const Heroes &, const Skill::Secondary & left, const Skill::Secondary & right )
{
    return left.isValid() ? left : right;
}
