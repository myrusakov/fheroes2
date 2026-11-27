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
path, executing it with the original hero movement, map scrolling, radar
navigation, the icon lists, status-panel input and the original eight-button
panel. The hero button and a double click on a hero open the original hero
screen, including the loaded army, artifacts and skills. The original kingdom
overview and adventure, file and system option dialogs are linked as well.
Hero dismissal and switching are handled by the original hero dialog. An
already focused castle opens the original castle screen and its construction,
tavern, well and mage-guild modules. The RV32 world integration test renders
the construction and hero recruitment dialogs, buys an available building,
recruits a tavern hero and verifies the resulting resources, kingdom roster
and castle occupancy. Movement
updates world tile occupancy, movement points and fog through the original
`Heroes` implementation. Reaching a map object now enters the original
`Heroes::Action()` dispatcher. Resource, artifact, skill, morale, luck,
dwelling, capture, teleport and other adventure actions use the original game
rules and dialogs. The complete original battle module and its battle AI are
linked as well. The headless world integration test now enters a neutral
encounter through the original action dispatcher, resolves it through
`Battle::Loader()` and verifies experience, surviving army state and removal
of the defeated stack. Only the test temporarily gives the human kingdom to
the AI so it cannot block on input; normal gameplay keeps the interactive
battle interface. The same test also executes complete rendered field and
castle-siege battles. These use the original battlefield, AI commands, ranged
attack, castle towers and hero catapult, and preserve the final siege frame for
visual regression checks. Manual battles use the same `Battle::Interface`
event loop for movement, melee and ranged attacks, spells, skip, auto-combat,
retreat and surrender. When no persistent configuration exists, the RV32
entry point disables the desktop automatic-battle default and starts with
battle speed 10 to reduce animation delays on the interpreted target. These
values subsequently come from `fheroes2.cfg`. The End
Turn button also runs the complete original strategic AI planner for every
active computer kingdom. After the AI players finish,
`World::NewDay()` applies the normal daily, weekly and monthly world updates,
restores hero movement, updates kingdom resources and returns control to the
human player. Original win and loss conditions are checked between turns; the
RV32 build skips only the desktop result videos. Audio calls cross an
intentionally silent RV32 platform boundary. Cosmetic object fade-in/fade-out
transitions advance directly to their final state on RV32: thirteen full
adventure-map redraws for one pickup would otherwise cost billions of guest
instructions. The underlying original object action and world mutation are
unchanged. The RV32 display backend
copies the resulting `Display` image to the
indexed framebuffer through the blitter and issues a `PRESENT` notification.
The RV32 `LocalEvent` backend translates the
emulator's USB HID keyboard queue and mouse registers into normal engine
events. It drains queued mouse transitions together so a host-side click cannot
turn into a long press while the emulated guest renders a frame. Engine delays
use the emulated machine's monotonic microsecond timer, so button input and the
original lantern animation share the same virtual time as the future hardware.
The same timer advances the original adventure-map animation index and redraws
animated map objects. Neutral monster armies use the engine's separate derived
image and shadow resources, so guarded tiles display their actual units.
Millisecond sleeps arm the timer interrupt and execute `WFI`, keeping idle time
out of the guest instruction count. The RV32 port starts hero movement at speed
10, which skips the expensive per-pixel walking frames while retaining route
and action logic. At that speed an approved route is evaluated tile by tile but
presented once at its final position instead of redrawing the full viewport
after every tile. System Options can lower the speed for comparison.

The port currently omits audio output, first-run dialogs and editor paths whose
platform dependencies are not ported yet. FAT32 and Newlib writes now persist
`/fheroes2.cfg` and the original game serializer's world/settings/game-over
payload. The RV32 save stream is deliberately uncompressed to avoid spending
guest instructions and ROM on zlib. The Save button uses the fixed 8.3 slot
`/files/save/RV32SAVE.sav`, Quick Save uses `QUICKSAV.sav`, and Load reads the
fixed slot. The emulator must be started with `--disk-writeback` to retain
these changes after it exits. Other game types remain visible but disabled.

Original ICN resources and the small set of RV32-side derivatives required by
the connected screens are enabled at this stage. This includes the extra
adventure movement-button states, neutral monster image/shadow separation and
real hit areas for the hero dialog's vertical Exit and Dismiss buttons. The
complete generated and language-dependent asset
pipeline will be enabled as its remaining dependencies are added to the port
manifest. The temporary RV32 ICN decoder translation unit is the
platform-independent decoder from `engine/image_tool.cpp`; it is separate
because the rest of that desktop file imports and exports images through SDL.

