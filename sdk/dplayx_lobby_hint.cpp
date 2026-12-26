// Import-library decoration hint for lib /DEF; never linked into the game.
// VC5 needs an object that already mentions each decorated symbol, otherwise it prepends another underscore.
#include <windows.h>
#include "lib/dplobby.h"
const void * const sdk_linkage_hints[] = {
    (const void *)&DirectPlayCreate,
    (const void *)&DirectPlayLobbyCreateA,
};
