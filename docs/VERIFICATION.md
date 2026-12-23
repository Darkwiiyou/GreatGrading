# Build and verification

Use Visual Studio 2022 with Desktop development with C++ (x64), Python 3.11+ and a checkout of [Dirt Town Mod Loader 4.1.2](https://github.com/veilednet/DirtTownModLoader/tree/7527acffd9e87d4884522d23b0599870d9c35bd6) (SDK v5). Put DirtTownModLoader beside GreatGrading or set the DTML environment variable to its checkout directory. Run Build.cmd from GreatGrading. It compiles the plugin and test companion, runs conversion checks and creates CustomGradeProfiles.zip and GreatGrading-Installer.zip. The installer contains the same player ZIP, installer scripts and README. Only the plugin, mod.toml and README.md ship inside the player ZIP.

## Native wheel path

The loader exposes controlled machines, key edges, settings, messages and call hooks. The preset list itself belongs to the game executable. The analyzer's asset search did not locate a configurable hold_offset table. Addresses below are RVAs except machine and site fields. Each game ID is checked in both the manifest and DLL.

| Game | Direct / Action Wheel calls | Wheel builder | Step table | Label / selection reads | Native offset setter |
| --- | --- | --- | --- | --- | --- |
| 27601761 c0b48cb517ec | 945DEE / 9476DA | 1311F90 | 1E797E0 | 131220F / 947368 | CC2F00 |
| 27535554 8bc760ee0dcf | 967431 / 968B92 | 138D450 | 1F51BA0 | 138D6CF / 96889F | D30160 |

Both builders iterate nine entries. They read the grade definition through the machine's virtual method at byte offset 0x278 or 0x270 respectively. The definition contains step and limit at +8 and +12 in metres. The machine's current offset at +0x608 is the value compared for highlighting and written by the native setter. Action 0x19 reads the selected integer step count, multiplies by the machine step and passes metres to the native setter. The mod never writes to the machine or site.

At wheel open the plugin checks the previous table contents and changes only the 36 bytes of steps in process memory, temporarily enabling writes to that read-only data page. The next opening refreshes the same table. This keeps the original label formatting, highlighting, click and controller paths together. Mods replacing those same presets can conflict. Startup validates both table references, the loop count, method and offset reads, stock values and loader hook results. On a game update recheck all fields and call sites before adding a new build.

## Checks

From this folder after building, run the following with paths to the game copies and loader under test.

~~~powershell
python -B tests/native.py "D:\path\to\staging4" "D:\path\to\public" --loader "D:\path\to\version.dll"
~~~

The test uses the project's quiet_game helper, temporary game and profile directories, Steam app ID 5275590 and the real installer. It verifies ZIP equality on install and reinstall, INI preservation, loader recognition of the nine bindings, both hooked builders, native labels and highlight, selection through the game's dispatcher, a change while open, overwrite, reset, simultaneous keys, unsupported seat and machine, limits and restart. The test companion supplies a synthetic site and machine and calls a copy of the save handler with simulated key edges. The packaged DLL handles both native opens. No test companion belongs in a player installation.

Passed with loader 4.1.2 on staging4 27601761 and public 27535554. Conversion fixtures also passed all 301 steps from -3 to +3 m at 2 cm. The analyzer's separate DirtyLib release gate is outside this standalone plugin.

Version 1.1.0 uses two loader text edits on the game's default bindings.toml. The machines.hold_offset key goes from empty to V and player.camera_behind goes from V to Left Shift + V. The player's saved controls load separately. Both builds passed the upgrade from 1.0.0 with --previous and a repeat install. The tests parse the loader's generated defaults and trace the game reading bindings.toml on restart. They do not press V on a physical keyboard or resolve conflicts in custom player bindings.

For the remaining live check, drive a grade-capable machine in a solo site. Adjust Hold offset, tap Alt+2, change the offset and press V to recall it through the wheel. Verify keyboard focus, physical slot orientation, controller release, another machine, and a site save/reload. No multiplayer or live soil work was tested.
