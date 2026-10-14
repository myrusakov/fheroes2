/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2021 - 2025                                             *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#pragma once

#include <cstdint>

#if !defined( FHEROES2_PLATFORM_RV32 )
#include <chrono>
#endif

namespace fheroes2
{
#if defined( FHEROES2_PLATFORM_RV32 )
    uint64_t getMonotonicTimeUs();
#endif

    // IMPORTANT!!! According to https://en.cppreference.com/w/cpp/chrono/high_resolution_clock we should never use high_resolution_clock for time internal measurements
    // because for high_resolution_clock the time may go backwards.

    class Time
    {
    public:
        Time()
        {
            reset();
        }

        void reset()
        {
#if defined( FHEROES2_PLATFORM_RV32 )
            _startTimeUs = getMonotonicTimeUs();
#else
            _startTime = std::chrono::steady_clock::now();
#endif
        }

        // Returns time in seconds.
        double getS() const
        {
#if defined( FHEROES2_PLATFORM_RV32 )
            return static_cast<double>( getMonotonicTimeUs() - _startTimeUs ) / 1000000.0;
#else
            const std::chrono::duration<double> time = std::chrono::steady_clock::now() - _startTime;
            return time.count();
#endif
        }

        // Returns rounded time in milliseconds.
        uint64_t getMs() const
        {
#if defined( FHEROES2_PLATFORM_RV32 )
            return ( getMonotonicTimeUs() - _startTimeUs ) / 1000U;
#else
            const auto time = std::chrono::duration_cast<std::chrono::milliseconds>( std::chrono::steady_clock::now() - _startTime );
            return time.count();
#endif
        }

    private:
#if defined( FHEROES2_PLATFORM_RV32 )
        uint64_t _startTimeUs{ 0 };
#else
        std::chrono::time_point<std::chrono::steady_clock> _startTime;
#endif
    };

    class TimeDelay
    {
    public:
        TimeDelay() = delete;

        explicit TimeDelay( const uint64_t delayMs )
            : _delayMs( delayMs )
        {
            reset();
        }

        void setDelay( const uint64_t delayMs )
        {
            _delayMs = delayMs;
        }

        uint64_t getDelay() const
        {
            return _delayMs;
        }

        bool isPassed() const
        {
            return isPassed( _delayMs );
        }

        bool isPassed( const uint64_t delayMs ) const
        {
#if defined( FHEROES2_PLATFORM_RV32 )
            return getMonotonicTimeUs() - _prevTimeUs >= delayMs * 1000U;
#else
            const auto time = std::chrono::duration_cast<std::chrono::milliseconds>( std::chrono::steady_clock::now() - _prevTime );
            const uint64_t passedMs = time.count();
            return passedMs >= delayMs;
#endif
        }

        // Reset delay by starting the count from the current time.
        void reset()
        {
#if defined( FHEROES2_PLATFORM_RV32 )
            _prevTimeUs = getMonotonicTimeUs();
#else
            _prevTime = std::chrono::steady_clock::now();
#endif
        }

        // Explicitly set delay to passed state. Can be used in cases when first call of isPassed() must return true.
        void pass()
        {
#if defined( FHEROES2_PLATFORM_RV32 )
            _prevTimeUs = getMonotonicTimeUs() - 2U * _delayMs * 1000U;
#else
            _prevTime = std::chrono::steady_clock::now() - std::chrono::milliseconds( 2 * _delayMs );
#endif
        }

    private:
#if defined( FHEROES2_PLATFORM_RV32 )
        uint64_t _prevTimeUs{ 0 };
#else
        std::chrono::time_point<std::chrono::steady_clock> _prevTime;
#endif
        uint64_t _delayMs;
    };

    void delayforMs( const uint32_t delayMs );
}
