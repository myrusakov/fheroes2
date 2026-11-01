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

namespace Logging
{
    std::string GetTimeString()
    {
        return {};
    }

    int getDebugLevel()
    {
        return 0;
    }

    void setDebugLevel( const int ) {}

    bool isTextSupportModeEnabled()
    {
        return false;
    }

    void setTextSupportMode( const bool ) {}
}

bool IS_DEBUG( const int, const int )
{
    return false;
}
