# Bogdy Menu changelog

Our versions are `BOGDY_MENU_VERSION_STRING` in `src/version.h`. Credits and licences: `NOTICE`.

## Bogdy Menu 0.3.1 (2026-12-13)

Changed (names)
- Names: the source, data files, scripts, docs and CI name only Bogdy Menu; credits and licences live in `NOTICE`
  (and `NOTICE-SOURCES.txt` for the pinned download locations). the shared header is now
  `src/menu.h` and its macros are `MENU_*`, the banner credit reads "credits: NOTICE", and the start log no longer prints a
  second version. `scripts/check-names.ps1` (run in CI) keeps it that way. No feature or behaviour change; the data
  folder stays `BogdyMenu\`.
- The package ships `NOTICE.txt` instead of `CREDITS.md`.

Fixed
- **F10 engine settings win**: while the VIctory-AMD F10 menu is open, Bogdy Menu closes, stops a hotkey
  capture or text entry and releases its input hold, so the arrows and Enter go only to the engine menu.
- **Alt+F4 closes the window again**: F4 (Ghost Observer) no longer reacts when Alt is held; releases are still
  forwarded so no key stays stuck (unit tested).
- **Hotkeys under VIctory-AMD**: automatic keys are now F2 menu, F3 clean recording, F4 Ghost Observer, F11 noclip.
  F6 is left to the engine's cursor lock (and F5 to on-foot mode); both can no longer be bound.
- The log records each menu open/close, to help with input reports.
- **One press spawns one vehicle** (issue #162). ViceHook can report one physical press more than once: under
  VIctory-AMD it reads the pad through both XInput and SDL 3, and keyboard auto-repeat also arrives as key-downs.
  The menu counted every key-down as a new press. A press is now an up-to-down edge of the merged key state, with a
  short debounce (src/input_core.h, unit tested). The spawner also no longer makes a second request when the game
  already accepted the first one (the ViceHook fallback and the retry could each add a vehicle), and ignores a
  repeat request for the same model within half a second.
- **Pad navigation** (issue #165): the menu now reads the pad itself every frame (ViceHook's getPadState, else
  XInput) and merges it with the keyboard handler, so the d-pad, A/B and RB + d-pad left work even when the pad
  buttons don't reach the keyboard handler. No pad: it looks again once a second.

New
- **Fast Health Regeneration** (Player): health refills by itself 1.5 s after the last hit. Credit in
  NOTICE (MIT).
- **Grip** (Vehicle Options, 1x-5x, default 1x = off): a speed-dependent downforce for more grip in corners.
  Credit in NOTICE (MIT).
## Bogdy Menu 0.3.0 (2026-12-08)

Fixed
- **The menu loads again under VIctory-AMD V1.5** (Windows error 126): the engine loads `mods\` by full path in name
  order, so BogdyMenu.asi came before ViceHook.dll. ViceHook.dll is now delay-loaded from the .asi folder.

New
- **Premium notifications**: black and gold cards with the new BY BOGDY logo.
- **Start screen** (opt-in): black and gold overlay over the title's start screen. Off by default; turn it on with
  `enabled=1` in `mods\BogdyMenu\startscreen.ini` and restart.
- New logo embedded (notification icon, start screen).

## Bogdy Menu 0.2.0 (2026-12-07)

New
- **Phone Remote** (VIctory-AMD only): scan a QR code and your phone's browser becomes a control page (god mode,
  never wanted, heal, repair, scenes, hour, weather, game speed, cinema camera, FPS). Home network only, no app,
  no internet. Off by default; a new random key every time it is switched on; only a fixed list of actions.
  The connection is not encrypted: use it at home. If Windows asks about the firewall, allow it (marking your home network as Private is recommended).
- **Scenes**: four moods (Sunset Drive, Night Storm, Foggy Morning, Quiet City) and four slots of your own, with an
  optional outfit.
- **Cinema Camera**: mark points with the freecam and fly smoothly through them. Needs the script camera.

## Bogdy Menu 0.1.1 (2026-12-06)

Changed
- **Headings use the overlay font.** The image-letter page titles and their font images are gone (their image
  folder and the Menu Settings toggle); every title is drawn in the overlay's own Segoe UI, as rows are.
  The old headings line in the settings file is ignored.
- **No place list is shipped.** `locations.txt` is no longer in the zip. Locations (main menu and Teleport &
  Bookmarks > Saved Locations) only shows up when you put your own `locations.txt` in the `BogdyMenu` folder
  (`id | x | y | z | region | district | category | flags | name | area`); everything else is unchanged.
- **Neutral wording.** Menu texts, README, credits and install notes name "the supported title" instead of the
  game; the trademark note is now generic. Attributions kept in NOTICE.
- Engine handshake exports (`bogdy_engine_menu_open`, `bogdy_menu_hold`) unchanged.

## Bogdy Menu 0.1.0 (2026-12-06)

Added
- **Bogdy Menu name and credit**: banner wordmark "BOGDY / MENU", a credit line under it on every theme, start
  notification "Bogdy Menu v0.1.0 ready", About and Credits pages with every licence. The previous site line and
  logo art are gone (`data\banner.png`, `art\`). Data folder `BogdyMenu\` and `BogdyMenu.asi`.
- **Bogdy Noir** (default) and **Bogdy Sunset** built-in themes: graphite + champagne gold like the VIctory-AMD F1
  overlay, and the launcher's gold and sunset pink. Christmas (Limited) and the other themes stay.
- **VIctory-AMD layer** (`victory-amd.exe` or `bogdy*.exe`, or `BOGDY_MENU_LAYER=bogdy`): automatic keys F2 menu, F6 clean recording,
  F4 Ghost Observer, F11 noclip; F1, F7, F8, F9 and F10 are reported as the engine's keys if you pick them.
- **Engine handshake (optional)**: when the engine exports `bogdy_engine_menu_open`, the menu won't open over the
  engine's F1 menu; when it exports `bogdy_menu_hold(mask)`, the menu asks it every frame to hold the pad buttons and
  keyboard navigation keys it is using, so they don't reach the game. Without the exports nothing changes.
- **Spanish / English** (Bogdy Menu > Language: Auto follows Windows or `BOGDY_MENU_LANG`, English, Espanol): row
  names, page titles, notifications, footer, main descriptions. Built from `tools/i18n_es.py`.
- **Bogdy Menu page**: version, engine and its version, language, key cheat-sheet, pad options,
  credits. **Favourites** (Tab pins / unpins any row) and **Search Every Menu**.
- **Pad options**: left stick navigation with a deadzone (default off, 35 %), and an experimental d-pad release check
  for a menu that keeps scrolling by itself.
- CI: build, layer check, Spanish strings check, the simulator, and the release zip
  `BogdyMenu-<ver>-victory.zip` (+ `.sha256`) with an exact, SHA-256-pinned `ViceHook.dll`.

Fixed
- Simulator: copies the data subfolders, and picks Save Current Location by name.
