/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "timing.h"

#include <cstdint>

namespace
{
    constexpr uintptr_t timerCyclesLowRegister = 0x10001000U;
    constexpr uintptr_t timerCyclesHighRegister = 0x10001004U;
    constexpr uintptr_t timerTimeUsLowRegister = 0x10001008U;
    constexpr uintptr_t timerTimeUsHighRegister = 0x1000100CU;
    constexpr uintptr_t timerFrequencyLowRegister = 0x10001010U;
    constexpr uintptr_t timerFrequencyHighRegister = 0x10001014U;
    constexpr uintptr_t timerCompareLowRegister = 0x10001018U;
    constexpr uintptr_t timerCompareHighRegister = 0x1000101CU;

    constexpr uint32_t mstatusMachineInterruptEnable = 1U << 3U;
    constexpr uint32_t mieMachineTimerInterruptEnable = 1U << 7U;

    uint32_t readMmio32( const uintptr_t address )
    {
        return *reinterpret_cast<volatile const uint32_t *>( address );
    }

    void writeMmio32( const uintptr_t address, const uint32_t value )
    {
        *reinterpret_cast<volatile uint32_t *>( address ) = value;
    }

    uint64_t readMmio64( const uintptr_t lowAddress, const uintptr_t highAddress )
    {
        uint32_t highBefore = 0;
        uint32_t low = 0;
        uint32_t highAfter = 0;

        do {
            highBefore = readMmio32( highAddress );
            low = readMmio32( lowAddress );
            highAfter = readMmio32( highAddress );
        } while ( highBefore != highAfter );

        return ( static_cast<uint64_t>( highAfter ) << 32U ) | low;
    }

    void setTimerCompare( const uint64_t value )
    {
        // Keep the compare value safely in the future while replacing both
        // halves, otherwise an intermediate 64-bit value could fire early.
        writeMmio32( timerCompareLowRegister, UINT32_MAX );
        writeMmio32( timerCompareHighRegister, static_cast<uint32_t>( value >> 32U ) );
        writeMmio32( timerCompareLowRegister, static_cast<uint32_t>( value ) );
    }

    extern "C" void rv32TimerInterruptBody();
    extern "C" void rv32TimerInterruptHandler();

    __asm__( ".section .text.rv32_timer_interrupt_handler,\"ax\",@progbits\n"
             ".align 2\n"
             ".globl rv32TimerInterruptHandler\n"
             ".type rv32TimerInterruptHandler, @function\n"
             "rv32TimerInterruptHandler:\n"
             "  addi sp, sp, -64\n"
             "  sw ra, 0(sp)\n"
             "  sw t0, 4(sp)\n"
             "  sw t1, 8(sp)\n"
             "  sw t2, 12(sp)\n"
             "  sw t3, 16(sp)\n"
             "  sw t4, 20(sp)\n"
             "  sw t5, 24(sp)\n"
             "  sw t6, 28(sp)\n"
             "  sw a0, 32(sp)\n"
             "  sw a1, 36(sp)\n"
             "  sw a2, 40(sp)\n"
             "  sw a3, 44(sp)\n"
             "  sw a4, 48(sp)\n"
             "  sw a5, 52(sp)\n"
             "  sw a6, 56(sp)\n"
             "  sw a7, 60(sp)\n"
             "  call rv32TimerInterruptBody\n"
             "  lw ra, 0(sp)\n"
             "  lw t0, 4(sp)\n"
             "  lw t1, 8(sp)\n"
             "  lw t2, 12(sp)\n"
             "  lw t3, 16(sp)\n"
             "  lw t4, 20(sp)\n"
             "  lw t5, 24(sp)\n"
             "  lw t6, 28(sp)\n"
             "  lw a0, 32(sp)\n"
             "  lw a1, 36(sp)\n"
             "  lw a2, 40(sp)\n"
             "  lw a3, 44(sp)\n"
             "  lw a4, 48(sp)\n"
             "  lw a5, 52(sp)\n"
             "  lw a6, 56(sp)\n"
             "  lw a7, 60(sp)\n"
             "  addi sp, sp, 64\n"
             "  mret\n"
             ".size rv32TimerInterruptHandler, .-rv32TimerInterruptHandler\n" );

    void enableTimerInterrupts()
    {
        static bool initialized = false;
        if ( initialized ) {
            return;
        }

        const uint32_t handlerAddress = static_cast<uint32_t>( reinterpret_cast<uintptr_t>( rv32TimerInterruptHandler ) );
        __asm__ volatile( "csrw mtvec, %0" : : "r"( handlerAddress ) : "memory" );
        __asm__ volatile( "csrs mie, %0" : : "r"( mieMachineTimerInterruptEnable ) : "memory" );
        __asm__ volatile( "csrs mstatus, %0" : : "r"( mstatusMachineInterruptEnable ) : "memory" );
        initialized = true;
    }
}

extern "C" void rv32TimerInterruptBody()
{
    // Moving the compare point to infinity acknowledges the level-triggered
    // timer interrupt until the next delay arms it again.
    setTimerCompare( UINT64_MAX );
}

namespace fheroes2
{
    uint64_t getMonotonicTimeUs()
    {
        return readMmio64( timerTimeUsLowRegister, timerTimeUsHighRegister );
    }

    void delayforMs( const uint32_t delayMs )
    {
        if ( delayMs == 0U ) {
            return;
        }

        const uint64_t frequency = readMmio64( timerFrequencyLowRegister, timerFrequencyHighRegister );
        if ( frequency == 0U ) {
            // In unlimited mode virtual time is intentionally disabled.
            return;
        }

        const uint64_t delayCycles = ( frequency * delayMs + 999U ) / 1000U;
        const uint64_t endCycle = readMmio64( timerCyclesLowRegister, timerCyclesHighRegister ) + delayCycles;

        enableTimerInterrupts();
        setTimerCompare( endCycle );

        while ( readMmio64( timerCyclesLowRegister, timerCyclesHighRegister ) < endCycle ) {
            __asm__ volatile( "wfi" : : : "memory" );
        }
    }
}
