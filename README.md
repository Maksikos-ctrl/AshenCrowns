# Ashen Crowns · 2.7 Engine Reforged

Single-player medieval strategy RPG in C++20 with an optional OpenGL Core renderer and SDL2 fallback. This development preview uses the 2.6 campaign and save format 25. Back up slots and mods before upgrading.

[Руководство](docs/GAMEPLAY.ru.md) · [Инженерные изменения](docs/ENGINE.ru.md) · [Замеры](docs/BENCHMARK.ru.md) · [Сборка](docs/RELEASE.ru.md) · [Modding SDK](docs/Modding-SDK.ru.md)

![In-game atlas](screenshots/atelier27.png)

Run `bash play.command --opengl` on macOS or Linux with CMake, SDL2 and a C++20 compiler installed. For SDL2 use `bash play.command`. Windows x64 players can extract the separate portable bundle and start `AshenCrowns.exe`. No online account is required.

* From the title press F9, choose the estuary world, then E to paint the map. Right-click a province to select it. Press Z to undo. Save a separate JSON copy or launch from the editor.
* F2 from the title opens display and quality options. F11 shows timing data. The internal 3D surface remains 960 × 620 at every output resolution.
* On Windows run `Profile-QHD.cmd` to compare two executable builds under identical scripted camera movement. Unavailable GL samples use −1. These measurements depend on the machine running the script.
* The archived releases below describe earlier states of the project. Follow the 2.7 guide for installation and current limitations.

## Historical development notes

### 2.6 and earlier

**A medieval grand strategy and dynasty simulation written in C++20.**

![Version](https://img.shields.io/badge/version-2.7_preview-blue) ![C++](https://img.shields.io/badge/C%2B%2B-20-blue) ![SDL](https://img.shields.io/badge/SDL-2-green)

Ashen Crowns is a single-player strategy game set on an original fictional continent. Lead a royal house, manage its economy, negotiate with rival kingdoms and command armies. Your campaign continues across generations as rulers age, fall ill and pass their crown to an heir.

## 2.6 · Master of Creation · Playable preview

![The world editor](screenshots/studio26.png)

Open **Studio.html** in a desktop browser. Export the world into **mods** beside the game executable. When using play.command or update.command, put JSON in mods at the source root. In the title menu press **F9**. Select **Печать устья**, then the optional **+ Флот пролива** patch. Press Enter. On the strategic map **F10** opens the custom story and battle launcher. F9 in a running campaign still loads the quick save. Play on a copy of your campaign.

| Branching dialogue | Campaign |
|---|---|
| ![Editor](screenshots/graph26.png) | ![Workshop story](screenshots/choice26.png) |

[Modding SDK in Russian](docs/Modding-SDK.ru.md) · [Test report](docs/BENCHMARK.ru.md) · [Build and checks](docs/RELEASE.ru.md)

The editable mainland has 60 provinces and six replaceable states. Overseas layers keep their original geography. The editor supports bounded Lua rewards, an 11 × 11 town plan, named laws, fixed equipment slots, single-input production and embedded story media. It does not expose a general-purpose runtime scripting interface. User text remains in the author's language. Some legacy screens are Russian only.

Extract the portable Windows archive into a separate directory. On Linux and macOS use a C and C++20 toolchain, CMake and SDL2, then run `bash play.command`. For an existing 2.5 tree, run `bash update.command /absolute/path/to/2.5` from the extracted source directory. Changed files are backed up and replaced without merging local edits. Save format 25 reads formats 5–25. Windows and Apple Silicon still need native testing.

## 2.5 · Legends & Chronicles · History

![The heir at the window](screenshots/cradle25.png)

Press **F8** on the map. Encourage Alrik and recruit him. Hunt in Trades and give him venison. Choose a story, explore a ruin, take a contract and return for the final hearing. The third story requires a sale or a day at sea. Export your chronicle as HTML next to the campaign saves.

| The party | The guardian |
|---|---|
| ![Alrik](screenshots/alrik25.png) | ![A tactical puzzle](screenshots/guardian25.png) |

Five short stories each have three decisions and three endings. There are 15 families of contracts with ten variants each. The 12 professions share ten passive upgrades. Ruins use a turn-based grid. The new stories have Russian, English and Slovak versions. Some older interfaces still use Russian.

[Player guide](docs/GAMEPLAY.ru.md) · [Test report](docs/BENCHMARK.ru.md) · [Reproduction steps](docs/RELEASE.ru.md) · [Engine notes](docs/ENGINE.ru.md)

## 2.4 · Beyond the Horizon · History

![A sloop at its home port](screenshots/wind.png)

Press **F7** on the strategic map or at a coastal town during overland travel. Sail east from port 348 to 349. Turn with **A/D**, change speed with **W/S**, stop with **X**, open the chart with **M** and land with **F**. Walk to the chest, recover it with **F** and establish a port for 100 gold and 12 provisions. The council’s tax law and stability affect whether the colony remains loyal.

| Crew | Fleet action |
|---|---|
| ![Crew](screenshots/crewen.png) | ![Fleet exercise](screenshots/line24.png) |

The nautical chart contains 240 new sectors in addition to the 240 territories in the older systems. The two coasts are island chains. Six new societies run their own ports and fleets with simplified rules. The player can sail 12 classes, commission escorts and board an enemy vessel for a short duel. The first five historical naval classes and the original sea combat mode still have their own fleet. Sea travel, land travel and the campaign share state across scene changes.


[Player guide](docs/GAMEPLAY.ru.md) · [Test report](docs/BENCHMARK.ru.md) · [Reproduction steps](docs/RELEASE.ru.md) · [Engine notes](docs/ENGINE.ru.md)

## 2.3 · Rise of Nations · History

![Chamber of a hundred](screenshots/assembly.png)

Press **F6** on the campaign map. Pick an education bill, compare the seven blocs and decide whether to spend gold on a swing vote. Return to the map and let two months pass. The council also tracks population, crime, political crises, treaties and succession. The seven 3D audiences share an architectural layout. The charter grants autonomy to one overseas colony.

![University audience](screenshots/hall3.png)

The council and law catalogue support RU, EN and SK. Some messages and older screens still use Russian. See [the guide](docs/GAMEPLAY.ru.md), [measured results](docs/BENCHMARK.ru.md) and [release checks](docs/RELEASE.ru.md) for limitations.

## 2.2 · Steel & Honor · History

![Armoury](screenshots/armory.png)

Open the campaign map and press **F4** to commission and repair gear, equip a horse, supply your army or enter a tournament. Hold Z, X or C for left, centre or right. Use the left mouse button to attack and the right to guard. Match the incoming direction in the final 205 ms, release the guard and counter within 780 ms. Alternate successful attacks for a chain of three. Press G to join a field battle and F3 to explore the mainland.

The catalogue contains 143 stat variants with shared models. Up to 192 active front rank slots are simulated in detail. Up to 5,000 soldiers are drawn using four detail levels. Large exchanges use two concurrent calculations. The siege model tracks seven defensive sectors and six engines. Casualties remain formation based.


[Player guide](docs/GAMEPLAY.ru.md) · [Test report](docs/BENCHMARK.ru.md) · [Engine notes](docs/ENGINE.ru.md)

## 2.1 · A World Alive · History

![An evening on the road](screenshots/return21.png)

Start a game and press **F3** on the mainland map. Walk with WASD, turn with Q/E, talk with F, mount with H, cycle friendly destinations with Tab and face the marker with G. Use L to rest, B to enter your district and Esc to return to the map. F5 overwrites manual slot one. F2 in the main menu controls view distance and ambient occlusion.

The mainland has 60 connected settlements. The other 180 provinces stay on the atlas. A resident component store simulates the nearest district in detail. This is an incremental engine upgrade. The atlas and walking terrain use different meshes. Interiors still use scene changes. English and Slovak cover the new travel controls and encounters, with some older text remaining in Russian.

Extract the Windows bundle or use `bash play.command` on macOS and Linux. For a separate build, run CMake in Release mode and use CTest. Back up saves first. Format 20 accepts 5 through 19, including story progress from 2.0. Updating an existing source tree with `bash update.command /path/to/old/project` requires version 2.0 and replaces changed files after backing them up. Windows was cross-compiled. Linux was tested. Windows and macOS runtime checks remain outstanding.

[Engine notes](docs/ENGINE.ru.md) · [Player guide](docs/GAMEPLAY.ru.md) · [Test report](docs/BENCHMARK.ru.md)

## 2.0 · The Crown Awaits · History

![Story decision](screenshots/oath.png)

Choose a ruler and begin **From Ashes to the Crown**. Order a building, travel to another holding and raise an expeditionary force. The sixth decision resolves the claims of the towns and the army. You can keep playing after any ending. **K** opens the journal, objectives, honours and tutorial on the mainland map. **Esc** returns to the map. **Space** advances time.

The first three entries on the title screen start the story, sandbox and timed challenges. The fourth opens load slots and practice battles. Extract the complete Windows folder and run AshenCrowns.exe, or run `bash play.command` in the source directory on macOS and Linux. SDL2 is the default renderer. Pass `--opengl` to opt in.

| New reign | Campaign honours |
|---|---|
| ![Setup](screenshots/setup.png) | ![Campaign tracker](screenshots/honours.png) |

[Russian guide](docs/GAMEPLAY.ru.md) · [Test report](docs/BENCHMARK.ru.md)

Format 19 imports formats 5–18 into free play. Back up slots before trying this preview. Copy data/oath.json to data/oath.mod.json to change grants, targets and campaign deadlines. See src/oath.cpp for the simulation and src/crown.inc for the UI. Tests include 64 narrative paths, a town saved by 1.9, corruption checks and campaign runs through 500 years.

This preview has six playable mainland realms. Nine overseas lines have simplified succession. Travel and construction share campaign data, while town interiors, quest streets and battlefields still have scene transitions. Windows x64 was cross-compiled. Windows and Apple Silicon runtime checks remain outstanding. Historical notes below describe their respective versions.

## 1.9 · Kingdoms Reborn

![Rovengard](screenshots/avenue.png)

In a new campaign press **B** to open the construction district. Lay a road on lot 16, select an adjacent plot, choose a building and confirm the order. The calendar pauses in the editor. Return with Esc and resume with Space. Inspect completed buildings with **Прогулка**. The walking camera shares the lots, doors and construction progress with the builder. Use **J** to open the world atlas. **F2** in the menu changes language, seven campaign shortcuts and window size.

| World atlas | Construction |
| --- | --- |
| ![World](screenshots/global.png) | ![Builder](screenshots/plan.png) |

The campaign adds overseas regiments and 35-day expeditions against regional armies. Land drills can field 2,500 soldiers per side. The optional OpenGL Core renderer submits projected triangles and instanced distant silhouettes, then reads the scene back for SDL composition. Use `--opengl` to test it. SDL2 2.0.22 or later is required. SDL2 remains the default. The logical canvas is 1440 × 930, with a 960 × 620 scene buffer at every window size.

Start with the [Russian guide](docs/GAMEPLAY.ru.md) and [test results](docs/BENCHMARK.ru.md). Saves use format 18. Older campaigns import formats 5–17. The new atlas is a navigable overview of the existing regions. Port, palace and original RPG street scenes remain separate. The additional English and Slovak text covers new screens and a subset of previous menus. Regional wars are resolved by simulation. Buildings share forms and effects by family.

## 1.8 · Age of Discovery

![First contact](screenshots/contact.png)

Press **U** on the campaign map. In Arden, open **Экспедиции**, choose province **127**, lead the voyage and chart the coast. Return to the campaign and unpause. With the additional trust from surveying you can negotiate with the river houses, open a trading post and send 120 settlers from the capital.

| Research | Building commission |
| --- | --- |
| ![Six disciplines](screenshots/science.png) | ![Observatory](screenshots/wonder3.png) |

Six disciplines and four eras share the treasury and calendar with the existing campaign. The world now has 60 mainland provinces, 60 islands and 120 overseas lands on separate charts. Six new regional societies trade with the playable kingdoms. They do not have playable courts. Travel, camps and expeditions use commands and a calendar. Wonders have 3D tabletop previews. Arquebusiers and artillery are formation upgrades. See the [Russian guide](docs/GAMEPLAY.ru.md) for all thresholds and limitations, and the [benchmark report](docs/BENCHMARK.ru.md) for 100 and 300 year runs.

Simulation lives in `src/discovery.cpp`, research and geography in `data/discovery.json`, charts in `src/expedition.inc`, models in `src/monuments.inc`. The loader accepts save versions 5–17, writes version 17 and backs up the first overwritten old slot.

## 1.7 · Rise of a Hero

![Riding through Rovengard](screenshots/rider.png)

Choose Arden and press **R** on the map. Visit the inn on the left, speak to the innkeeper and follow the street to the tournament hall on the right. **WASD** moves, **Q/E** turns, **H** mounts, **F** interacts and **I** opens equipment. Press **G** in a field battle to join your soldiers. **Tab** cycles wings, **1–3** issue orders. **Esc** returns to the tactical view.

| A field battle | The tournament |
| --- | --- |
| ![Battle](screenshots/front.png) | ![Lists](screenshots/lists.png) |

The hero spends the realm's gold, draws on local stock and affects loyalty, crime and casualties. Heirs keep the equipment. The district is a separate playable street with six services in each friendly mainland province. Quests use 15 templates. Battles use wing simulation and formation positions. The procedural joint rig animates rigid parts. Static prop examples are in `assets/models`. See [controls and limits](docs/GAMEPLAY.ru.md) and [measured performance](docs/BENCHMARK.ru.md).

Rules live in `src/adventure.cpp`, the catalog in `data/hero.json`, controls in `src/hero_ui.inc` and rendering in `src/walk.inc` and `src/avatar.inc`. Default rendering uses SDL2. Try `--opengl` for the street, arena and battles. Saves use format 17 and load formats 5–17. First overwrite keeps the previous format in a sibling file such as `.v16`.

## 1.6 · Faith & Culture

![A festival procession in Rovengard](screenshots/nave.png)

Start a campaign and press **F** on the map. In Arden, you can fund a university at the local temple, or upgrade it twice and hold a procession inside the cathedral. A synod with less than 75% support risks a split. Use a pilgrimage to build support, or take the risk and pay to reconcile individual communities later.

| The parish | Nine fields of study |
| --- | --- |
| ![Cathedral](screenshots/cathedral.png) | ![Knowledge](screenshots/knowledge.png) |

- The five faiths have distinct vows, festival months and sacred sites. Six cultures influence dress, masonry and the treatment of conquered land. Conversion and integration are separate projects.
- Temples, monasteries and cathedrals have a dedicated 3D view. Enter the nave and open **Панорама**. The mouse wheel zooms and **Q/E** turns the camera. **Esc** returns to the previous view.
- Clerical appointments, reforms, pilgrim treaties and holy wars share the diplomatic calendar and treasury. AI rulers use the same commands and monthly costs. The three overseas rivals retain their local customs without independent synods.
- Universities train advisers in one of three disciplines. The knowledge tree shares progress across available subjects. Research unlocks permanent effects. Rules live in `src/faith.cpp`, the catalog in `data/faith.json`, views in `src/synod.inc` and `src/sanctuary.inc`.
- SDL2 remains the default. Use `--opengl` to try desktop OpenGL for field battles, sieges and naval combat. The program falls back to SDL2 when the context or depth buffer is unavailable.

[Russian quick start and controls](docs/GAMEPLAY.ru.md) · [Century runs and rendering measurements](docs/BENCHMARK.ru.md)

## 1.5 · Seas & Empires

![The battle of Neris](screenshots/armada.png)

Choose **Морской бой • 3D** on a fresh title screen to command six ships against the batteries of Neris. Click a vessel, choose a tactic and right-click a target. Press Space to start. Try closing with a drakkar under cover of your heavier ships.

| The island chart | Shipyard and crew |
| --- | --- |
| ![Chart](screenshots/archipelago.png) | ![Fleet](screenshots/dock.png) |

- **Campaign.** Press **N** and sign the charter to activate overseas wages, colonies, expeditions and naval AI. The original 60 mainland provinces keep their IDs. The 60 additional island provinces have a dedicated chart and local simulation sharing the mainland calendar, treasury, supply stocks and event feed. Three autonomous maritime powers compete for territory. They are opponents and cannot be selected as starting dynasties.
- **Fleet.** Order one of five hulls, reassign sailors, send settlers, collect cargo or build a three-tier fort. Each captain and ship retains experience. Combat runs in fixed 100 ms ticks including wind, boarding, damage control and sinking.
- **Rendering.** SDL2 remains the default. Pass `--opengl` to try the optional desktop GL depth-tested triangle pass for naval scenes. Context or depth buffer unavailable? The game selects the SDL fallback automatically. No additional GL SDK is needed.
- **Compatibility.** Save schema 14 reads formats 5–14. The first overwrite of a 1.4 slot keeps a .v13 sibling. The sea simulation starts only when you sign the charter. Active trade routes and debt survive migration.

See [controls and campaign rules in Russian](docs/GAMEPLAY.ru.md) and [the measurement report](docs/BENCHMARK.ru.md). Fleet rules are in `src/sea.cpp`, the chart and controls in `src/admiralty.inc`, and the procedural geometry in `src/seascape.inc`. The fleet catalogue, island and realm names live in `data/sea.json`.

## 1.4 · Gold & Trade

![Harbour of the northern jarls](screenshots/quay.png)

Press **T** on the campaign map. Pick the two towns above the price list. The left town supplies the cargo. A voyage needs ports at both ends. Try the Skeld jarls in Дрёма (25), select a destination marked in gold, then compare the net proceeds for a ship and a wagon before committing.

| Trading desk | Monthly cash flow |
| --- | --- |
| ![Markets](screenshots/markets.png) | ![Treasury](screenshots/chart.png) |

- Trade 19 goods across 60 provincial markets. Set up one of 15 industries per town and supply the workshops from other provinces. Tools, weapons, armour and horses compete with civilian demand for materials.
- Manage four simultaneous routes per realm. Choose a carrier, pay for guards or risk a raid. A shipment changes local stock and the eventual selling price. Guild commissions respond to market share. Other rulers trade on the same terms.
- Negotiate reduced tariffs, declare an embargo or blockade ports. Borrow gold, audit collectors and track the last 24 monthly balances. Long wars consume stockpiles and increase operating costs.
- Open **Рынок 3D** for a market square or a working quay. Rotate with Q/E and scroll to zoom. The title menu has three levels of detail and an FPS counter. The trading hall has a new instrumental theme and the harbour has its own soundscape.
- Load save formats 5–13. The first overwrite of a 1.3 save keeps a .v12 backup beside the file. The monthly trading chart starts at migration. Keep the backup for use with the old build.

The core rules are in `src/commerce.cpp`, with prices and recipes in `data/commerce.json`. See [rules and controls](docs/GAMEPLAY.ru.md) and [four century simulations and timing data](docs/BENCHMARK.ru.md). Shipping uses direct links between eligible ports. Raids resolve during delivery. These commercial carriers remain separate from the 1.5 military fleet.

## 1.3 · Total Warfare

![Deployment of two armies](screenshots/mass.png)

Start **Битва** or **Осада** on the title screen to command 1,000 soldiers against 1,000 opponents. These stand-alone drills leave campaign slots alone. See the [Russian guide](docs/GAMEPLAY.ru.md) and [benchmark notes](docs/BENCHMARK.ru.md).

- Click a banner or a soldier to select a wing. Right-click ground to deploy on your side or march during combat. Right-click a hostile banner to pursue. Space pauses the action. Keys 4–7 switch between line, wedge, square and shield wall.
- Move the camera with WASD, turn with Q/E and tilt with Up/Down. Scroll to zoom. V toggles the cinematic view, O toggles orbit and R restores the overview.
- Break gates, run a blockade, assault by ladder or bring up a tower. Terrain, fatigue, ranged fire and cavalry change the outcome. The simulation resolves six formations on a fixed clock. Each soldier has a place in the formation, with visual detail set by distance.
- Appoint a commander, earn honours, ransom captives and review battles in the chronicle. Version 1.3 introduced save format 12. The first overwrite retains a versioned backup.

![Siege](screenshots/engine.png)

## 1.2 · Blood & Legacy

![A wedding in the royal hall](screenshots/wedding.png)

Open a campaign and press **C** on the map. Select a courtier in the portrait rail, turn their head with the arrows and open **Родословная** to follow a parent, spouse or child. The button at the top left switches between kingdoms. The calendar pauses in court. Return to the map with Esc and use Space to resume.

| The line of succession | A contested crown |
| --- | --- |
| ![Family tree](screenshots/genealogy.png) | ![Civil war](screenshots/contest.png) |

- **Family.** Children inherit facial features. Portraits use the same 3D model as the hall, with up to 48 cached views. Five courses prepare a child for succession. Temperament, aspirations, illness, grief and personal loyalties influence the court.
- **Politics.** A slighted claimant can take a province out of the tax rolls. A civil war runs for up to six fortnightly rounds. Send troops, seek terms or yield the crown. Other rulers choose heirs, arrange marriages and fund their households independently.
- **History.** Select an entry under **Летопись** to inspect a participant or stage a wedding, coronation, funeral or feast. The ceremony uses the recorded monarch and date. The profile on the right shows the character's latest state.
- **Migration.** Version 1.2 introduced format 11. The first overwrite of a 1.1 slot retains a sibling `.v10` backup. The dynasty chronicle starts at migration. Keep the backup to return to 1.1.
- **Code.** See `src/blood.cpp` for relationships and succession conflicts, `src/dynasty.inc` for court controls, `src/effigy.inc` and `src/throne.inc` for rendering, and `data/legacy.json` for labels.

## 1.1 · Living Kingdoms

![The city square after dark](screenshots/square-night.png)

Visit **Городок → Осмотреть в 3D**. The town clock follows the campaign at a slower pace. Workers leave home, merchants raise their awnings at 07:00, carts arrive with supplies, and guards stay on patrol when the market closes at 19:00. The **Совет города** panel offers grain relief, patrols and amnesty. A rebellion blocks taxes and closes the local market.

| The morning fair | Council and local conditions |
| --- | --- |
| ![Market square](screenshots/fair.png) | ![Council](screenshots/hall.png) |

- **Street life.** Small groups represent the residents. Their jobs and schedules determine their positions. The district's rank controls housing, paving, stalls and the new city gate. The atlas lets you compare growth stages and lighting without advancing a campaign.
- **Trade.** Merchants choose neighboring markets by shortages, price, safety and travel time. Cargo leaves the warehouse on departure. The map shows its progress. Rival governors adjust taxes and pay for patrols, grain relief and construction.
- **Graphics.** The CPU renderer skips hidden block faces and narrows scanlines for wide triangles. Torch and window lighting uses projected light sources tested against scene depth.

## 1.0 · Voices of the Kingdoms

**Windows 10 and 11, x64** — Extract the complete portable Windows archive into a new folder. Launch `AshenCrowns.exe` next to `SDL2.dll`, `assets` and `data`. The portable build includes the runtime and all music. The separate source archive contains the build scripts.

| The Raven Castle | Storm in the atlas |
| --- | --- |
| ![Rovengard](screenshots/atlas0.png) | ![Storm](screenshots/tempest.png) |

- Visit **Атлас 3D** from the main menu. Browse twelve examples of regional architecture. Try six weather presets, rotate with Q and E and zoom with the wheel. The tour leaves your campaign untouched.
- Listen to nine themes and twenty-three effects and ambience tracks. Open **Музыка и звук** for music, effects and ambient levels, device reconnection and track previews. Settings persist between sessions. If there is no device, use **Настроить звук** after connecting a headset.
- Watch wind catch flags, smoke drift and horses gallop as arrows arc overhead. Fog and thunderstorms reduce archer effectiveness. The same combat calculations apply during auto-resolution.
- Version 1.0 introduced the audio settings and 3D atlas. Active sieges from 0.9 and 1.0 can continue in 1.2.

See the [Russian guide](docs/GAMEPLAY.ru.md) for controls and troubleshooting. The 1.0 WAV files were generated offline with `python3 tools/score.py` using NumPy and SciPy. Playing the game requires no Python installation.

## 0.9 · The Art of War

![A siege at Altyn](screenshots/siege.png)

Split a field army, guard a border with one force and send the other to a frontier town. Each army moves independently and draws supplies from the province where it camps. An unguarded town raises a local garrison. Victory still grants temporary occupation until a treaty settles the border.

- **Sieges** start paused. Break the gate, blockade the granary or scale the walls. On defense, repair the gate, send a sortie or ration supplies.
- **Field battles** divide the line into two flanks and a center. Give each wing its own order. A routed wing exposes adjacent formations. Fatigue, troop composition, morale, terrain and weather affect the outcome.
- **Auto-resolution** runs the same simulation with your current orders. Save during a siege or battle and resume from the same point.

| Army positions and routes | Orders for the center |
| --- | --- |
| ![Campaign routes](screenshots/armies.png) | ![Battle](screenshots/front.png) |

[Russian controls and campaign guide](docs/GAMEPLAY.ru.md)

## 0.8 · Living Lands

![The western district of a town](screenshots/borough.png)

A mill can turn three sacks of grain into four sacks of flour. Put a bakery next door, assign a crew and supply wood to bake eight loaves. Families eat first. A market can sell surplus bread, or you can keep it for the next cold spell by moving the merchants to a different job.

Open **Городок → Квартал** to lay roads and place buildings on 49 plots in each province. The construction view and the village camera show the same sites. Roads must connect to the eastern gate. Balance the workforce, household needs and the cost of expanding. A staffed infirmary helps during epidemics.

| Work in progress | Walking through the district |
| --- | --- |
| ![Foundations and timers](screenshots/sites.png) | ![Built district](screenshots/extension.png) |

![Campaign map](screenshots/map.png)

## Features

- 60 mainland and 60 island provinces, six playable kingdoms and 12 starting rulers with distinct talents.
- Dynasties, marriages, children, inheritance, vassals and court intrigue.
- AI diplomacy, wars, occupation and negotiated territorial concessions.
- Recruitment, troop training, promotions, supply and army movement.
- Regional markets, trade caravans, construction and treasury history.
- 3D battle and settlement scenes, seasonal weather and epidemics.
- 50 narrative events, original background music and campaign saves.

| Court and dynasty | Settlements |
| --- | --- |
| ![Family](screenshots/family.png) | ![Village](screenshots/village.png) |
| **Battles** | **Economy** |
| ![Battle](screenshots/melee.png) | ![Budget](screenshots/accounts.png) |

## Build and run

Building from source requires a C++20 compiler, CMake 3.18 or newer, SDL2 and Git (for cloning). Russian has the most complete interface. English and Slovak cover the story and selected menus.

### Windows x64 from source

Install Visual Studio 2022 with Desktop development with C++, CMake on PATH, and a bootstrapped vcpkg checkout. From PowerShell in the extracted folder, adjust the first line for your vcpkg installation and run

```powershell
$env:VCPKG_ROOT = "C:\vcpkg"
& "$env:VCPKG_ROOT\vcpkg.exe" install sdl2:x64-windows
.\play-windows.cmd
```

The script uses the Visual Studio x64 generator, builds Release, runs CTest and starts the game. It expects vcpkg app-local deployment for SDL2.dll. You can also start the script from Explorer if vcpkg is at its default path or VCPKG_ROOT is set. Tests ran on Linux. The portable Windows executable was cross-compiled. Playback on Windows hardware and the macOS build have not been verified.

### macOS (Homebrew)

```sh
brew install cmake sdl2
```

### Fedora Linux

```sh
sudo dnf install gcc-c++ cmake SDL2-devel
```

### Build on macOS or Linux from the repository root

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
./build/AshenCrowns
```

Alternatively, run `bash play.command` on macOS or Linux.

### Upgrade a 2.3 checkout on macOS or Linux

Close the game. From the extracted **2.4** folder, run `bash update.command /path/to/AshenCrowns`. This backs up replaced files beside the target, copies the patch, builds the game, runs the test suites and launches it. Local edits in replaced files are backed up without merging. To skip launching, append `--test-only` after the target path. Version 0.8 saves retain their districts. Saves from 0.5 through 0.7 load with an initial district in every province. The first overwrite retains the original slot with its version suffix.

## Controls

| Key | Action |
| --- | --- |
| B | Build or visit a district |
| J | World atlas and overseas armies |
| F2 | Settings in the title menu |
| F | Inspect parishes, clergy, holy sites, religious treaties and research |
| N | Open the naval council on the campaign map |
| T | Open the trading hall on the campaign map |
| Space | Pause / resume |
| Tab | Select left, center, right or the entire line in battle |
| 1 / 2 / 3 | Issue a field order or choose a siege tactic |
| Esc | Close the current panel or open the menu |
| F5 / F9 | Quick save / load |
| M | Toggle music |
| Left / right click | Place or inspect a building / cancel placement |
| WASD | Move settlement camera |
| Q / E | Rotate camera |
| Mouse wheel | Zoom |

## Project structure

```text
src/          Simulation, rendering and game interface
data/         JSON world, factions, events and balance definitions
assets/       Runtime graphics, fonts and music
tests/        Automated simulation tests
tools/        Asset generation scripts
vendor/       Third-party headers and notices
screenshots/  In-game screenshots
docs/         Detailed gameplay documentation
```

The simulation is built as a separate CMake library (`sim`). World and campaign logic are separated from the SDL interface. The game uses seeded randomness and JSON campaign saves.

## Testing and formatting

```sh
ctest --test-dir build --output-on-failure
```

Thirty test suites cover hero gameplay, faith, ships, migration, trade, four 100-year, five 300-year campaigns and a 500-year campaign, the economy, campaign, towns, realms, army movement, dynasties, districts, warfare, audio, civic life, court politics, the interface and tactical command. Warfare tests compare real-time results and auto-resolution across 36 seeds. The district tests exercise the road network, staffing, production, illness, shortages and save round trips. The repository includes a `.clang-format` configuration for C++ source files. Third-party headers are left unchanged.

## Development status

Version 1.9 uses stylized low-poly geometry. The twelve regional landmarks are part of the scenery. The new builder uses a separate 11 × 11 grid in each mainland province. Industrial sites and ports use their own slots. Households and crews represent groups of residents. AI development uses local needs and a treasury reserve, with a fallback building order. Residents use scheduled routes. Rebellions are resolved in the province simulation. The player can command two field armies with a shared cap of 2,500 soldiers. AI kingdoms retain one army each. Only one force per side fights at a time. Siege rounds pause the campaign calendar. Battles between AI rulers resolve on the campaign map.

See the [Russian gameplay guide](docs/GAMEPLAY.ru.md) for detailed rules, save compatibility and mechanics.

## Credits and licensing

The Crown theme and Ribbon cue were generated for this preview. The Reign instrumental and joinery cue were created for 1.9. The horizon theme, seal and landing effects were generated for 1.8. The journey theme, footsteps, gallop and steel effects were generated for 1.7. The minster theme, chimes and parchment effect were generated for 1.6. The sea chart theme, rigging ambience and bell were generated for 1.5. The guild theme and quay ambience were generated for 1.4 and edited into loops. Ashen Crowns uses SDL2, nlohmann/json, stb and DejaVu fonts. Third-party notices are included in `vendor/` and `assets/`. No project-wide open-source license has been selected yet.
