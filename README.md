# BF2 RTS · Commander camera

An experimental offline commander view for [OpenSWBF2](https://github.com/OpenSWBF2/OpenSWBF2/tree/896dd36baaec71a6abbad7a366e8f38aeae9e6a0). C2 keeps one Geonosis Conquest simulation running while the player switches views. This repository contains the camera extension and integration tooling. Supply your own game data and a separate upstream checkout.

## Play

Run **Play-Commander.bat** after building. Deploy as infantry in third person and leave the scope off. The launcher opens a 1280×720 window.

| Input | Action |
| --- | --- |
| F6 | Toggle between soldier and overhead view |
| WASD | Pan relative to camera heading |
| Mouse wheel | Zoom from 12 to 145 world units |
| Middle mouse + horizontal drag | Orbit the ground pivot |
| Middle mouse + vertical drag | Tilt between about 24 and 85 degrees |
| Left click / drag | Select a friendly infantry bot / box select up to 12 |
| Shift + click / drag | Toggle one bot / add a group |
| Left click empty space | Clear selection |
| Right click terrain | Send selected bots to separate spots around the clicked point |

The soldier stays in the match, stationary and vulnerable. Release movement keys and mouse buttons to resume soldier input. Camera height follows terrain. Buildings, tunnels and overhangs may obstruct sight. The original HUD remains. Blue squares mark eligible friendlies, yellow marks hover, green marks selection and gold lines connect selected units to their destinations. A brief red cursor indicates rejection. A green cursor confirms dispatch only. The cursor is drawn in the game and is independent of the Windows pointer.

Orders persist when you return to TPS. The native navigator handles obstacles while the order takes priority over autonomous goals. Normal decisions resume within 1.5 horizontal units, after 45 seconds, or following two four-second periods without sufficient progress. Destinations use the heightfield. Roads under structures, rooftops, bridges and indoor levels can produce unreachable points. Selection uses projected positions and can include units behind geometry. Vehicles, the human player, enemies, remote units and dead soldiers are excluded. Current caps are 96 visible markers, 12 selected bots and 32 outstanding orders.

## Windows build

Use an x64 Visual Studio developer PowerShell with Git, Node.js and the C++ desktop tools. Put both repositories side by side. The commands below start inside this repository. Use a dedicated checkout because apply.mjs edits three upstream files and adds four source files. It verifies the revision and refuses unexpected edits.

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
MSBuild.exe BattlefrontII.vcxproj /p:Platform=x64 /p:BuildProjectReferences=false /p:TargetName=BF2CommanderC2 /p:SWBF2_NOSTAGE=true @flags
if ($LASTEXITCODE) { throw 'Commander build failed' }
Set-Location ../bf2-rts
.\Play-Commander.bat
~~~

The flags above reproduce the local VS 2019 toolset. With upstream's recommended VS 2022 and SDK 10.0.26100.0, keep only the Configuration flag in $flags. The baseline stages retail data using directory junctions. Keep SWBF2_VENDOR_X64 unset for offline play. The second build reuses that staging and writes BF2CommanderC2.exe beside the baseline. Neither executable belongs in the retail folder.

## Architecture and checks

CameraManager calls the extension after native camera setup for view zero. The chase camera keeps tracking the soldier. The extension overrides the rendered transform and uses a downward pitch of 0.96 radians. PlayerController routes the active soldier through the engine's clear-controls path. Network play, multiple local players, vehicles, scopes and remote control are excluded.

Run **test.cmd** from a Visual Studio developer shell in this folder. It checks ten toggle cycles, held keys, deployment loss, pan, rotation, tilt, zoom limits, selection and group spacing.

The offline Geonosis reference at turn 1,500 matched the baseline state 0x8B7A2910. An isolated build with BF2_COMMANDER_SMOKE defined ran an idle soldier through a scripted 601-frame Geonosis test. One selected bot went from 11.73 to 1.50 units away. A box selected six friendlies and all six received paths on the next turn. Four reached their slots, two retried and timed out near a building. The camera returned to chase mode on frame 210 while movement continued. The interactive build uses the physical F6 key. See bin/Win64/Release/c2-play.log for Commander transitions.

Manual checks include repeated F6 toggles while bots fight, holding fire during a transition, pausing, dying, respawning and exiting the match. No game binaries, retail data, logs or upstream checkout are distributed here.
