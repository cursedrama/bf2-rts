# Manual Windows build for developers

Use an x64 Visual Studio developer PowerShell with Git, Node.js and the C++ desktop tools. Put both repositories side by side. The commands below start at the root of this repository, in a folder named bf2-rts. Use a dedicated checkout because apply.mjs edits eleven upstream files and adds eight source files. It verifies the revision and refuses unexpected edits.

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
MSBuild.exe BattlefrontII.vcxproj /p:Platform=x64 /p:BuildProjectReferences=false /p:TargetName=BF2CommanderFleet /p:SWBF2_NOSTAGE=true @flags
if ($LASTEXITCODE) { throw 'Commander build failed' }
Set-Location ../bf2-rts
.\Play-Commander.bat
~~~

The flags above reproduce the local VS 2019 toolset. With upstream's recommended VS 2022 and SDK 10.0.26100.0, keep only the Configuration flag in $flags. The baseline stages retail data using directory junctions. Keep SWBF2_VENDOR_X64 unset for offline play. The second build reuses that staging and writes BF2CommanderFleet.exe beside the baseline. Neither executable belongs in the retail folder.

[Architecture](architecture.md) · [Testing](testing.md) · [Back to README](../README.md)
