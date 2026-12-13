// Bogdy Menu - additions on top of Bogdy Menu: language (ES/EN), the VIctory-AMD engine handshake, the Bogdy page,
// favourites and search across every menu. Kept in its own files.
#pragma once
#include <cstdint>
#include <string>

namespace i18n {
enum Lang { English = 0, Spanish = 1 };
Lang lang();                                  // the language in effect (settings.language, else Windows' UI language)
void setChoice(int choice);                   // 0 auto, 1 English, 2 Spanish (ui::settings.language)
// The Spanish text for an English UI string when Spanish is in effect, else the string itself. Exact match;
// unknown strings stay English. Format strings keep their printf specifiers (tools/check_i18n.py checks it).
std::string tr(const std::string& en);
const char* trc(const char* en);              // same, for format strings (the result lives as long as the program)
std::string fold(const std::string& s);       // Spanish accented letters to plain ASCII (kept for ASCII-only output)
extern const char* const kChoiceNames[];      // "Auto (Windows)", "English", "Espanol"
extern const int kChoiceCount;
}  // namespace i18n

namespace bogdy {
// Optional exports of the VIctory-AMD engine (bogdy.exe). Looked up at run time, so nothing breaks without them.
//   int  bogdy_engine_menu_open(void)       nonzero while the engine's own F1 menu has the keys
//   void bogdy_menu_hold(uint32_t mask)     called every frame while this menu is open (0 once when it closes):
//                                           XINPUT_GAMEPAD_* buttons the menu is using, bit 31 = keyboard
//                                           navigation keys. The engine gives the game those buttons at rest.
bool engineMenuOpen();
// Puts ViceHook's drawing window back over the game window when the engine's borderless
// fullscreen left it behind (the menu then opened without showing). Cheap; call each tick.
void keepOverlayAbove(double now);
void holdInput(bool menuOpen);
constexpr uint32_t kHoldKeyboard = 0x80000000u;

std::string engineVersion();                  // the host exe's product version, "" if it has none
int buildMenu();                              // the Bogdy page (engine, keys, language, pad, credits)
int favouritesMenu();
int searchMenu();
void startSearch();                           // asks for text, then opens the results
void togglePin(const std::string& menuTitle, const std::string& label);
bool pinned(const std::string& menuTitle, const std::string& label);
void loadFavourites();
}  // namespace bogdy
