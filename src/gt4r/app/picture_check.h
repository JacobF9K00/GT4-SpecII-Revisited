#pragma once

// A test build's record of what the R-Spec pages really draw (a save editor black on some Android phones): the brightness of the
// picture after each step, a few times after a page opens. Never merge.

#include <SDL3/SDL.h>

namespace gt4r::picture_check {

// The page drawn this frame ("rows save/list"): true when this frame is one to look at.
bool frame(const char* page);
bool looking(); // this frame is
void done();
// The brightest and the mean of the picture as it stands, and how much of it is not black. Returns the brightest (-1: not read).
int look(SDL_Renderer* r, const char* step);

} // namespace gt4r::picture_check
