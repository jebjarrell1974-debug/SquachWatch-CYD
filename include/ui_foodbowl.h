// SquachWatch-CYD — THE FOOD BOWL: his level, his belly and today's diet.
//
// The appetite's one screen (see appetite.h). Built in the same language as
// the DEX card and the OUTFIT picker rather than as a list of rows: the
// player's own background running live underneath, bordered panels over it,
// Squachy himself standing in the coat and aura the screen is about, the
// day's diet as the DEX's own type glyphs, and a real button bar.
//
// Part of SquachWatch-CYD. Licensed GPL-3.0, like the rest of the project.
#pragma once
#include <TFT_eSPI.h>
#include "detection.h"

void uiFoodBowlInit(TFT_eSPI& t);
void uiFoodBowlTick(TFT_eSPI& t, uint32_t now, const DetectionEngine& eng, bool advance);

// What a tap landed on. The bar is two buttons: leave, and the HIBERNATE
// switch -- which belongs next to the belly it pauses.
enum class FoodBowlTap : uint8_t { NONE, BACK, HIBERNATE };
FoodBowlTap uiFoodBowlHit(int x, int y, int screenW, int screenH);
