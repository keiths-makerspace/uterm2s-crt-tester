// =============================================================================
//  Test patterns
// =============================================================================
#pragma once

#include "modes.h"

namespace patterns {

  // Number of patterns available in a mode, and their names.
  int count(ModeId mode);
  const char * name(ModeId mode, int index);

  // Draws pattern `index` for the current video mode (palette included).
  void draw(int index);

  // Finds a pattern by (case-insensitive) name prefix; -1 if none.
  int find(ModeId mode, const char * namePrefix);

}
