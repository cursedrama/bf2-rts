# Testing and milestone history

## Local checks

Run **test.cmd** from a Visual Studio developer shell at the repository root. It checks ten toggle cycles, held keys, deployment loss, pan, rotation, tilt, zoom limits, selection, group spacing, duplicate requests, expiry, team changes, cancellation and roster capacity.

Manual checks include repeated F6 toggles while bots fight, holding fire during a transition, pausing, dying, respawning and exiting the match. No game binaries, retail data, logs or upstream checkout are distributed here.

## Scripted test results

### Faction vehicles

For a smoke build, set BF2_RTS_FLEET_BATCH to 0, 4 or 8 to try up to four consecutive vehicles at open sites. Use BF2_RTS_TEST_SIDE2=1 for the opposing team. On Kashyyyk Conquest, spawn and pilot assignment succeeded for 9 Republic, 11 CIS, 8 Rebel and 10 Imperial models across both eras. This checks creation and seating. Aircraft navigation and combat were not verified for every class. The UI test opened Vehicles, changed pages, deployed an AT-RT and returned to the squad tab.

### C4.3

Kashyyyk completed 900 frames for the Republic at 1280×720 and CIS at 1600×900. The scripted pointer selected the second infantry class and a supported vehicle from the RmlUi catalogue. The Republic capture showed four infantry and one vehicle attacking. The CIS single-unit capture showed an Assault Droid and its health. Right-clicking the selection panel and dragging from it onto terrain preserved both groups.

### C4.2

The Kashyyyk smoke test clicks Catalogue twice, previews and cancels each reinforcement type, then drags off the strip. Both 1280×720 and 1600×900 runs completed 900 frames. At 1600×900 the five-unit selection survived a right-click on the status strip and a drag from the strip to terrain. A later ground order succeeded.

### C4.1

Kashyyyk ran for 900 frames on both sides. Window captures confirmed the Republic strip with five selected units, eight free infantry slots and three free vehicles, and the CIS strip after soldier death. Use a window capture to inspect the final Direct3D overlay. The built-in screenshot omits it.

### C4

On Kashyyyk, the Republic catalogue test deployed a BARC speeder and four Heavy Troopers. The CIS test deployed a STAP and four Assault Droids. Both runs completed successfully.

### Earlier milestones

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

[Manual build](build.md) · [Architecture](architecture.md) · [Back to README](../README.md)

## Windowed Alt regression

In a visible match, tap and release Alt while moving, then try Alt with Space. Confirm that the game continues advancing without another click or keypress. Test Alt+Tab and Alt+F4 separately. The commander build suppresses keyboard menu activation (including F10 and Alt+Space) while leaving DirectInput bindings intact.

A targeted window-message test on Kashyyyk entered Windows menu mode before the fix and stayed out of it after the fix. The 900-frame run completed. This test exercises the window procedure independently of the soldier animation.
