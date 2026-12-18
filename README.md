# Star Wars Battlefront II — RTS

> [!CAUTION]
> **Work in progress**
> BF2 RTS is still in active development. Expect bugs, unfinished features and changes to how the game plays.

**Command the battlefield. Fight on the front lines. Switch between both at any moment.**

BF2 RTS brings real-time strategy gameplay into the classic 2005 Battlefront II. Take command of your faction from above, deploy reinforcements, coordinate infantry and armored assaults, or jump straight into the action as a soldier.

Everything happens on the same battlefield, in real time. Your troops keep fighting, your orders remain active, and the battle continues whether you're commanding from above or fighting alongside your army.

Built on [OpenSWBF2](https://github.com/OpenSWBF2/OpenSWBF2), this project explores the possibilities of combining two of the most beloved Star Wars games into a single experience.

## Features

- **RTS & TPS gameplay** — Switch perspectives instantly with F6.
- **Commander camera** — Freely navigate, rotate, tilt and zoom across the battlefield.
- **Live command summary** — Track your faction, selected units and free reinforcement slots at a glance.
- **Unit selection** — Select individual soldiers, vehicles or entire groups.
- **Tactical orders** — Move your troops, coordinate assaults and focus fire on enemy targets.
- **Dynamic reinforcements** — Deploy additional infantry and vehicles anywhere suitable on the battlefield.
- **Faction-specific units** — Choose from your faction's available troops and vehicles.
- **Persistent battlefield** — Return to third-person combat while your army continues following your orders.

## Getting Started

You'll need 64-bit Windows and your own copy of *Star Wars Battlefront II (2005)*.

1. Follow the [beginner setup guide](SETUP.md) to install the required tools.
2. [Download the ZIP](https://github.com/cursedrama/bf2-rts/archive/refs/heads/main.zip), extract it, then open **Setup.bat** and paste your game's **GameData** folder path.
3. When setup says **Ready**, run **Play-Commander.bat** to start a match on Kashyyyk.
4. Choose a faction and press **F6** at soldier selection to command without deploying. Press **F6** again to pick a soldier and join the fight.

## Controls

Tooltips default to **Off**. In General Options, choose **Auto** for soldier-view tips or **On** to allow tips in commander view too.

In commander view, use the top-left buttons to show or hide the **Catalogue**, place your last **Squad** or **Vehicle** choice, or **Cancel** placement. Drag off a button before releasing to abandon the click.

| Input | Action |
| --- | --- |
| F6 | Toggle commander view from class selection or unscoped infantry |
| WASD | Pan relative to camera heading |
| Mouse wheel | Zoom from 12 to 145 world units |
| Middle mouse + horizontal drag | Rotate the camera |
| Middle mouse + vertical drag | Tilt between about 24 and 85 degrees |
| Left click / drag | Select a friendly soldier or AI-driven ground vehicle / box select up to 12 |
| Shift + click / drag | Toggle one unit / add a group |
| Left click empty space | Clear selection |
| Right click an enemy | Focus fire on the marked soldier or vehicle |
| Right click open ground | Send selected bots to separate spots around the clicked point |
| P / click a friendly diamond | Cycle and center on a friendly post / select it in place |
| B | Show or hide the production catalogue |
| H | Open Vehicles or return to Squads |
| N | Change catalogue page when available |
| 1–8 | Choose a numbered entry on the current page |
| I | Repeat the last infantry choice |
| V | Repeat the last vehicle choice |
| R | Select surviving eligible soldiers from the latest request |
| X | Cancel placement, otherwise clear both pending requests |

### Reading the bottom panel

Select a unit to see its class and health. For groups, the panel shows infantry and vehicle counts, average health, and how many units are moving or attacking. Use **Last squad** to select the survivors of your latest squad deployment.

## Reinforcements

The reinforcement catalogue starts collapsed. Press **B** or click **Catalogue** to open it.

| Unit | Deployment | Capacity |
|---|---|---|
| Infantry | Squads of 4 soldiers | Up to 12 additional soldiers |
| Vehicles | Individual vehicles with AI drivers | Up to 4 additional vehicles |

**Vehicle roster**

Press **H** to see your faction's vehicles. Use **N** or click the page number to see more. The squad tab retains two vehicle shortcuts. Press **V** to repeat your last vehicle choice.

| Faction | Vehicles tested on Kashyyyk |
|---|---|
| Republic | TX-130, BARC, AT-RT, AT-TE, two LAAT/i variants, ARC-170, V-wing, Anakin's fighter |
| CIS | AAT, STAP, Hailfire, tank droid, two spider walkers, Vulture, tri-fighter, Belbullab, MAF, droid gunship |
| Rebel Alliance | Two combat speeders, Tauntaun, snowspeeder, X-wing, Y-wing, A-wing, transport |
| Empire | TX-130T, speeder bike, three AT-ST variants, AT-AT, TIE fighter, bomber, interceptor, shuttle |

Run **Play-Commander.bat gcw** for the Rebel Alliance and Empire on Kashyyyk. Use a wide, flat clearing for heavy walkers and aircraft. Aircraft use native AI and may struggle on ground maps without flight paths.

**How to deploy**

1. Click a numbered infantry or vehicle entry in the bottom catalogue. The catalogue folds away during placement.
2. Move your cursor over open ground. 🟢 Green means you can deploy. 🔴 Red means the spot is blocked.
3. Left-click to deploy or right-click to cancel. New infantry and crewed ground vehicles are selected automatically. Aircraft operate independently.

Reinforcements currently operate in sandbox mode, with no resource costs or production timers. Available units depend on your faction and map.

## Known Limitations

- Commander mode supports offline single-player matches. To switch from a deployed soldier, leave your vehicle and exit any scoped view first.
- Your soldier stays where you left them and can be killed while you command. You can keep directing troops until you're ready to respawn.
- Reinforcement placement follows the terrain. Avoid bridges, rooftops and tunnels.
- Units can struggle to reach destinations behind obstacles. Try giving them a closer waypoint first.

## Building from Source

**Setup.bat** builds the game for you. For a manual build or a closer look at how Commander works, see the developer documentation.

- [Windows build instructions](docs/build.md)
- [Camera, combat and reinforcement architecture](docs/architecture.md)
- [Testing and milestone history](docs/testing.md)

## Credits and Acknowledgments

Thank you to the maintainers and contributors of these projects for sharing their work.

- **[OpenSWBF2/OpenSWBF2](https://github.com/OpenSWBF2/OpenSWBF2)** provides the engine, Windows build system and game data staging used by bf2-rts. Setup downloads [revision 896dd36](https://github.com/OpenSWBF2/OpenSWBF2/tree/896dd36baaec71a6abbad7a366e8f38aeae9e6a0).
- **[OpenSWBF2/swbf2decomp](https://github.com/OpenSWBF2/swbf2decomp)** and **[Gametoast/swbf2decomp](https://github.com/Gametoast/swbf2decomp)** provided the reconstruction work and Steam reference used in early research into player state and the game loop.
- **[Empire Battlefront](https://github.com/cursedrama/empire-battlefront)** is the parent project where the cross-game experiments and bf2-rts prototype began.

Only the first repository is downloaded by setup. All game assets come from your own installation.
