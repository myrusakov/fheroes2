/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "screen.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "image_palette.h"
#include "math_tools.h"

namespace
{
    constexpr uintptr_t displayWidthRegister = 0x10002000U;
    constexpr uintptr_t displayHeightRegister = 0x10002004U;
    constexpr uintptr_t displayStrideRegister = 0x10002008U;
    constexpr uintptr_t displayFormatRegister = 0x1000200CU;
    constexpr uintptr_t displayFramebufferBaseRegister = 0x10002010U;
    constexpr uintptr_t displayPaletteBaseRegister = 0x10002014U;
    constexpr uintptr_t displayPresentRegister = 0x10002018U;

    constexpr uintptr_t blitterSourceRegister = 0x10005000U;
    constexpr uintptr_t blitterDestinationRegister = 0x10005004U;
    constexpr uintptr_t blitterSourceStrideRegister = 0x10005008U;
    constexpr uintptr_t blitterDestinationStrideRegister = 0x1000500CU;
    constexpr uintptr_t blitterWidthRegister = 0x10005010U;
    constexpr uintptr_t blitterHeightRegister = 0x10005014U;
    constexpr uintptr_t blitterCommandRegister = 0x10005020U;
    constexpr uintptr_t blitterStatusRegister = 0x10005024U;

    constexpr uint32_t displayFormatIndexed8 = 1U;
    constexpr uint32_t blitterCommandCopy = 2U;
    constexpr uint32_t blitterStatusBusy = 1U;

    volatile uint32_t & mmio32( const uintptr_t address )
    {
        return *reinterpret_cast<volatile uint32_t *>( address );
    }

    uint32_t readMmio32( const uintptr_t address )
    {
        return *reinterpret_cast<volatile const uint32_t *>( address );
    }

    void waitForBlitter()
    {
        while ( ( readMmio32( blitterStatusRegister ) & blitterStatusBusy ) != 0U ) {
        }
    }

    std::vector<uint8_t> standardPaletteIndexes()
    {
        std::vector<uint8_t> indexes( fheroes2::paletteSize );
        for ( uint32_t i = 0; i < fheroes2::paletteSize; ++i ) {
            indexes[i] = static_cast<uint8_t>( i );
        }
        return indexes;
    }

    const fheroes2::RGB * defaultPalette( const bool forceUpdate = false )
    {
        static std::array<fheroes2::RGB, fheroes2::paletteSize> palette;
        static bool initialized = false;

        if ( forceUpdate || !initialized ) {
            palette = fheroes2::getNormalizedRGBGamePalette();
            initialized = true;
        }

        return palette.data();
    }

    const fheroes2::RGB * currentPalette = defaultPalette();

    bool clipToDisplay( fheroes2::Rect & roi, const int32_t width, const int32_t height )
    {
        if ( roi.width <= 0 || roi.height <= 0 || roi.x >= width || roi.y >= height ) {
            return false;
        }

        if ( roi.x < 0 ) {
            roi.width += roi.x;
            roi.x = 0;
        }
        if ( roi.y < 0 ) {
            roi.height += roi.y;
            roi.y = 0;
        }

        roi.width = std::min( roi.width, width - roi.x );
        roi.height = std::min( roi.height, height - roi.y );
        return roi.width > 0 && roi.height > 0;
    }

    class Rv32Cursor final : public fheroes2::Cursor
    {
    public:
        static Rv32Cursor * create()
        {
            auto * result = new Rv32Cursor;
            result->forceSoftwareEmulation();
            return result;
        }
    };

    class Rv32RenderEngine final : public fheroes2::BaseRenderEngine
    {
    public:
        static Rv32RenderEngine * create()
        {
            return new Rv32RenderEngine;
        }

        std::vector<fheroes2::ResolutionInfo> getAvailableResolutions() const override
        {
            return { { static_cast<int32_t>( readMmio32( displayWidthRegister ) ), static_cast<int32_t>( readMmio32( displayHeightRegister ) ) } };
        }

        fheroes2::Rect getActiveWindowROI() const override
        {
            return { 0, 0, static_cast<int32_t>( readMmio32( displayWidthRegister ) ), static_cast<int32_t>( readMmio32( displayHeightRegister ) ) };
        }

        fheroes2::Size getCurrentScreenResolution() const override
        {
            return { static_cast<int32_t>( readMmio32( displayWidthRegister ) ), static_cast<int32_t>( readMmio32( displayHeightRegister ) ) };
        }

    protected:
        bool allocate( fheroes2::ResolutionInfo & info, bool ) override
        {
            const uint32_t width = readMmio32( displayWidthRegister );
            const uint32_t height = readMmio32( displayHeightRegister );
            if ( width == 0U || height == 0U || readMmio32( displayFormatRegister ) != displayFormatIndexed8 ) {
                return false;
            }

            info = { static_cast<int32_t>( width ), static_cast<int32_t>( height ) };
            return true;
        }

        void render( const fheroes2::Display & display, const fheroes2::Rect & roi ) override
        {
            const uint32_t destinationStride = readMmio32( displayStrideRegister );
            const uintptr_t framebuffer = readMmio32( displayFramebufferBaseRegister );
            const uintptr_t source = reinterpret_cast<uintptr_t>( display.image() + static_cast<size_t>( roi.y ) * display.width() + roi.x );
            const uintptr_t destination = framebuffer + static_cast<uint32_t>( roi.y ) * destinationStride + static_cast<uint32_t>( roi.x );

            waitForBlitter();
            mmio32( blitterSourceRegister ) = source;
            mmio32( blitterDestinationRegister ) = destination;
            mmio32( blitterSourceStrideRegister ) = static_cast<uint32_t>( display.width() );
            mmio32( blitterDestinationStrideRegister ) = destinationStride;
            mmio32( blitterWidthRegister ) = static_cast<uint32_t>( roi.width );
            mmio32( blitterHeightRegister ) = static_cast<uint32_t>( roi.height );
            mmio32( blitterCommandRegister ) = blitterCommandCopy;
            waitForBlitter();

            mmio32( displayPresentRegister ) = 1U;
        }

        bool isMouseCursorActive() const override
        {
            return true;
        }

        void updatePalette( const std::vector<uint8_t> & colorIds ) override
        {
            const uintptr_t paletteBase = readMmio32( displayPaletteBaseRegister );
            const size_t count = std::min( colorIds.size(), fheroes2::paletteSize );

            for ( size_t i = 0; i < count; ++i ) {
                mmio32( paletteBase + i * sizeof( uint32_t ) ) = currentPalette[colorIds[i]].getBGRX();
            }
        }
    };
}

namespace fheroes2
{
    void BaseRenderEngine::linkRenderSurface( uint8_t * surface ) const
    {
        Display::instance().linkRenderSurface( surface );
    }

    Display::Display()
        : _engine( Rv32RenderEngine::create() )
        , _cursor( Rv32Cursor::create() )
    {
        _disableTransformLayer();
    }

    void Display::resize( const int32_t width_, const int32_t height_ )
    {
        assert( width_ == width() && height_ == height() );
        (void)width_;
        (void)height_;
    }

    void Display::setResolution( ResolutionInfo info )
    {
        if ( width() > 0 && height() > 0 && info.gameWidth == width() && info.gameHeight == height() && info.screenWidth == _screenSize.width
             && info.screenHeight == _screenSize.height ) {
            return;
        }

        _engine->clear();
        _prevRoi = {};

        if ( !_engine->allocate( info, _engine->isFullScreen() ) ) {
            clear();
        }

        Image::resize( info.gameWidth, info.gameHeight );
        Image::reset();
        _screenSize = { info.screenWidth, info.screenHeight };
    }

    void Display::resetRenderer()
    {
        _engine->clear();
        _prevRoi = {};

        ResolutionInfo info( width(), height(), _screenSize.width, _screenSize.height );
        if ( !_engine->allocate( info, _engine->isFullScreen() ) ) {
            clear();
        }
    }

    void Display::setWindowPos( const Point point )
    {
        _engine->setWindowPos( point );
    }

    Display & Display::instance()
    {
        static Display display;
        return display;
    }

    void Display::render( const Rect & roi )
    {
        Rect temp( roi );
        if ( !clipToDisplay( temp, width(), height() ) ) {
            return;
        }

        if ( _cursor->isVisible() && _cursor->isSoftwareEmulation() && !_cursor->_image.empty() ) {
            const Sprite & cursorImage = _cursor->_image;
            Rect cursorRoi( cursorImage.x(), cursorImage.y(), cursorImage.width(), cursorImage.height() );

            if ( _cursor->_keepInScreenArea ) {
                cursorRoi.x = std::clamp<int32_t>( cursorRoi.x, 0, width() - cursorRoi.width );
                cursorRoi.y = std::clamp<int32_t>( cursorRoi.y, 0, height() - cursorRoi.height );
            }

            const Sprite backup = Crop( *this, cursorRoi.x, cursorRoi.y, cursorRoi.width, cursorRoi.height );
            Blit( cursorImage, 0, 0, *this, cursorRoi.x, cursorRoi.y, cursorRoi.width, cursorRoi.height );

            if ( !backup.empty() && clipToDisplay( cursorRoi, width(), height() ) ) {
                temp = getBoundaryRect( temp, cursorRoi );
            }

            _renderFrame( temp );
            if ( _postprocessing ) {
                _postprocessing();
            }

            Copy( backup, 0, 0, *this, backup.x(), backup.y(), backup.width(), backup.height() );
        }
        else {
            _renderFrame( temp );
            if ( _postprocessing ) {
                _postprocessing();
            }
        }

        _prevRoi = temp;
    }

    void Display::updateNextRenderRoi( const Rect & roi )
    {
        _prevRoi = getBoundaryRect( _prevRoi, roi );
        clipToDisplay( _prevRoi, width(), height() );
    }

    void Display::_renderFrame( const Rect & roi ) const
    {
        bool updateImage = true;
        if ( _preprocessing ) {
            std::vector<uint8_t> palette;
            if ( _preprocessing( palette ) ) {
                _engine->updatePalette( palette );
                updateImage = _renderSurface == nullptr;
                if ( updateImage ) {
                    _engine->render( *this, { 0, 0, width(), height() } );
                    return;
                }
            }
        }

        if ( updateImage ) {
            _engine->render( *this, getBoundaryRect( roi, _prevRoi ) );
        }
    }

    uint8_t * Display::image()
    {
        return _renderSurface != nullptr ? _renderSurface : Image::image();
    }

    const uint8_t * Display::image() const
    {
        return _renderSurface != nullptr ? _renderSurface : Image::image();
    }

    void Display::release()
    {
        _preprocessing = nullptr;
        _postprocessing = nullptr;
        _cursor.reset();
        _engine->clear();
        _engine.reset();
        clear();
        _renderSurface = nullptr;
        _prevRoi = {};
    }

    void Display::changePalette( const RGB * palette, const bool forceDefaultPaletteUpdate ) const
    {
        if ( currentPalette == palette || ( palette == nullptr && !forceDefaultPaletteUpdate && currentPalette == defaultPalette() ) ) {
            return;
        }

        currentPalette = palette == nullptr ? defaultPalette( forceDefaultPaletteUpdate ) : palette;
        _engine->updatePalette( standardPaletteIndexes() );
    }

    bool Cursor::isFocusActive()
    {
        return engine().isMouseCursorActive();
    }

    BaseRenderEngine & engine()
    {
        const Display & display = Display::instance();
        assert( display._engine );
        return *display._engine;
    }

    Cursor & cursor()
    {
        const Display & display = Display::instance();
        assert( display._cursor );
        return *display._cursor;
    }
}
