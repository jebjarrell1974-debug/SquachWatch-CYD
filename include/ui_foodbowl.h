// SquachWatch-CYD — THE FOOD BOWL: his level, his belly and today's diet.
//
// The appetite's one screen (see appetite.h). A read-only panel in the
// diary's style: tap anywhere to go back. Reached from Settings' FOOD BOWL
// row, next to SQUACHY'S DIARY -- which is left exactly as it was, because
// its nine stat rows already fill a 240px panel to the pixel.
//
// Part of SquachWatch-CYD. Licensed GPL-3.0, like the rest of the project.
#pragma once
#include <TFT_eSPI.h>
#include "detection.h"

void uiFoodBowlInit(TFT_eSPI& t);
void uiFoodBowlTick(TFT_eSPI& t, uint32_t now, const DetectionEngine& eng);
