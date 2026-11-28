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
RV32 build shows victory and defeat dialogs plus the standard high-score
table. It skips desktop result videos. Audio calls cross an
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

FAT32 and Newlib writes persist
`/fheroes2.cfg` and the original game serializer's world/settings/game-over
payload. The RV32 save stream is deliberately uncompressed to avoid spending
guest instructions and ROM on zlib. Save offers slots 1–1004 per game type,
with a scrollable list and **Go to Slot**. Load lists occupied slots and accepts
existing numbered saves and the earlier `/files/save/RV32SAVE.sav`. Quick Save
uses `QUICKSAV` with the extension for the current game type. Save files share
the FAT32 volume's available space. The emulator must be started with
`--disk-writeback` to retain these changes after it exits.

The Standard Game scenario list includes Price of Loyalty MX2 maps when the
disk contains the original expansion archive. Battle Only opens the original
combat setup and battlefield. The main menu offers the original campaigns,
local Hot Seat, Credits and High Scores.

The RV32 guest uses the shared ICN processing and derived-image generators.
The build unpacks the project's H2D image archive with Python 3 and embeds
the pixel data in the guest ELF. Original game archives still come from the
disk image. The port currently uses English for the interface language.

