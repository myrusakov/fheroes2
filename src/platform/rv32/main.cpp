/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <cstdint>
#include <vector>

#include "agg.h"
#include "filesystem.h"
#include "settings.h"

namespace
{
    constexpr uintptr_t uartDataRegister = 0x10000000U;

    void writeToConsole( const char * text )
    {
        volatile uint32_t * const uart = reinterpret_cast<volatile uint32_t *>( uartDataRegister );
        while ( *text != '\0' ) {
            *uart = static_cast<uint8_t>( *text++ );
        }
    }

    int fail( const char * message )
    {
        writeToConsole( "fheroes2 RV32 bootstrap failed: " );
        writeToConsole( message );
        writeToConsole( "\n" );
        return 1;
    }
}

int main()
{
    writeToConsole( "fheroes2 RV32 bootstrap\n" );

    if ( rv32_filesystem_mount() != 0 ) {
        return fail( "FAT32 mount" );
    }

    Settings::Get().SetProgramPath( "/fheroes2" );

    const ListFiles archives = Settings::FindFiles( "data", ".agg", false );
    if ( archives.empty() ) {
        return fail( "HEROES2.AGG lookup" );
    }

    AGG::AGGInitializer resources;
    const std::vector<uint8_t> palette = AGG::getDataFromAggFile( "KB.PAL", false );
    if ( palette.size() != 256U * 3U ) {
        return fail( "original palette load" );
    }

    writeToConsole( "fheroes2 RV32 platform ready\n" );
    return 0;
}
