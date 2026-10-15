# RV32 platform port

This directory contains only the platform-facing part of the bare-metal RV32
port. Game rules, menus and rendering remain in their original fheroes2 source
files.

The emulator project includes `cmake/rv32_port.cmake`, supplies the bare-metal
startup/runtime and hardware drivers, and links these sources into
`fheroes2.elf`. The current entry point mounts FAT32, initializes the original
fheroes2 AGG resource code and palette, and enters the original menu, scenario
selection, MP2 world loader and adventure-map implementations. The first RV32
adventure-map loop supports selecting heroes and castles, selecting a hero
path, executing it with the original hero movement and camera animation, map
scrolling, radar navigation, the icon lists and status-panel input. Movement
updates world tile occupancy, movement points and fog through the original
`Heroes` implementation. The RV32 display backend copies the resulting
`Display` image to the indexed framebuffer through the blitter and issues a
`PRESENT` notification. The RV32 `LocalEvent` backend translates the
emulator's USB HID keyboard queue and mouse registers into normal engine
events. It drains queued mouse transitions together so a host-side click cannot
turn into a long press while the emulated guest renders a frame. Engine delays
use the emulated machine's monotonic microsecond timer, so button input and the
original lantern animation share the same virtual time as the future hardware.
Millisecond sleeps arm the timer interrupt and execute `WFI`, keeping idle time
out of the guest instruction count.

The port currently omits audio, first-run dialogs, settings, right-click help
and editor paths whose platform dependencies are not ported yet. Interactive
map-object actions currently stop movement without applying the action. Hero
and castle dialogs, adventure-map action buttons, turn processing and AI are
also intentionally disabled until their original dependencies are added. Other
game types remain visible but disabled.

Only original ICN resources are enabled at this stage. Generated and
language-dependent assets will be enabled as their original dependencies are
added to the port manifest. The temporary RV32 ICN decoder translation unit is
the platform-independent decoder from `engine/image_tool.cpp`; it is separate
because the rest of that desktop file imports and exports images through SDL.

