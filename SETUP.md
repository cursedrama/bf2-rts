# Set up BF2 RTS on Windows

You need a 64-bit Windows PC and your own installed copy of **Star Wars Battlefront II (2005)**. This offline experiment uses the classic game's files. You can leave Empire at War uninstalled.

## 1. Install the tools once

- [Git for Windows](https://git-scm.com/download/win) downloads the engine. Use the default options.
- [Node.js LTS](https://nodejs.org/en/download) runs the setup script. No npm packages are needed.
- [Visual Studio 2022 Build Tools](https://aka.ms/vs/17/release/vs_BuildTools.exe) compiles the game. In the installer, select **Desktop development with C++**. In **Individual components**, check **MSVC v143 x64/x86 build tools** and **Windows 11 SDK (10.0.26100.0)**. Click **Install**. If you already have Visual Studio 2022, use **Modify** in Visual Studio Installer.

If prompted, restart Windows before continuing.

## 2. Get the mod

1. [Download the ZIP](https://github.com/cursedrama/bf2-rts/archive/refs/heads/main.zip).
2. Right-click it and choose **Extract All**. Pick a short, writable folder such as `C:\Mods\Commander`. Keep it outside the game installation.
3. Open the extracted **bf2-rts-main** folder. You should see **Setup.bat**, **Play-Commander.bat** and **src** together. Windows may hide the .bat extension.

## 3. Find GameData and build

1. In Steam, right-click the classic game in your Library and choose **Manage → Browse local files**. Open **GameData**. For other installations, look for the folder containing **BattlefrontII.exe** and **data**.
2. Click the File Explorer address bar and press **Ctrl+C** to copy the folder path.
3. Close any running Commander builds. Double-click **Setup.bat** in the extracted mod folder. Paste the path with **Ctrl+V** and press **Enter**. If you already set SWBF2_GAMEDATA, setup uses that folder automatically.
4. Leave the window open while setup downloads OpenSWBF2, builds the game and applies the mod. The first build can take several minutes. Wait for **Ready**.

Setup creates **OpenSWBF2** beside **bf2-rts-main**. Keep them together. It edits the engine checkout and links to your installed data. Keep the retail game installed and avoid editing files through those links. No game assets are included in the ZIP.

## 4. Try your first squad

Double-click **Play-Commander.bat** to start Kashyyyk. Choose a faction and press **F6** at soldier selection. Click an infantry name, move the cursor to open ground and left-click when the preview is green. Your new squad is selected automatically. Right-click open ground to move it. Press **F6** again to return to soldier selection.

Use the same launcher next time. [See all controls](README.md#controls).

## If something goes wrong

| Symptom | What to do |
|---|---|
| Missing Git, Node or C++ tools | Finish step 1, close the setup window and reopen it. |
| Cannot find mission.lvl | Copy the GameData path again. Check that it contains `data\_lvl_pc\mission.lvl`. |
| Download failed or unexpected checkout | Check your connection. Extract the ZIP into a fresh parent folder and retry. Leave any existing OpenSWBF2 work untouched. |
| MSB8020 or MSB8036 | Use Visual Studio Installer → Modify to add the toolset or SDK named in the error. |
| LNK1104 or file in use | Close the game and any running builds, then retry in a writable folder. |
| Missing VCRUNTIME or MSVCP DLL | Install the [Microsoft x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe). |
| Setup stopped | Copy the first error above that message into a [GitHub issue](https://github.com/cursedrama/bf2-rts/issues). Remove personal paths before posting. |

To update, close the game, extract the latest ZIP into a fresh parent folder and repeat steps 3 and 4. This keeps your previous build available.
