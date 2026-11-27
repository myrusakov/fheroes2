#pragma once

#include <cstdint>

namespace fheroes2::h2d
{
    struct EmbeddedImage
    {
        const char * name;
        int32_t width;
        int32_t height;
        int32_t x;
        int32_t y;
        bool singleLayer;
        const uint8_t * pixels;
    };

    extern const EmbeddedImage embeddedImages[];
}
