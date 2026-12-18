# Commander architecture

## Camera and input

CameraManager calls the extension after native camera setup for view zero. The spawn display suspends its update during independent command. When deployed, the chase camera keeps tracking the soldier. The extension overrides the rendered transform and uses a downward pitch of 0.96 radians. PlayerController routes the active soldier through the engine's clear-controls path. Network play, multiple local players, driving as the local player, scopes and remote control are excluded.

If you enter RTS from TPS, your soldier remains stationary and vulnerable. F6 returns to that soldier while alive. If the soldier dies during command, the camera remains active. F6 then returns to class selection after the normal respawn delay. Release movement keys and mouse buttons to resume soldier input. Camera height follows terrain. Buildings, tunnels and overhangs may obstruct sight. The original HUD remains. Blue squares mark eligible friendlies, yellow marks hover, green marks selection and gold lines connect selected units to their destinations. A brief red cursor indicates rejection. A green cursor confirms dispatch only. The cursor is drawn in the game and is independent of the Windows pointer.

## Selection, combat and navigation

**Attack orders** use small red squares for hostile soldiers and larger ones for vehicles. The hovered marker turns orange. Red lines show the selected group's target. Units pursue moving targets and hold when they have line of sight within 25 world units for infantry or 45 for tanks. Weapon constraints still apply. Markers are hidden when the ray to the unit center is obstructed. Each attacker checks its own line of sight before firing. A target that dies, becomes friendly or disappears releases the order. Orders also expire after 45 seconds or repeated navigation stalls. Right-click another enemy to switch targets or open ground to resume movement.

Right-click movement includes automatic fire. Soldiers and tank drivers keep their destinations while engaging visible threats within weapon constraints. Newly deployed units can engage even before their first AI state starts. No extra key is required.

Orders persist when you return to TPS. The native navigator handles obstacles while the order takes priority over autonomous goals. Normal decisions resume within 1.5 horizontal units for soldiers or 3.5 for vehicles, after 45 seconds, or after two stalls. Commander infantry try a direct route after one second without progress. Other bots wait four seconds. The second stall timeout is four seconds for both. The cursor uses CollisionManager::RayHit. A hit on open terrain allows a five-pixel tolerance if a second ray confirms the unit. Drag selection checks a ray to each projected center. Movement accepts upward-facing terrain or static collision surfaces and probes formation slots near the clicked elevation. A surface can still be unreachable by the AI. Reinforcement placement continues to use the terrain heightfield. Empty vehicles, passenger seats, the human player, enemies, remote units and dead soldiers are excluded. Current caps are 96 visible markers, 12 selected bots and 32 outstanding orders.

## Reinforcement placement and capacity

The panel buttons also accept clicks. On Kashyyyk press I or V, move the cursor onto open ground, then left-click to confirm or right-click to cancel. Green markers show the four spawn positions or an approximate vehicle footprint. Red means blocked. The checks sample the terrain, mission boundary, water, slope and nearby objects. Avoid roofs, tunnels and bridges because the cursor targets the heightfield. The latest completed squad is selected automatically in commander view.

**Infantry** use up to 12 additional character slots shared across the match, subject to the engine's 600-character ceiling and team capacity. The number in parentheses on I shows available soldiers. Four free slots are needed per squad. A confirmed request creates AI characters on the simulation turn, using the class selected at confirmation. It requires no command post or native bot vacancy. Casualties release slots for another deployment on the same team. They do not automatically respawn. Native combat, scoring and mission ticket rules still apply. A blocked request expires after five seconds. Soldiers already deployed stay in play.

**Vehicles** have four independent slots. Press V and click open ground. The panel shows the available faction model and remaining slots. Destruction frees a slot. A wreck can briefly occupy engine memory or block placement. P only controls camera navigation. Native vehicle pads operate normally. Each new vehicle gets one AI driver using a dedicated character slot. Additional passengers and gunners are left to the game. The panel shows the smaller of free driver and hull counts. A driver who survives a dismount still occupies a crew slot.

Newly crewed ground vehicles are selected automatically. Large orange squares mark friendly AI-driven ground vehicles. Selected units turn green. Deploy a squad, Shift-click the tank to add it, then right-click open ground to move both groups. Box selection also includes vehicles. Tanks receive wider spacing and use a direct route first, then retry with the pathfinder if stalled.

Click a numbered entry to start placement. Infantry names come from the mission roster, excluding heroes and non-soldier classes. Mission setup loads missing vehicle classes from the two active faction files. The catalogue checks the vehicle class and model geometry before offering each entry. Scripted ride and AI-only transport variants cannot take an assigned pilot and are omitted. Capacity counts reflect free slots. Production uses sandbox rules without credits or build timers. Run **Play-Commander.bat geo** for Geonosis Conquest, where the mod loads the Republic fighter tank from your local side data during mission setup.

[Manual build](build.md) · [Testing](testing.md) · [Back to README](../README.md)

## Commander HUD

The RmlUi document in **ui/commander.rml** uses **ui/commander.rcss** for styling. Running **node apply.mjs** stages both files in the sibling build's bin/Win64/Release/data/ui folder. Restart the game after staging style changes. No external images are needed.

The mission UI recognizes the bf2_commander table independently of the current menu. SupplyPanel opens the document, publishes changed values and closes it when leaving commander mode. CommanderUi.inl uses the RmlUi layout to hit-test the in-game cursor. While the document is shown, the Windows pointer no longer drives menu hover. Pressing a button captures input until release, and only releasing on the same button triggers a command. The bottom dock uses the same action routing as the strip. The squad tab shows six infantry classes and two vehicle shortcuts. The vehicle tab shows eight vehicles per page. The native catalogue is initialized only if opening the RmlUi document fails. Keyboard shortcuts remain available in either mode.

Selection details come from living friendly units. Health is the mean of each selected unit's health fraction, so a vehicle and an infantry unit have equal weight. Moving and attacking counts reflect active commander orders.
