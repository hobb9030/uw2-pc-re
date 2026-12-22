# Port architecture

The public snapshot is deliberately flat: all runtime code is in `src/`, and
the application entry point is `src/main.c`. The code is original C11, with no
C++ and no STL. A dependency on SDL3 is confined to the platform, display,
window/input and a few utility paths.

```
                      original game files (not in this repository)
                                      |
                                      v
  +-------------------------------------------------------------------+
  |  src/uw2_arch       archives: LS10 / LS11 / LW11, unpacked records |
  |  src/uw2_text       text banks and game text control codes        |
  |  src/uw2_img        image sets (GRAPH.DAT / GRAPH2.DAT)            |
  |  src/uw2_palette    palettes and fades                             |
  |  src/uw2_font       glyphs from MAIN.EXE                           |
  |  src/uw2_kao        portrait archive                                |
  |  src/uw2_char       character sprites                               |
  +-------------------------------------------------------------------+
                                      |
                                      v
  +-------------------------------------------------------------------+
  |  game state and screens                                            |
  |  menus, dialogs, town, lists, fleet/ship/crew cards, services      |
  |  script VM/story host, buildings, market, pub, shipyard, harbour,  |
  |  sea/navigation, duels and naval battle                            |
  |  save-slot model and slot serialisation                            |
  +-------------------------------------------------------------------+
                                      |
                                      v
  +-------------------------------------------------------------------+
  |  src/uw2_platform + SDL3: window, keyboard queue, ticks, blitting  |
  +-------------------------------------------------------------------+
```

## Module map

The table groups modules by responsibility. Filenames are in `src/`.

### Platform, storage and media

| Module | Responsibility |
|---|---|
| `uw2_common` | Buffers, owned byte arrays, error values, file I/O helpers and byte readers. |
| `uw2_arch` | Access to the game's compressed archives and their records. |
| `uw2_text` | Parsing the text banks (`MESSAGE*.DAT`, `MENU.DAT`, `SNR*.MES`) and handling game text control codes. |
| `uw2_img` | Decoding image records from the image sets. |
| `uw2_palette` | VGA palette tables and fade operations. |
| `uw2_font` | The original 8x16 game font extracted from `MAIN.EXE`. |
| `uw2_kao` | Portrait archive access. |
| `uw2_char` | Character sprite records and their rendering order. |
| `uw2_platform` | Platform-neutral keyboard queue, BIOS-compatible scancode conversion and tick accounting. |
| `uw2_kbd` | Keyboard dispatch semantics used by the game screens. |

### Opening, menus and new game

| Module | Responsibility |
|---|---|
| `uw2_splash` | Opening-sequence renderer, scenes, timing, fades and transitions. |
| `uw2_splash_events` | Generated opening-scene event script (source data, no binary assets). |
| `uw2_menu` | Start menu and its navigation logic. |
| `uw2_yesno` | The in-game yes/no dialog box. |
| `uw2_select` | Hero selection screen. |
| `uw2_nameentry` | Character-name entry. |
| `uw2_newgame` | New-game confirmation and setup flow. |
| `uw2_newparty` | Party/world initialisation for a new game. |
| `uw2_world` | World template and initial world state. |
| `uw2_dialog` | Dialog panels, pages and key waits. |
| `uw2_panel` | Panel-tile rendering. |

### Town and persistent state

| Module | Responsibility |
|---|---|
| `uw2_portmap` | Town/world map tiles and walkability. |
| `uw2_portpanel` | Town side panel: date, gold, fame, compass, tabs. |
| `uw2_portmenu` | Tab menus (Fleet, Crew, Info, Navigation). |
| `uw2_citizen` | Townpeople spawning, walking, frames and replies. |
| `uw2_list` | Shared list form: geometry, scrolling, selection, mouse and rows. |
| `uw2_journal` | Journal (Info 4) list and pages. |
| `uw2_info` | Information screens: discoveries, chart, port map. |
| `uw2_item` | Item list and item card/actions. |
| `uw2_seamap` | World/sea map data and views. |
| `uw2_fleetinfo` | Fleet Info form. |
| `uw2_shipinfo` | Ship Info form. |
| `uw2_matecard` | Mate Info form. |
| `uw2_heroinfo` | Hero Info form. |
| `uw2_crewlist` | Crew/fleet list form. |
| `uw2_scrap` | Ship scrapping. |
| `uw2_transfer` | Transfers of cargo, crew and ships. |
| `uw2_save` | Reading the `KOUKAI2.DAT` save container and its 10 slots. |
| `uw2_savegame` | State model and byte-preserving writeback of save-slot fields. |
| `uw2_loadsave` | Load/Save slot selection screen and confirmation boxes. |
| `uw2_time` | Calendar, ticks, monthly economy and payroll logic. |

### Sea, navigation and world

| Module | Responsibility |
|---|---|
| `uw2_sea` | First sea slice: leaving port, wind/current, movement, supplies/time/health, weather, watch, port discovery, Port Call and arrival. |
| `uw2_fleet` | NPC fleet activity, speed, simple movement toward a target and near-player detection (no route graph yet). |

### Buildings and game systems

| Module | Responsibility |
|---|---|
| `uw2_building` | Building entry, greeting, menu selection and dispatch. |
| `uw2_bldact` | Actions of building-menu items and the shared action state machine. |
| `uw2_market` | Market buy/sell/rate and investment. |
| `uw2_pub` | Pub services (recruit, dismiss, treat, meet, waitress, hire, …). |
| `uw2_shipyard` | Shipyard services and submenus. |
| `uw2_harbor` | Harbour supply, mooring and fleet exchange. |
| `uw2_itemshop` | Item Shop buy/sell state machine. |
| `uw2_tavern` | Pub gambling: Black Jack and poker dice. |
| `uw2_vm` | Interpreter for the story-script VM and its action hooks. |

### Duels and naval battle

| Module | Responsibility |
|---|---|
| `uw2_duel` | Shared duel core: balance, damage, AI, experience and save data. |
| `uw2_bdata` | Duel-fighter records from the save slot and duel captions. |
| `uw2_duelart` | Duel sprite/frame decoding and cell rendering data. |
| `uw2_nbattle` | Naval battle core: coast map, turns, fire, boarding and duel calls. |
| `uw2_nbdata` | Assembles a naval battle from the save slot and world sample. |
| `uw2_nai` | Naval AI: attack/exposure/candidate maps, movement and attacks. |
| `uw2_nsettle` | Battle settlement: experience, losses, capture, prizes, cargo and surrender. |
| `uw2_nbflow` | Battle turn dispatcher and integration with duels and settlement. |
| `uw2_nbenc` | Pre-battle Fight/Flee/Surrender dialog, fleet rating and merchant offer. |
| `uw2_nbplan` | Plan-window layout and orders. |
| `uw2_nbresult` | Battle outcome screen layout and messages. |
| `uw2_nbstat` | Post-battle Piracy Fame, Relations, Friendship and exile/disgrace. |
| `uw2_nbsupport` | Supporting-fleet selection for sides 2 and 3. |
| `uw2_nbwithdraw` | Loyalty-based sailor withdrawal and retreat losses. |

### Story and quests

| Module | Responsibility |
|---|---|
| `uw2_storyhost` | Headless story host: hero/shared SNR scripts, separate VM contexts, route dispatch, slot-persisted state and UI/compute/system-value hooks. |
| `uw2_storyui` | Headless story presentation primitives: panels, paged text, waits, yes/no and C9 menus. |
| `uw2_storyduel` | Story-triggered duel (`E8`, system value 8) bridge and result handling. |

### Application entry point

`main.c` contains the SDL entry point, command-line handling, the current
high-level startup/app flow (including the town, sea, duel, naval-battle and
story-host prototypes), and a large set of developer switches used by the
private test harness (`--no-window`, `--dump`, `--city`, `--new-game`, and
others). It is intentionally verbose in this snapshot. Splitting the application
shell out of the developer CLI is a planned cleanup; see [roadmap.md](roadmap.md).

## Data flow

1. **Locate original files.** The default directory is `uw2_orig/`, relative to
   the current working directory. Several developer flags can override parts of
   the path. This is still Windows-oriented and is a portability debt.
2. **Load and decode.** `uw2_arch` exposes archive records; other modules
   interpret them. The port never writes decoded assets into the repository; it
   works from the user's game directory.
3. **Build game state.** Screens and services populate the structures that
   represent date/time, the hero, fleet, ships, crew, goods, discoveries, town
   services, sea/battle/duel state and script variables.
4. **Render.** The game works with a 640x400 indexed frame (16 colours). The
   platform/display layer converts it for SDL3. The exact video timing of the
   original is approximated with a fixed 18.2 Hz tick.
5. **Save.** Save writes are performed on a copy of the save container. The
   original `KOUKAI2.DAT` is not modified by the current tests and
   demonstration paths.

## Fidelity rules

These are the rules that the port tries to keep when touching game logic:

- use fixed-width types and preserve 16-bit truncation, sign and wrapping where
  the original uses 16-bit words;
- keep the original order of RNG calls; a single extra or missing call changes
  many later outcomes;
- keep the 18.2 Hz tick as the base timing unit;
- keep the 640x400, 16-colour indexed frame as the logical framebuffer;
- prefer the original data tables over hard-coded values when the data is read
  from the game files;
- when documentation and the original disagree, the original wins.

See [research-methodology.md](research-methodology.md) for how these rules are
applied during development.

## Build and directory layout

The build is one executable plus source files. There are no bundled third-party
sources. SDL3 is an external dependency. See [building.md](building.md).

A future cleanup should split the flat source tree into platform, core game,
format/tool and test layers, and move developer-only CLI code out of the game
entry point. That refactor should not change behaviour while it is happening.
