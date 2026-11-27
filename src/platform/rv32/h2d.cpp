#include "h2d.h"

#include <cstddef>
#include <cstring>
#include <utility>

#include "image.h"
#include "rv32_h2d.h"

bool fheroes2::h2d::readImage( const std::string & name, Sprite & image )
{
    for ( const EmbeddedImage * resource = embeddedImages; resource->name != nullptr; ++resource ) {
        if ( name != resource->name ) {
            continue;
        }

        Sprite decoded;
        if ( resource->singleLayer ) {
            decoded._disableTransformLayer();
        }
        decoded.resize( resource->width, resource->height );
        const size_t size = static_cast<size_t>( resource->width ) * resource->height;
        std::memcpy( decoded.image(), resource->pixels, size );
        if ( !resource->singleLayer ) {
            std::memcpy( decoded.transform(), resource->pixels + size, size );
        }
        decoded.setPosition( resource->x, resource->y );
        image = std::move( decoded );
        return true;
    }
    return false;
}
