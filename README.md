# BF2 RTS · Commander camera

An experimental offline commander view for [OpenSWBF2](https://github.com/OpenSWBF2/OpenSWBF2/tree/896dd36baaec71a6abbad7a366e8f38aeae9e6a0). C4 adds a text-only faction production catalogue. The commander uses native collision picking for selection, movement and attack and keeps one Conquest simulation running while the player switches views. This repository contains the camera extension and integration tooling. Supply your own classic game data. Setup downloads the engine.

## Getting started on Windows

**[Follow the beginner setup guide](SETUP.md)** for tool downloads and step-by-step instructions. Install the prerequisites, [download the ZIP](https://github.com/cursedrama/bf2-rts/archive/refs/heads/main.zip), extract it and double-click **Setup.bat**. Paste your 2005 game's **GameData** folder path. When setup says **Ready**, open **Play-Commander.bat**.

## Play

Run **Play-Commander.bat** after building. Choose a faction, then press **F6 on the soldier selection screen** before deploying. The commander camera starts at a friendly post. No player soldier is spawned. Press F6 again to return to class selection and deploy normally. The launcher opens a 1280×720 window.

| Input | Action |
| --- | --- |
| F6 | Toggle commander view from class selection or unscoped infantry |
| WASD | Pan relative to camera heading |
| Mouse wheel | Zoom from 12 to 145 world units |
| Middle mouse + horizontal drag | Orbit the ground pivot |
| Middle mouse + vertical drag | Tilt between about 24 and 85 degrees |
| Left click / drag | Select a friendly soldier or AI-driven hover vehicle / box select up to 12 |
| Shift + click / drag | Toggle one bot / add a group |
| Left click empty space | Clear selection |
| Right click an enemy collider | Focus fire on the marked soldier or vehicle |
| Right click a ground surface | Send selected bots to separate spots around the clicked point |
| P / click a friendly diamond | Cycle and center on a friendly post / select it in place |
| B | Show or hide the production catalogue |
| 1–6 | Choose an infantry class on the current page and place a squad of four |
| 7–8 | Choose a loaded faction vehicle with a driver |
| I | Repeat the last infantry choice |
| V | Repeat the last vehicle choice |
| R | Select surviving eligible soldiers from the latest request |
| X | Cancel placement, otherwise clear both pending requests |

### Reinforcements

The panel buttons also accept clicks. On Kashyyyk press I or V, move the cursor onto open ground, then left-click to confirm or right-click to cancel. Green markers show the four spawn positions or an approximate vehicle footprint. Red means blocked. The checks sample the terrain, mission boundary, water, slope and nearby objects. Avoid roofs, tunnels and bridges because the cursor targets the heightfield. The latest completed squad is selected automatically in commander view.

**Infantry** use up to 12 additional character slots shared across the match, subject to the engine's 600-character ceiling and team capacity. The number in parentheses on I shows available soldiers. Four free slots are needed per squad. A confirmed request creates AI characters on the simulation turn, using the class selected at confirmation. It requires no command post or native bot vacancy. Casualties release slots for another deployment on the same team. They do not automatically respawn. Native combat, scoring and mission ticket rules still apply. A blocked request expires after five seconds. Soldiers already deployed stay in play.

**Vehicles** have four independent slots. Press V and click open ground. The panel shows the available faction model and remaining slots. Destruction frees a slot. A wreck can briefly occupy engine memory or block placement. P only controls camera navigation. Native vehicle pads operate normally. Each new vehicle gets one AI driver using a dedicated character slot. Additional passengers and gunners are left to the game. The panel shows the smaller of free driver and hull counts. A driver who survives a dismount still occupies a crew slot.

Newly crewed vehicles are selected automatically. Large orange squares mark friendly AI-driven hover vehicles. Selected units turn green. Deploy a squad, Shift-click the tank to add it, then right-click open ground to move both groups. Box selection also includes vehicles. Tanks receive wider spacing and use a direct route first, then retry with the pathfinder if stalled.

Click a numbered entry to start placement. Infantry names come from the mission roster, excluding heroes and non-soldier classes. Only supported hover models loaded for your faction appear. Capacity counts reflect free slots. Production uses sandbox rules without credits or build timers. Run **Play-Commander.bat geo** for Geonosis Conquest, where the mod loads the Republic fighter tank from your local side data during mission setup.

If you enter RTS from TPS, your soldier remains stationary and vulnerable. F6 returns to that soldier while alive. If the soldier dies during command, the camera remains active. F6 then returns to class selection after the normal respawn delay. Release movement keys and mouse buttons to resume soldier input. Camera height follows terrain. Buildings, tunnels and overhangs may obstruct sight. The original HUD remains. Blue squares mark eligible friendlies, yellow marks hover, green marks selection and gold lines connect selected units to their destinations. A brief red cursor indicates rejection. A green cursor confirms dispatch only. The cursor is drawn in the game and is independent of the Windows pointer.

**Attack orders** use small red squares for hostile soldiers and larger ones for vehicles. The hovered marker turns orange. Red lines show the selected group's target. Units pursue moving targets and hold when they have line of sight within 25 world units for infantry or 45 for tanks. Weapon constraints still apply. Markers are hidden when the ray to the unit center is obstructed. Each attacker checks its own line of sight before firing. A target that dies, becomes friendly or disappears releases the order. Orders also expire after 45 seconds or repeated navigation stalls. Right-click another enemy to switch targets or open ground to resume movement.

Right-click movement includes automatic fire. Soldiers and tank drivers keep their destinations while engaging visible threats within weapon constraints. Newly deployed units can engage even before their first AI state starts. No extra key is required.

Orders persist when you return to TPS. The native navigator handles obstacles while the order takes priority over autonomous goals. Normal decisions resume within 1.5 horizontal units for soldiers or 3.5 for vehicles, after 45 seconds, or after two stalls. Commander infantry try a direct route after one second without progress. Other bots wait four seconds. The second stall timeout is four seconds for both. The cursor uses CollisionManager::RayHit. A hit on open terrain allows a five-pixel tolerance if a second ray confirms the unit. Drag selection checks a ray to each projected center. Movement accepts upward-facing terrain or static collision surfaces and probes formation slots near the clicked elevation. A surface can still be unreachable by the AI. Reinforcement placement continues to use the terrain heightfield. Empty vehicles, passenger seats, the human player, enemies, remote units and dead soldiers are excluded. Current caps are 96 visible markers, 12 selected bots and 32 outstanding orders.

## Manual Windows build for developers

Use an x64 Visual Studio developer PowerShell with Git, Node.js and the C++ desktop tools. Put both repositories side by side. The commands below start inside this repository. Use a dedicated checkout because apply.mjs edits seven upstream files and adds seven source files. It verifies the revision and refuses unexpected edits.

~~~powershell
git clone https://github.com/OpenSWBF2/OpenSWBF2.git ../OpenSWBF2
git -C ../OpenSWBF2 checkout -b experiment/bf2-commander 896dd36baaec71a6abbad7a366e8f38aeae9e6a0
$env:SWBF2_GAMEDATA = Read-Host 'Absolute path to your retail GameData folder'
Set-Location ../OpenSWBF2
$flags = @('/p:Configuration=Release','/p:PlatformToolset=v142','/p:WindowsTargetPlatformVersion=10.0.19041.0')
MSBuild.exe BattlefrontII.sln /t:BattlefrontII /p:Platform=Win64 @flags
if ($LASTEXITCODE) { throw 'Baseline build failed' }
Set-Location ../bf2-rts
node apply.mjs
if ($LASTEXITCODE) { throw 'Integration failed' }
Set-Location ../OpenSWBF2
MSBuild.exe BattlefrontII.vcxproj /p:Platform=x64 /p:BuildProjectReferences=false /p:TargetName=BF2CommanderC4 /p:SWBF2_NOSTAGE=true @flags
if ($LASTEXITCODE) { throw 'Commander build failed' }
Set-Location ../bf2-rts
.\Play-Commander.bat
~~~

The flags above reproduce the local VS 2019 toolset. With upstream's recommended VS 2022 and SDK 10.0.26100.0, keep only the Configuration flag in $flags. The baseline stages retail data using directory junctions. Keep SWBF2_VENDOR_X64 unset for offline play. The second build reuses that staging and writes BF2CommanderC4.exe beside the baseline. Neither executable belongs in the retail folder.

## Architecture and checks

CameraManager calls the extension after native camera setup for view zero. The spawn display suspends its update during independent command. When deployed, the chase camera keeps tracking the soldier. The extension overrides the rendered transform and uses a downward pitch of 0.96 radians. PlayerController routes the active soldier through the engine's clear-controls path. Network play, multiple local players, driving as the local player, scopes and remote control are excluded.

Run **test.cmd** from a Visual Studio developer shell in this folder. It checks ten toggle cycles, held keys, deployment loss, pan, rotation, tilt, zoom limits, selection, group spacing, duplicate requests, expiry, team changes, cancellation and roster capacity.

C3.8 scripted tests confirmed direct clicks on friendly infantry and armor, hostile soldiers and vehicles, drag selection, terrain and elevated static destinations, and rejection of steep geometry. Kashyyyk selected one soldier on click and nine units by rectangle.

C3.7 ran 900 frames on both Geonosis and Kashyyyk. The scripted test entered commander view without a soldier, deployed reinforcements, returned to class selection, spawned through the native display, entered RTS again and stayed in command through soldier death before returning to class selection.

C3.6 scripted checks confirmed that a tank and four soldiers fired on the designated Geonosis soldier and released the order on target loss. A second run replaced all five attack orders with terrain movement. Two soldiers stopped short. On Kashyyyk the surviving group switched from infantry to a hostile vehicle and fired on that vehicle.

The C3.5 smoke test monitors weapon fire timestamps during a mixed movement order near enemies. Geonosis recorded 58 infantry and six tank firing events, with one soldier stalled 7.98 units short. Kashyyyk recorded 20 infantry and two tank firing events and all five units reached their arrival tolerances. Both runs finished at frame 601.

The C3.4 tests selected a tank with four soldiers on Geonosis and Kashyyyk. All five reached their assigned tolerances on both routes. Four vehicles had drivers on each map at turn 465. Kashyyyk also had 12 commander infantry active. Both tests returned to TPS and exited at frame 601.

The C3.3 scripted tests on Kashyyyk and Geonosis each deployed four Republic tanks, rejected a fifth and deployed a replacement after a loss. Kashyyyk reached 15 hover entities while the native pad tracker peak stayed at 11. Both tests ran for 601 frames.

The C3.2 offline Geonosis reference at turn 1,500 matched the baseline state 0x8B7A2910. The C3.2 scripted Kashyyyk test added three squads to 17 living team members, rejected a fourth at capacity and redeployed four casualties using the same character records. The run finished at frame 601. All four soldiers reached their slots on an open route. Two stopped short on a route near a barricade.

The C3.1 scripted Kashyyyk run rejected a blocked vehicle site, cancelled placement, deployed four soldiers around the selected point and built a vehicle at the second target. It selected the squad, returned to chase view and exited successfully after 601 frames.

The C3 scripted Kashyyyk check requested infantry on turn 326 and a vehicle on 328. The vehicle appeared on 329, four soldiers arrived by 351 and squad selection succeeded on 456. The run finished at frame 601.

For C2, an isolated build with BF2_COMMANDER_SMOKE defined ran an idle soldier through a scripted 601-frame Geonosis test. One selected bot went from 11.73 to 1.50 units away. A box selected six friendlies and all six received paths on the next turn. Four reached their slots, two retried and timed out near a building. The camera returned to chase mode on frame 210 while movement continued. The interactive build uses the physical F6 key. See bin/Win64/Release/c4-play.log for Commander transitions.

Manual checks include repeated F6 toggles while bots fight, holding fire during a transition, pausing, dying, respawning and exiting the match. No game binaries, retail data, logs or upstream checkout are distributed here.

## Credits and thanks

Thank you to the maintainers and contributors of these projects for sharing their work.

- **[OpenSWBF2/OpenSWBF2](https://github.com/OpenSWBF2/OpenSWBF2)** provides the engine, Windows build system and game data staging used by Commander. Setup downloads [revision 896dd36](https://github.com/OpenSWBF2/OpenSWBF2/tree/896dd36baaec71a6abbad7a366e8f38aeae9e6a0).
- **[OpenSWBF2/swbf2decomp](https://github.com/OpenSWBF2/swbf2decomp)** and **[Gametoast/swbf2decomp](https://github.com/Gametoast/swbf2decomp)** provided the reconstruction work and Steam reference used in early research into player state and the game loop.
- **[Empire Battlefront](https://github.com/cursedrama/empire-battlefront)** is the parent project where the cross-game experiments and commander prototype began.

Only the first repository is downloaded by setup. All game assets come from your own installation.
