// Kerosene - version information. Bump these for every build you hand out, and add a CHANGELOG.md entry.
#pragma once

#define KEROSENE_NAME           "Bogdy Menu"
#define KEROSENE_VERSION_MAJOR  0
#define KEROSENE_VERSION_MINOR  8
#define KEROSENE_VERSION_PATCH  1
#define KEROSENE_VERSION_TAG    "alpha"          // "alpha", "beta", "rc1", "" for a release
#define KEROSENE_VERSION_STRING "0.8.1-alpha"   // the Kerosene release Bogdy Menu is based on

// Bogdy Menu (our fork). User-facing version; KEROSENE_* above stays the upstream base for merges.
#define BOGDY_MENU_VERSION_STRING "0.3.0"
#define BOGDY_MENU_CREDIT         "Bogdy Menu - based on Kerosene by ACDevkit (MIT)"

// The one game build every address-free native id in this plugin was checked against.
#define KEROSENE_GAME_BUILD     1794606036u      // Xbox Series 1.0.2.1 (game_scarlett_master.exe PE timestamp)
#define KEROSENE_GAME_BUILD_STR "Xbox Series 1.0.2.1"
