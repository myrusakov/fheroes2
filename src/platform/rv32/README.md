# RV32 platform port

This directory contains only the platform-facing part of the bare-metal RV32
port. Game rules, menus and rendering remain in their original fheroes2 source
files.

The emulator project includes `cmake/rv32_port.cmake`, supplies the bare-metal
startup/runtime and hardware drivers, and links these sources into
`fheroes2.elf`. The current entry point mounts FAT32, initializes the original
fheroes2 AGG resource code and palette, and calls the original
`drawMainMenuScreen()` function. The RV32 display backend copies the resulting
`Display` image to the indexed framebuffer through the blitter and issues a
`PRESENT` notification.

Only original ICN resources are enabled at this stage. Generated and
language-dependent assets will be enabled as their original dependencies are
added to the port manifest. The temporary RV32 ICN decoder translation unit is
the platform-independent decoder from `engine/image_tool.cpp`; it is separate
because the rest of that desktop file imports and exports images through SDL.

