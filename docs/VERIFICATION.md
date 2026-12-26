# Build and verification

Use Visual Studio 2022 with Desktop development with C++ (x64), Python 3.11+ and a checkout of [Dirt Town Mod Loader 4.1.6](https://github.com/veilednet/DirtTownModLoader/tree/e55a108dc09c130a7b1e6e84776880ff147724eb) (SDK v5, unchanged since 4.1.2). Put DirtTownModLoader beside GreatGrading or set the DTML environment variable to its checkout directory. Run Build.cmd from GreatGrading. It compiles the plugin and test companion, runs conversion checks and creates CustomGradeProfiles.zip and GreatGrading-Installer.zip. The installer contains the same player ZIP, installer scripts and README. Only the plugin, mod.toml and README.md ship inside the player ZIP.

## Native wheel path

The loader exposes controlled machines, key edges, settings, messages and call hooks. The preset list itself belongs to the game executable. The analyzer's asset search did not locate a configurable hold_offset table. Addresses below are RVAs except machine and site fields. Each game ID is checked in both the manifest and DLL.

| Game | Direct / Action Wheel calls | Wheel builder | Step table | Label / selection reads | Native offset setter |
| --- | --- | --- | --- | --- | --- |
| 27678834 b9b1e6c63227 | 9528D4 / 953CD7 | 1330410 | 1E87520 | 133068F / 9539E8 | CC14C0 |
| 27634278 778e4f870e24 | 94DC99 / 94F227 | 1333FD0 | 1EA0CC0 | 133424F / 94EE98 | CC14C0 |
| 27601761 c0b48cb517ec | 945DEE / 9476DA | 1311F90 | 1E797E0 | 131220F / 947368 | CC2F00 |
| 27535554 8bc760ee0dcf | 967431 / 968B92 | 138D450 | 1F51BA0 | 138D6CF / 96889F | D30160 |

All four builders iterate nine entries. They read the grade definition through the machine's virtual method at byte offset 0x278 or 0x270 respectively. The definition contains step and limit at +8 and +12 in metres. The machine's current offset at +0x608 is the value compared for highlighting and written by the native setter. Action 0x19 reads the selected integer step count, multiplies by the machine step and passes metres to the native setter. The mod never writes to the machine or site.

The 27634278 and 27678834 rows were derived from the installed EXEs (SHA-256 `d89a27086e3216095316de691b247a2f03c538ccd04f6ec7aaa48a646bdb8876` and `d5d5657287bd2b4af0d50043383cdae79b471dfb2a3b7a1c868b30ab93712ae8`): the unique stock step table, the two `lea` references to it, the builder signature (`ff 90` grade method, `cmp rsi, 9` at +0x76, the `c5 f8 2e b5` sequence at +0x41E), and the two relative call sites to the builder. The native test's site offsets follow the loader's own per-build tables (machine list, player owners, control/seat kind); the selection dispatcher and its site capture position were taken from the `.pdata` function containing the selection read (`[rbx+0x60]` on both new builds).

At wheel open the plugin checks the previous table contents and changes only the 36 bytes of steps in process memory, temporarily enabling writes to that read-only data page. The next opening refreshes the same table. This keeps the original label formatting, highlighting, click and controller paths together. Mods replacing those same presets can conflict. Startup validates both table references, the loop count, method and offset reads, stock values and loader hook results. On a game update recheck all fields and call sites before adding a new build.

## Checks

From the repository root after building, run the following with paths to the game copies and loader under test.

~~~powershell
python -B tests/native.py "D:\path\to\staging4" "D:\path\to\public" --loader "D:\path\to\version.dll"
~~~

The test uses the project's quiet_game helper, temporary game and profile directories, Steam app ID 5275590 and the real installer. It verifies ZIP equality on install and reinstall, INI preservation, loader recognition of the nine bindings, both hooked builders, native labels and highlight, selection through the game's dispatcher, a change while open, overwrite, reset, simultaneous keys, unsupported seat and machine, limits and restart. The test companion supplies a synthetic site and machine and calls a copy of the save handler with simulated key edges. The packaged DLL handles both native opens. No test companion belongs in a player installation.

Passed with loader 4.1.6 on staging5 27678834, staging4 27634278, staging4 27601761 and public 27535554, including the upgrade from 1.1.1 with preset recall on restart. Conversion fixtures also passed all 301 steps from -3 to +3 m at 2 cm. The analyzer's separate DirtyLib release gate is outside this standalone plugin.

Staging5 no longer writes a game run log at the menu stage, so the test's binding confirmation falls back to the generated `mods/.cache/bindings.toml` when no run log appears; when a run log exists it is still required to confirm `bindings: defaults from` and reject parser errors.

## Launch regression in 1.1.0

The 1.1.0 release set the rear camera to `Left Shift + V`. Dirt Town rejected that value with `player.camera_behind.key does not read`. The old test stopped on the loader's file read, before the game validated the controls. A fatal dialog can leave the process running. A live process alone cannot establish success.

Version 1.1.1 keeps `machines.hold_offset` on V and assigns `player.camera_behind` to Home, unused in both stock keyboard layouts. Only the manifest and README changed inside the player ZIP. The DLL is unchanged. The new test waits on each launch for the game to confirm `bindings: defaults from` in its own process log and checks for parser errors. It also verifies the generated keyboard and controller defaults with normal loader settings.

The published 1.1.0 ZIP reproduced the launch error on staging4. With 1.1.1 both supported builds passed the upgrade from 1.1.0, control loading, all nine fixture selections and a repeat installation with preset recall on restart. To repeat the upgrade test, append `--previous "path/to/1.1.0/CustomGradeProfiles.zip"` to the command above.

For the remaining live check, drive a grade-capable machine in a solo site. Adjust Hold offset, tap Alt+2, change the offset and press V to recall it through the wheel. Verify Home for the rear camera, keyboard focus, physical slot orientation, controller release, another machine, and a site save/reload. No multiplayer or live soil work was tested.
