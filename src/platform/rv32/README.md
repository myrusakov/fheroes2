# RV32 platform port

This directory contains only the platform-facing part of the bare-metal RV32
port. Game rules, menus and rendering remain in their original fheroes2 source
files.

The emulator project includes `cmake/rv32_port.cmake`, supplies the bare-metal
startup/runtime and block-device driver, and links these sources into
`fheroes2.elf`. The current entry point is an intentionally small bootstrap: it
mounts FAT32 and initializes the original fheroes2 AGG resource code. Original
game modules will be added to the manifest until the normal game loop replaces
the bootstrap.

