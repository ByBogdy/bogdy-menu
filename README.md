# Bogdy Menu

**Bogdy Menu** by ByBogdy (MIT), made for the VIctory-AMD (Bogdy) engine. Licences, credits and third-party notices:
[`NOTICE`](NOTICE) and [`LICENSE`](LICENSE). Report problems [here](https://github.com/ByBogdy/bogdy-menu/issues).

**Bogdy Menu** de ByBogdy (MIT), hecho para el motor VIctory-AMD (Bogdy). Licencias, créditos y avisos de terceros:
[`NOTICE`](NOTICE) y [`LICENSE`](LICENSE). Los problemas se reportan [aquí](https://github.com/ByBogdy/bogdy-menu/issues).
## New in 0.3.1 / Nuevo en 0.3.1

- **One press, one vehicle / Una pulsación, un vehículo**: the spawner no longer makes two (#162). / El generador ya no crea dos (#162).
- **Controller fixed / Mando arreglado**: the menu reads the pad itself; hold RB and press d-pad left to open it (#165). / El menú lee el mando directamente; mantén RB y pulsa izquierda en la cruceta para abrirlo (#165).
- **Fast Health Regeneration / Regeneración rápida de salud** (Player / Jugador) and / y **Grip / Agarre** (Vehicle Options / Opciones de vehículo).

## New in 0.3.0 / Nuevo en 0.3.0

- **Loads properly under VIctory-AMD V1.5 / Carga bien en VIctory-AMD V1.5** (Windows error 126 fixed / error 126 de Windows corregido).
- **Premium notifications / Notificaciones premium**: black and gold, new logo. / Negro y oro, logo nuevo.
- **Start screen / Pantalla de inicio** (opt-in): `enabled=1` in / en `mods\BogdyMenu\startscreen.ini`.

## New in 0.2.0 / Nuevo en 0.2.0

- **Phone Remote / Mando móvil** (VIctory-AMD): F2 > Phone Remote > On, scan the QR with a phone on the same Wi-Fi.
  Allow it if Windows asks (a **Private** home network is recommended). Not encrypted: home use only. / F2 > Mando móvil > activar, escanea
  el QR con un móvil en la misma wifi. Si Windows pregunta, permítelo (mejor con la red de casa como **privada**). Sin cifrar: solo en casa.
- **Scenes / Escenas**: hour, weather, traffic and people in one press; 4 slots of your own. / Hora, clima, tráfico y
  gente con un botón; 4 huecos tuyos.
- **Cinema Camera / Cámara de cine**: mark points, fly through them. / Marca puntos y recórrelos.

## English

A story-mode menu for **the supported title** under the **VIctory-AMD** engine (it also runs under VIctory and other emulators), built on the ViceHook SDK. Offline only: it never touches online play.

What Bogdy Menu has:
- **Bogdy Noir** (default) and **Bogdy Sunset** themes, the Bogdy Menu wordmark.
- **Spanish / English** menu (Bogdy Menu > Language; Auto follows Windows).
- **VIctory-AMD keys**: F2 menu, F3 clean recording, F4 Ghost Observer, F11 noclip (the engine keeps F5-F10).
- **Favourites** (Tab pins any row), **Search Every Menu**, a **Bogdy Menu page** (engine version, keys, credits),
  pad stick navigation with a deadzone.

Install: the VIctory-AMD launcher does it for you (Mods > Mod menu > Bogdy Menu). By hand: copy the zip's `mods`
folder contents (`BogdyMenu.asi`, `ViceHook.dll`, `BogdyMenu\`) into your VIctory-AMD mods folder; only one menu at a
time. Build: `build.bat` (VS 2022 Build Tools, C++); zip: `release-bogdy.bat`.

## Español

Un menú de modo historia para **el título compatible** con el motor **VIctory-AMD** (también funciona con VIctory y otros emuladores), hecho sobre el SDK de ViceHook. Solo sin conexión: nunca toca el modo online.

Lo que trae Bogdy Menu:
- Temas **Bogdy Noir** (por defecto) y **Bogdy Sunset**, el logotipo de Bogdy Menu.
- Menú en **español / inglés** (Bogdy Menu > Idioma; Auto sigue a Windows).
- **Teclas de VIctory-AMD**: F2 menú, F3 grabación limpia, F4 observador fantasma, F11 noclip (el motor se queda F5-F10).
- **Favoritos** (Tab fija cualquier fila), **Buscar en todos los menús**, una **página Bogdy Menu** (versión del
  motor, teclas, créditos), moverse con el stick del mando con zona muerta.

Instalar: el launcher de VIctory-AMD lo hace por ti (Mods > Menú de mods > Bogdy Menu). A mano: copia el contenido
de la carpeta `mods` del zip (`BogdyMenu.asi`, `ViceHook.dll`, `BogdyMenu\`) en tu carpeta de mods de VIctory-AMD;
solo un menú a la vez. Compilar: `build.bat` (VS 2022 Build Tools, C++); zip: `release-bogdy.bat`.

## Checks

- `tests\unit\run_unit.bat`: unit tests (MSVC).
- `pwsh -File scripts\check-names.ps1`: other projects are named only in `NOTICE*` / `LICENSE*` (also in CI).
