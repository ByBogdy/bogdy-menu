# emulator B (listed as CNF): running ViceHook and Bogdy Menu under it

emulator B is a Windows layer for the Xbox Series files of GTA VI (a Rust program, `bin\emulator B.exe`, started by
`series-x.cmd` / `series-s.cmd`; the game folder in `game-dir.txt`, settings in `options.ini`). On leaderboards it
is listed as **CNF** (its author's handle). Looked at 2026-12-05 with the build packed that day (`BUILD.txt`:
commit 57b0877).

## How it runs the game (from its package, log and cached images)

- Like VIctory, it patches the title and loads it through the Windows loader (`LoadLibraryExW`) as
  `cache\images\emulator B-image-<hash>.dll`; the game is `emulator B-image-b99f876b74d4a77f.dll` (120 MB file, 176 MB
  mapped). Its other images (the title's DLLs: Bink, the BVH builder, libHttpClient, FidelityFX) are small.
- The game image keeps everything ViceHook uses (checked offline on the cached file):
  - PE32+, build stamp 1794606036 (Xbox Series 1.0.2.1);
  - the CodeView record names `game_scarlett_master.pdb`, so ViceHook 0.3.2's PDB-name check finds it;
  - the native handler scan finds 6,820 natives (the same as under VIctory), `PLAYER_PED_ID` at +0x4504480 with
    its prologue unpatched (ViceHook's tick hook goes there);
  - the game's TLS reads still go through `gs:[0x58]` (about 53,000 sites); emulator B patches the TLS index
    ("static TLS: redirected"), which ViceHook's TLS-slot search already handles.
- The title's threads are normal Windows threads of `emulator B.exe` (it pins them to the better cores).
- Controllers are read through SDL3 (`bin\SDL3.dll`), not XInput: DualSense, DualShock 4 and Xbox pads.
- It uses F9 (performance panel), F10 (its settings menu) and Alt+Enter.

## What was missing: a way in

emulator B loads no mods folder and documents no plugin hook. `emulator B.exe` imports `xinput1_4.dll` (not a KnownDLL), so
Windows looks in `bin\` first. ViceHook's `pad-support` branch adds `loader/xinput1_4.cpp`: built as
`xinput1_4.dll` and put in `bin\`, it hands every XInput export (names, and the unnamed ordinals 100-104 and 108
SDL asks for) to the system's DLL, and loads `<emulator B>\mods\ViceHook.dll`, which then loads the `.asi` plugins beside
it as usual. It writes `mods\ViceHookLoader.log`. Without `mods\ViceHook.dll` it only passes XInput through.

The loader was built with MinGW to check its export table (names and ordinals match the system DLL). It could
not be run here (Wine does not start in this sandbox).

## Bogdy Menu

- Knows emulator B by its program's name (`emulator B*.exe`): automatic hotkeys F7 / F8 / **F6** / F11 (Ghost Observer moves
  off F9), and F9 / F10 are reserved as emulator B's. Menu Settings > Hotkeys > Emulator says "emulator B (CNF)".
- Its data folder is `mods\Bogdy Menu` next to `BogdyMenu.asi`, as everywhere.

## First run in game (2026-12-05)

- Works: the loader loads ViceHook; ViceHook finds `emulator B-image-b99f876b74d4a77f.dll`, binds 6,820 natives, hooks
  the tick on PLAYER_PED_ID and loads Bogdy Menu; the overlay draws on emulator B's window; the menu (keyboard), noclip
  (keyboard), Ghost Observer / freecam and vehicle spawning work. The game's TLS slot under emulator B is 14.
- Broken: no controller in Bogdy Menu. emulator B saw only a DualSense (DS4Windows closed), through SDL; XInput saw
  nothing, so the menu's d-pad and noclip's sticks did nothing.
- Fix (ViceHook `pad-support`, commit "Pads: read the layer's SDL 3 gamepads too"): when SDL3.dll is loaded in
  the process, ViceHook opens the gamepads SDL sees (emulator B imports SDL_OpenGamepad, SDL_GetGamepadButton,
  SDL_GetGamepadAxis, SDL_UpdateGamepads, ...: polled, not events) and merges them with XInput pads; it hooks
  SDL_GetGamepadButton so the menu's d-pad, A and B don't also reach the game. the menu's noclip and freecam read
  sticks and triggers through ViceHook's new `getPadState` (looked up, so older ViceHook builds still load).

- Second run: crashed at once when ViceHook hooked SDL_GetGamepadButton (emulator B: "execute 0x0" from
  ViceHook.dll's detour, called by emulator B's input thread). The hook helper stored the original only after enabling
  the hook, so emulator B's thread, which polls that function all the time, called through a null original in between.
  Fixed: the original is stored before the hook goes live (other ViceHook hooks already did it that way).

- Third run: menu, pad, noclip, freecam, spawning and driving worked for a few minutes, then emulator B stopped with
  exit 0x887A0005 (DXGI_ERROR_DEVICE_REMOVED). emulator B's log: "host GPU device removed" in its own submission of 32
  command lists, no breadcrumbs (DRED unsupported); ViceHook's log has nothing at that moment (last line: Max
  Performance, 20 s before). This is emulator B's GPU path (its known "CNF keeps crashing on some PCs"; a manual fix is
  posted with its download), not a fault in ViceHook or Bogdy Menu: neither touches emulator B's D3D12 device. Two
  precautions anyway: ViceHook's overlay now renders in software (a hardware Direct2D target read every repaint
  back from the GPU, 33 MB a frame at 4K), and its SDL gamepads are forgotten once SDL shuts down.

## A second emulator B build (2026-12-05)

A fork of emulator B (GPL-3.0; source offered with its download), listed on leaderboards on its own. Its
package: `play.cmd` (a menu: Series X / S, resolution, the ultrawide mod, the NVIDIA setting 0x001abc0f that fixes
the "GPU device removed" crash) instead of `series-x.cmd`; extra `options.ini` keys (`recording_threads`,
`audio_gain`, `audio_reverb`, `keyboard`, `mouse_sensitivity`); saves and logs in `%APPDATA%\<fork folder>`; mouse and
keyboard play ported from emulator A (F2 frees the mouse, F10 settings); Streamline frame generation; optional
`bin\dxgi.dll` (VI-Ultrawide) and `bin\mfg\MFGUnlocker.dll`.

What matters for Bogdy Menu, checked in its files before testing: the program is still `bin\emulator B.exe` (so the menu's
emulator B detection and hotkeys apply), it still imports `xinput1_4.dll` (so the loader works), it maps the game as
`emulator B-image-*`, and it reads pads through SDL 3. Its keyboard comes through raw input (`GetRawInputData`), which
ViceHook doesn't block, so the menu's arrow keys could have reached the game too; in the test it didn't get in the
way.

Tested in game with the unchanged 0.8.1 emulator B zip: the loader, ViceHook, Bogdy Menu, the menu with keyboard and
controller, and the rest "as expected". One install mistake seen: copying plain emulator B's whole `bin` over the fork's
replaced its `emulator B.exe` and scripts, and its `play.cmd` then stopped with "not an option: recording_threads". Copy
only the zip's files.

## Status in 0.8.1

Shipped in the 0.8.1-alpha menu release (ViceHook from `pad-support`) as its own download, a separate emulator B zip (the other one is
the VIctory zip):
the same build laid out like emulator B's folder (`bin\xinput1_4.dll`, `mods\`), with its own `INSTALL.txt`
(`release\INSTALL-emulator B.txt`). Tested in game under emulator B: the loader, ViceHook,
Bogdy Menu, the menu with a DualSense (emulator B reads it through SDL; DS4Windows closed), noclip and the freecam with the
sticks and triggers, Ghost Observer, spawning and driving. Not tested yet: Alt+Enter full screen with the overlay,
the model changer, Xbox pads under emulator B (they should work through both XInput and SDL).

Ideas for later: read the game's TLS slot from its loader entry (`LDR_DATA_TABLE_ENTRY.TlsIndex`, x64 +0x6E), as
ViceHook's author suggested on pull request #3, instead of searching for it; ask emulator B's author for a plugin folder,
which would make the xinput1_4.dll loader unnecessary.

## Test install

`C:\Projects\vicehook-emu\emulator-B_test.cmd` (local, not committed) builds ViceHook + the loader from the `pad-support`
branch and Bogdy Menu, and installs them into emulator B: `bin\xinput1_4.dll`, `mods\ViceHook.dll`, `mods\BogdyMenu.asi`,
`mods\Bogdy Menu\`. Undo: delete `bin\xinput1_4.dll` and `mods\`.
