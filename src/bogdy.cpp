// Bogdy Menu - language, engine handshake, the Bogdy page, favourites and search (see bogdy.h).
// An engine file: it only uses the menu engine and Windows, never a native.
#include "core.h"

#include <map>
#include <unordered_map>

#ifdef _WIN32
#pragma comment(lib, "version.lib")
#endif

namespace settingsm { void save(); }

// ---------------------------------------------------------------------------------------------
//  Language
// ---------------------------------------------------------------------------------------------
namespace i18n {
namespace {
struct Pair { const char* en; const char* es; };
const Pair kSpanish[] = {
#include "i18n_es.inc"
};
const std::unordered_map<std::string, const char*>& table() {
    static std::unordered_map<std::string, const char*> t = [] {
        std::unordered_map<std::string, const char*> m;
        for (const Pair& p : kSpanish) m.emplace(p.en, p.es);
        return m;
    }();
    return t;
}
int g_choice = 0;
int g_cached = -1;
}  // namespace

const char* const kChoiceNames[] = {"Auto (Windows)", "English", "Espa\xC3\xB1ol"};
const int kChoiceCount = 3;

void setChoice(int choice) {
    g_choice = std::max(0, std::min(kChoiceCount - 1, choice));
    g_cached = -1;
}

Lang lang() {
    if (g_cached >= 0) return Lang(g_cached);
    Lang l = English;
    if (g_choice == 1) l = English;
    else if (g_choice == 2) l = Spanish;
    else {
        // Auto: BOGDY_MENU_LANG (the launcher can pass its own language), else Windows' UI language.
        char env[8] = {};
        if (GetEnvironmentVariableA("BOGDY_MENU_LANG", env, sizeof(env)) > 0) {
            l = (env[0] == 'e' || env[0] == 'E') && (env[1] == 's' || env[1] == 'S') ? Spanish : English;
        } else {
            l = (GetUserDefaultUILanguage() & 0x3FF) == 0x0A ? Spanish : English;  // LANG_SPANISH, any region
        }
    }
    g_cached = int(l);
    return l;
}

std::string tr(const std::string& en) {
    if (en.empty() || lang() != Spanish) return en;
    auto it = table().find(en);
    return it == table().end() ? en : std::string(it->second);
}
std::string fold(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        const uint8_t c = uint8_t(s[i]);
        if (c == 0xC3 && i + 1 < s.size()) {
            // second byte of a, e, i, o, u, n, u (accented) in lower then upper case
            static const uint8_t kFrom[] = {0xA1, 0xA9, 0xAD, 0xB3, 0xBA, 0xB1, 0xBC, 0x81, 0x89, 0x8D, 0x93, 0x9A, 0x91, 0x9C};
            static const char kTo[] = "aeiounuAEIOUNU";
            const uint8_t n = uint8_t(s[++i]);
            char plain = '?';
            for (size_t k = 0; k < sizeof(kFrom); ++k)
                if (kFrom[k] == n) plain = kTo[k];
            out += plain;
        } else if (c == 0xC2 && i + 1 < s.size()) {  // inverted ? and ! and the like: drop
            ++i;
        } else {
            out += char(c);
        }
    }
    return out;
}
const char* trc(const char* en) {
    if (!en || lang() != Spanish) return en;
    auto it = table().find(en);
    return it == table().end() ? en : it->second;
}
}  // namespace i18n

// ---------------------------------------------------------------------------------------------
//  Engine handshake
// ---------------------------------------------------------------------------------------------
namespace bogdy {
namespace {
typedef int(__cdecl* EngineMenuOpenFn)();
typedef void(__cdecl* MenuHoldFn)(uint32_t);
EngineMenuOpenFn g_engineOpen = nullptr;
MenuHoldFn g_hold = nullptr;
bool g_looked = false, g_held = false;
void lookUp() {
    if (g_looked) return;
    g_looked = true;
    if (HMODULE host = GetModuleHandleW(nullptr)) {
        g_engineOpen = reinterpret_cast<EngineMenuOpenFn>(GetProcAddress(host, "bogdy_engine_menu_open"));
        g_hold = reinterpret_cast<MenuHoldFn>(GetProcAddress(host, "bogdy_menu_hold"));
    }
    util::log("engine handshake: menu-open flag %s, input hold %s", g_engineOpen ? "found" : "not exported",
              g_hold ? "found" : "not exported");
}
}  // namespace

bool engineMenuOpen() {
    lookUp();
    return g_engineOpen && g_engineOpen() != 0;
}

void holdInput(bool menuOpen) {
    lookUp();
    if (!g_hold) return;
    if (menuOpen) {
        // d-pad, A, B, RB (the menu's own buttons) and the keyboard navigation keys
        g_hold(0x000Fu | 0x1000u | 0x2000u | 0x0200u | kHoldKeyboard);
        g_held = true;
    } else if (g_held) {
        g_hold(0);
        g_held = false;
    }
}

std::string engineVersion() {
#ifdef _WIN32
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    DWORD dummy = 0;
    const DWORD size = GetFileVersionInfoSizeW(path, &dummy);
    if (!size) return "";
    std::vector<uint8_t> data(size);
    if (!GetFileVersionInfoW(path, 0, size, data.data())) return "";
    VS_FIXEDFILEINFO* fi = nullptr;
    UINT len = 0;
    if (!VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&fi), &len) || !fi) return "";
    return util::fmt("%u.%u.%u", HIWORD(fi->dwProductVersionMS), LOWORD(fi->dwProductVersionMS), HIWORD(fi->dwProductVersionLS));
#else
    return "";
#endif
}

// ---------------------------------------------------------------------------------------------
//  Favourites: "menu title|row label" lines in BogdyMenu\favourites.txt
// ---------------------------------------------------------------------------------------------
namespace {
std::vector<std::pair<std::string, std::string>> g_pins;
int g_favMenu = -1, g_searchMenu = -1;
std::string g_query;
std::wstring favPath() { return util::dataDir() + L"favourites.txt"; }

void saveFavourites() {
    std::string out = "# Bogdy Menu favourites: menu title|row label (Tab on a row pins or unpins it)\n";
    for (const auto& p : g_pins) out += p.first + "|" + p.second + "\n";
    util::writeFile(favPath(), out);
}

// The live row behind a pin or a search hit: its menu and index, found by title and label.
bool findRow(const std::string& title, const std::string& label, int* menu, size_t* row) {
    for (int id = 0; id < ui::menuCount(); ++id) {
        if (id == g_favMenu || id == g_searchMenu) continue;
        const ui::Menu& m = ui::get(id);
        if (m.title != title) continue;
        for (size_t i = 0; i < m.items.size(); ++i)
            if (m.items[i].label == label) { *menu = id; *row = i; return true; }
    }
    return false;
}

void addCopy(ui::Menu& into, int menu, size_t row) {
    into.items.push_back(ui::get(menu).items[row]);
    into.items.back().origin = ui::get(menu).title;
}
}  // namespace

void loadFavourites() {
    g_pins.clear();
    for (const std::string& line : util::readLines(favPath())) {
        const std::string l = util::trim(line);
        if (l.empty() || l[0] == '#') continue;
        const size_t bar = l.find('|');
        if (bar == std::string::npos) continue;
        g_pins.emplace_back(l.substr(0, bar), l.substr(bar + 1));
    }
}

bool pinned(const std::string& title, const std::string& label) {
    for (const auto& p : g_pins)
        if (p.first == title && p.second == label) return true;
    return false;
}

void togglePin(const std::string& title, const std::string& label) {
    if (title.empty() || label.empty()) return;
    for (size_t i = 0; i < g_pins.size(); ++i)
        if (g_pins[i].first == title && g_pins[i].second == label) {
            g_pins.erase(g_pins.begin() + long(i));
            saveFavourites();
            util::notify("Removed from Favourites: %s", i18n::tr(label).c_str());
            if (ui::currentMenu() == g_favMenu) ui::refresh();
            return;
        }
    g_pins.emplace_back(title, label);
    saveFavourites();
    util::notify("Pinned to Favourites: %s", i18n::tr(label).c_str());
}

int favouritesMenu() { return g_favMenu; }
int searchMenu() { return g_searchMenu; }

void startSearch() {
    ui::textInput(i18n::tr("Search every menu:"), g_query, [](const std::string& q) {
        g_query = util::trim(q);
        if (g_query.empty()) return;
        ui::push(g_searchMenu);
    });
}

// ---------------------------------------------------------------------------------------------
//  The Bogdy page
// ---------------------------------------------------------------------------------------------
int buildMenu() {
    const int page = ui::create("Bogdy Menu", "bogdy");
    const int keys = ui::create("Keys", "bogdy_keys");
    const int credits = ui::create("Credits", "bogdy_credits");
    const int pad = ui::create("Pad", "bogdy_pad");
    g_favMenu = ui::create("Favourites", "favourites");
    g_searchMenu = ui::create("Search Results", "search");
    loadFavourites();
    ui::Settings& s = ui::settings;
    auto persist = [] { settingsm::save(); };

    std::vector<std::string> langs(i18n::kChoiceNames, i18n::kChoiceNames + i18n::kChoiceCount);
    ui::get(page)
        .info("Bogdy Menu", BOGDY_MENU_CREDIT ". Story mode only.", [] { return std::string("v" BOGDY_MENU_VERSION_STRING); })
        .info("Based On", "The Kerosene release this build is based on: github.com/ACDevkit/Kerosene (MIT).",
              [] { return std::string("Kerosene " KEROSENE_VERSION_STRING); })
        .info("Engine", "The emulator the game runs in, and its version when the program has one.", [] {
            const std::string v = engineVersion();
            return std::string(ui::layerName()) + (v.empty() ? "" : " " + v);
        })
        .list("Language", &s.language, langs, "Menu language. Auto follows Windows (or the launcher's language).", [] {
            i18n::setChoice(ui::settings.language);
            settingsm::save();
        })
        .link("Favourites", g_favMenu, "Rows you pinned with Tab, from any page.")
        .action("Search Every Menu...", "Type part of a row's name (English or Spanish): every page is searched.", [] { startSearch(); })
        .link("Keys", keys, "Which key does what in the game, the engine and this menu.")
        .link("Pad", pad, "Gamepad navigation options.")
        .link("Credits", credits, "Kerosene, ViceHook, MinHook, NativeDB, gtadb.org: authors and licences.")
        .info("Offline Only", "Story mode only. Bogdy Menu never touches online play.");

    ui::get(keys).rebuild = [](ui::Menu& m) {
        auto key = [](ui::Hotkey h) { return ui::keyName(ui::hotkey(h)); };
        m.info("Open / Close Menu", "This menu. Change it in Menu Settings > Hotkeys.", [key] { return key(ui::Hotkey::Menu); })
            .info("Clean Recording Mode", "Hides everything this menu draws while it is closed.", [key] { return key(ui::Hotkey::CleanMode); })
            .info("Ghost Observer Mode", "Frozen, invisible, ignored, freecam.", [key] { return key(ui::Hotkey::Ghost); })
            .info("Noclip", "Fly through anything.", [key] { return key(ui::Hotkey::Noclip); })
            .info("Pin to Favourites", "On any row with the menu open (keyboard).", [] { return std::string("Tab"); })
            .info("Navigate", "Arrows or d-pad; Enter or A selects; Backspace or B goes back.", [] { return std::string("Arrows / D-Pad"); })
            .info("Pad: Open / Close", "Hold RB and press d-pad left.", [] { return std::string("RB + Left"); });
        if (ui::layer() == ui::Layer::Bogdy) {
            m.info("Engine Menu", "The VIctory-AMD menu (graphics, performance, presets).", [] { return std::string("F1"); })
                .info("First Person / Capture", "VIctory-AMD engine key.", [] { return std::string("F7"); })
                .info("Pass Recorder / Diagnostics", "VIctory-AMD engine key.", [] { return std::string("F8"); })
                .info("Performance Panel", "VIctory-AMD engine key.", [] { return std::string("F9"); })
                .info("Engine Settings", "VIctory-AMD engine key.", [] { return std::string("F10"); });
        }
    };

    ui::get(pad)
        .toggle("Left Stick Navigation", &s.padStick, "Also move through the menu with the left stick, past the deadzone below.", persist)
        .integer("Stick Deadzone", &s.padDeadzone, 10, 90, 5, "%d%%", "How far the stick must move before it counts (stops drift scrolling).", persist)
        .toggle("D-Pad Release Check", &s.padVerify,
                "Ignore a d-pad press the pad no longer reports (fixes a menu that keeps scrolling down by itself).", persist)
        .exp();

    ui::get(credits)
        .info("Bogdy Menu", "Bogdy Menu - based on Kerosene by ACDevkit (MIT). Changes: Copyright (c) 2026 ByBogdy (MIT).")
        .info("Kerosene", "Copyright (c) 2026 the Kerosene authors (ACDevkit). MIT licence. github.com/ACDevkit/Kerosene", [] { return std::string("MIT"); })
        .info("ViceHook", "Script hook, overlay and spawn calls. Ethan Aldrich, github.com/0x000NULL/vicehook. MIT licence.", [] { return std::string("MIT"); })
        .info("MinHook", "Linked into ViceHook.dll. Copyright (C) 2009-2017 Tsuda Kageyu. BSD 2-Clause.", [] { return std::string("BSD-2"); })
        .info("GTA VI NativeDB", "Native names and signatures: ScriptHook VI (github.com/modpapi/scripthook-vi). CC BY 4.0, adapted.", [] { return std::string("CC BY 4.0"); })
        .info("Landmarks", "Positions in locations.txt: GTADB.ORG and contributors (map.gtadb.org). CC BY 4.0, adapted.", [] { return std::string("CC BY 4.0"); })
        .info("Model Names", "ViceViewerVI / OpenVI-CE public GTA VI name list. MIT.", [] { return std::string("MIT"); })
        .info("Licences", "Full texts: the licenses folder of the zip, and CREDITS.md at github.com/ByBogdy/bogdy-menu.");

    ui::get(g_favMenu).rebuild = [](ui::Menu& m) {
        for (const auto& p : g_pins) {
            int menu = -1;
            size_t row = 0;
            if (findRow(p.first, p.second, &menu, &row)) addCopy(m, menu, row);
            else {
                m.info(p.second, "Open its page once (" + p.first + ") and it works from here. Tab removes it.");
                m.items.back().origin = p.first;
                m.na();
            }
        }
        if (g_pins.empty()) m.info("Nothing pinned yet", "Open the menu, go to any row and press Tab to pin it here.");
    };

    ui::get(g_searchMenu).rebuild = [](ui::Menu& m) {
        const std::string q = util::lower(g_query);
        size_t hits = 0;
        for (int id = 0; id < ui::menuCount() && hits < 80; ++id) {
            if (id == g_favMenu || id == g_searchMenu) continue;
            const ui::Menu& src = ui::get(id);
            for (size_t i = 0; i < src.items.size() && hits < 80; ++i) {
                const ui::Item& it = src.items[i];
                if (it.label.empty() || it.type == ui::Type::Info) continue;
                if (util::lower(it.label).find(q) == std::string::npos && util::lower(i18n::tr(it.label)).find(q) == std::string::npos)
                    continue;
                addCopy(m, id, i);
                ++hits;
            }
        }
        if (!hits) m.info("No matches", "Nothing found. Pages you haven't opened yet (long lists) are only searched once opened.");
    };
    return page;
}
}  // namespace bogdy
