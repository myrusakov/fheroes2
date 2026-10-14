/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "dialog_selectscenario.h"
#include "game.h"
#include "maps_fileinfo.h"
#include "settings.h"

fheroes2::GameMode Game::SelectScenario( const uint8_t humanPlayerCount )
{
    MapsFileInfoList maps = Maps::getAllMapFileInfos( humanPlayerCount );
    const Maps::FileInfo * const selectedMap = Dialog::SelectScenario( maps, false );
    if ( selectedMap == nullptr ) {
        return fheroes2::GameMode::NEW_GAME;
    }

    // Player initialization belongs to the scenario setup milestone. For now
    // retain the selected original map without pulling the world/AI runtime in.
    Settings::Get().getCurrentMapInfo() = *selectedMap;
    return fheroes2::GameMode::START_GAME;
}
