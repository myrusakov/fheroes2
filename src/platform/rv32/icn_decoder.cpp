/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2020 - 2026                                             *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <cstdint>
#include <cstring>

#include "agg_file.h"
#include "image_tool.h"

namespace fheroes2
{
    // This is the platform-independent ICN decoder from engine/image_tool.cpp.
    // It is built separately because the rest of that desktop translation unit
    // depends on SDL image import and export functions.
    Sprite decodeICNSprite( const uint8_t * data, const uint8_t * dataEnd, const ICNHeader & icnHeader )
    {
        Sprite sprite( icnHeader.width, icnHeader.height, icnHeader.offsetX, icnHeader.offsetY );
        sprite.reset();

        uint8_t * imageTransform = sprite.transform();
        uint32_t posX = 0;
        bool noTransformLayer = true;
        const bool isMonochromatic = ( icnHeader.animationFrames & 0x20 ) != 0;

        if ( isMonochromatic ) {
            while ( data < dataEnd ) {
                if ( *data == 0 ) {
                    noTransformLayer = noTransformLayer && static_cast<int32_t>( posX ) >= icnHeader.width;
                    imageTransform += icnHeader.width;
                    posX = 0;
                    ++data;
                }
                else if ( *data < 0x80 ) {
                    const uint8_t pixelCount = *data;
                    std::memset( imageTransform + posX, 0, pixelCount );
                    ++data;
                    posX += pixelCount;
                }
                else if ( *data == 0x80 ) {
                    break;
                }
                else {
                    noTransformLayer = false;
                    posX += *data - 0x80;
                    ++data;
                }
            }
        }
        else {
            uint8_t * imageData = sprite.image();

            while ( data < dataEnd ) {
                if ( *data == 0 ) {
                    noTransformLayer = noTransformLayer && static_cast<int32_t>( posX ) >= icnHeader.width;
                    imageData += icnHeader.width;
                    imageTransform += icnHeader.width;
                    posX = 0;
                    ++data;
                }
                else if ( *data < 0x80 ) {
                    const uint8_t pixelCount = *data++;
                    if ( data + pixelCount > dataEnd ) {
                        break;
                    }

                    std::memcpy( imageData + posX, data, pixelCount );
                    std::memset( imageTransform + posX, 0, pixelCount );
                    data += pixelCount;
                    posX += pixelCount;
                }
                else if ( *data == 0x80 ) {
                    noTransformLayer = noTransformLayer && static_cast<int32_t>( posX ) >= icnHeader.width;
                    break;
                }
                else if ( *data < 0xC0 ) {
                    noTransformLayer = false;
                    posX += *data - 0x80;
                    ++data;
                }
                else if ( *data == 0xC0 ) {
                    noTransformLayer = false;
                    ++data;

                    const uint8_t transformValue = *data;
                    const uint32_t countValue = transformValue & 0x03;
                    const uint32_t pixelCount = countValue != 0 ? countValue : *( ++data );

                    if ( ( transformValue & 0x40 ) != 0 ) {
                        const uint8_t transformType = static_cast<uint8_t>( ( ( transformValue & 0x3C ) >> 2 ) + 2 );
                        if ( transformType < 16 ) {
                            std::memset( imageTransform + posX, transformType, pixelCount );
                        }
                    }

                    posX += pixelCount;
                    ++data;
                }
                else {
                    const uint32_t pixelCount = *data == 0xC1 ? *( ++data ) : *data - 0xC0;
                    ++data;
                    std::memset( imageData + posX, *data, pixelCount );
                    std::memset( imageTransform + posX, 0, pixelCount );
                    posX += pixelCount;
                    ++data;
                }
            }
        }

        if ( noTransformLayer ) {
            sprite._disableTransformLayer();
        }

        return sprite;
    }
}
