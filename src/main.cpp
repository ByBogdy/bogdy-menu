// Kerosene - entry point. Two script fibers: the UI fiber (input, menu, per-frame features, HUD) never
// waits; the worker fiber (jobs.cpp) runs anything that has to wait for the game.
#include "kerosene.h"
#include "startscreen.h"
#include "toast.h"
#include "vicehook_load.h"

HMODULE g_module = nullptr;
static bool g_attached = false;
bool g_unloaded = false;

namespace {
void buildMenus() {
    const int home = ui::create("Main Menu", "main_menu");  // id 0: where the menu opens
    const int playerM = player::buildMenu();
    const int spawner = vehicles::buildSpawner();
    const int vopts = vehicles::buildOptions();
    const int weaponsM = weapons::buildMenu();
    const int pedM = peds::buildMenu();
    const int wardrobeM = wardrobe::buildMenu();
    const int animsM = anims::buildMenu();
    const int npcM = npc::buildMenu();
    const int guardsM = bodyguards::buildMenu();
    const int creator = freecam::buildMenu();
    const int locs = locations::buildMenu();
    const int marks = bookmarks::buildMenu();
    const int worldM = world::buildWorld();
    const int visualsM = visuals::buildMenu();
    const int timeM = world::buildTime();
    const int mission = world::buildMission();
    const int settingsM = settingsm::buildMenu();
    const int bogdyM = bogdy::buildMenu();
    const int scenesM = scenes::buildMenu();
    const int cinemaM = cinema::buildMenu();
    ui::get(creator).link("Cinema Camera", cinemaM, "Mark camera points and fly smoothly through them.");

    ui::get(creator).link("Saved Locations", marks, "Your named X, Y, Z bookmarks.");
    ui::get(pedM).link("Wardrobe (Jason & Lucia)", wardrobeM, "Every piece of clothing, hairstyle, tattoo and accessory in the game.");
    ui::get(pedM).link("Animations", animsM, "Every scenario animation in the game, on you or the peds around you.");
    ui::get(home)
        .link("Bogdy Menu", bogdyM, "Language, favourites, search every menu, keys, pad options and credits.")
        .link("Favourites", bogdy::favouritesMenu(), "Rows you pinned with Tab, from any page.")
        .action("Search Every Menu...", "Type part of a row's name (English or Spanish): every page is searched.", [] { bogdy::startSearch(); })
        .link("Scenes", scenesM, "Hour, weather, traffic and people in one press; save your own.")
        .link("Cinema Camera", cinemaM, "Mark camera points and fly smoothly through them.")
        .link("Player", playerM, "God mode, invisibility, wanted level, run speed, vitals.")
        .link("Weapons", weaponsM, "Every weapon by name, loadouts, infinite ammo, explosive rounds and gun modes.")
        .link("Vehicle Spawner", spawner, "Every vehicle in the game by category, spawn inside, despawn previous.")
        .link("Vehicle Options", vopts, "Speedometer, repair, performance, indestructible, paint.")
        .link("Wardrobe", wardrobeM, "Jason's and Lucia's clothing, hair, tattoos and accessories: what they wear now, and every item in the game.")
        .link("Animations", animsM, "Every scenario animation in the game (dance, smoke, sit, lean, phone, workout...), on you or nearby peds.")
        .link("Peds", pedM, "Spawn any ped beside you, or become one. Story, police, gangs, animals and the rest.")
        .link("NPC Inspector", npcM, "Director mode: scan, select, marker, and command nearby peds.")
        .link("Bodyguards", guardsM, "Armed guards that follow you, ride with you and fight anyone who comes for you.")
        .link("Creator & Freecam", creator, "Ghost Observer, detached freecam, saved locations.");
    if (remote::available())
        ui::get(home).link("Phone Remote", remote::buildMenu(), "Control the menu from your phone: scan a QR code (home Wi-Fi).");
    // No place list is shipped (0.1.1): Locations only shows up when the user added their own locations.txt.
    if (locations::available())
        ui::get(home).link("Locations", locs, "Teleport to your named places (locations.txt): search, nearest, by region or category, interiors.");
    ui::get(home)
        .link("Teleport & Bookmarks", marks, "Waypoint, coordinates and your saved spots.")
        .link("World", worldM, "Freeze traffic and peds, riot mode, clear area, density.")
        .link("Visuals", visualsM, "ESP for peds and vehicles, waypoint marker, crosshair, radar, info panel, hide from capture.")
        .link("Time & Weather", timeM, "Slow motion, time-of-day scrubber, weather.")
        .link("Mission", mission, "Force a mission fail.")
        .link("Menu Settings", settingsM, "Position, colours, hotkeys, clean recording mode, diagnostics.");
}

void uiMain() {
    srand(GetTickCount());
    settingsm::load();
    speedometer::load();
    visuals::load();
    models::load();
    bookmarks::load();
    locations::load();
    buildMenus();

    const uint32_t ver = getGameVersion();
    util::log("Bogdy Menu v%s (based on Kerosene %s) loaded (game %u, ViceHook %06X, layer %s)", BOGDY_MENU_VERSION_STRING,
              KEROSENE_VERSION_STRING, ver, getHookVersion(), ui::layerName());
    if (ver != KEROSENE_GAME_BUILD)
        util::notify("Bogdy Menu v%s: untested game build %u (made for %s)", BOGDY_MENU_VERSION_STRING, ver, KEROSENE_GAME_BUILD_STR);
    else
        util::notify("Bogdy Menu v%s ready (based on Kerosene by ACDevkit): %s opens the menu (pad: RB + d-pad left)",
                     BOGDY_MENU_VERSION_STRING, ui::keyName(ui::hotkey(ui::Hotkey::Menu)).c_str());

    bool recovered = false;
    double last = util::now();
    for (;;) {
        const double now = util::now();
        const float dt = float(std::min(0.1, std::max(0.0, now - last)));
        last = now;
        if (!g_unloaded) {
            if (!recovered && game::me().valid()) {
                freecam::recoverAfterReload();
                noclip::recoverAfterReload();
                recovered = true;
            }
            ui::tick(now, dt);  // input first: features below read this frame's keys
            if (ui::keyPressed(ui::hotkey(ui::Hotkey::CleanMode)) && !ui::textInputActive() && !ui::capturingKey()) {
                ui::settings.cleanMode = !ui::settings.cleanMode;
                if (!ui::settings.cleanMode) util::notify("Clean recording mode off");
            }
            models::validateSome(40);
            game::learnRotationUnits();
            game::trackAim(now);
            player::tick(now);
            weapons::tick(now);
            vehicles::tick(now);
            speedometer::tick(now);
            visuals::tick(now);
            peds::tick();
            game::transformTick(now);
            npc::tick(now);
            bodyguards::tick(now);
            world::tick(now);
            noclip::tick(now, dt);
            remote::tick(now);
            cinema::tick(dt);  // before freecam: it applies the pose this frame
            freecam::tick(now, dt);
            selftest::tick(now);
            lab::tick(now);
            npc::drawHud();
            freecam::drawHud();
            noclip::drawHud();
            visuals::draw();
            speedometer::draw();
            remote::draw();
        }
        toast::draw(dt);  // outside: the unload message shows too
        WAIT(0);
    }
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        g_module = module;
        DisableThreadLibraryCalls(module);
        // ViceHook.dll is delay-loaded from our own folder: a loader may load us before it (mods\ in name order).
        if (!vicehook::ensure()) {
            OutputDebugStringW(L"BogdyMenu: ViceHook.dll not found beside BogdyMenu.asi; not loading.\n");
            return FALSE;
        }
        g_attached = true;
        scriptRegister(module, uiMain);
        scriptRegister(module, jobs::workerMain);
        keyboardHandlerRegister(ui::onKeyboard);
        startscreen::start(module);
        break;
    case DLL_PROCESS_DETACH:
        if (!g_attached) break;  // a failed attach: nothing was registered
        if (!reserved) startscreen::stop();
        if (!reserved) remote::shutdown(true);  // at process exit the server thread is already gone
        keyboardHandlerUnregister(ui::onKeyboard);
        scriptUnregister(module);
        break;
    }
    return TRUE;
}
