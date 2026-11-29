// SquachWatch-CYD — THE FOOD BOWL. See ui_foodbowl.h.
//
// Part of SquachWatch-CYD. Licensed GPL-3.0, like the rest of the project.
#include "ui_foodbowl.h"
#include "appetite.h"
#include "theme.h"
#include "squachy.h"
#include "dex.h"
#include <Arduino.h>

void uiFoodBowlInit(TFT_eSPI& t) {
    // fillRect, not fillScreen: see uiDiaryInit() for why a sprite needs it.
    t.fillRect(0, 0, t.width(), t.height(), Theme::BG);
}

// His stage, as a colour. The same four accents the fur re-tint uses past
// Legend, so the panel edges agree with the coat he is standing in.
static uint16_t stageColour(Appetite::Stage s) {
    switch (s) {
        case Appetite::Stage::TRACKER:  return Theme::CYAN;
        case Appetite::Stage::VETERAN:  return Theme::WHITE;
        case Appetite::Stage::LEGEND:   return Theme::AMBER;
        case Appetite::Stage::MYTHIC:   return Theme::VAPOR_PINK;
        case Appetite::Stage::ELDER:    return Theme::VAPOR_PURPLE;
        case Appetite::Stage::APEX:     return Theme::GREEN;
        case Appetite::Stage::ETERNAL:  return Theme::WHITE;
        default:                        return Theme::CYAN;
    }
}

// A bordered panel with a heading, a right-aligned reading and a bar along
// the bottom. The DEX card's panel, with a meter in it.
static void meterPanel(TFT_eSPI& t, int x, int y, int pw, int ph,
                       const char* label, const char* value,
                       uint32_t num, uint32_t den, uint16_t col) {
    if (!den) den = 1;
    if (num > den) num = den;
    t.fillRect(x, y, pw, ph, Theme::BG);
    t.drawRect(x, y, pw, ph, col);

    Theme::bodyFontOn(t);
    t.setTextColor(col, Theme::BG);
    t.setCursor(x + 5, y + 3);
    t.print(label);
    t.setTextColor(Theme::WHITE, Theme::BG);
    const int vw = t.textWidth(value);
    t.setCursor(x + pw - 5 - vw, y + 3);
    t.print(value);
    Theme::bodyFontOff(t);

    // The empty part of the track is drawn, not left as panel: an empty bar
    // with no track reads as a missing bar rather than as an empty one.
    const int bh = 6;
    const int by = y + ph - bh - 4;
    const int bx = x + 5, bw = pw - 10;
    t.fillRect(bx, by, bw, bh, Theme::blend(Theme::BG, Theme::PURPLE, 70));
    t.drawRect(bx, by, bw, bh, Theme::PURPLE);
    const int fill = (int)((uint32_t)(bw - 2) * num / den);
    if (fill > 0) t.fillRect(bx + 1, by + 1, fill, bh - 2, col);
}

void uiFoodBowlTick(TFT_eSPI& t, uint32_t now, const DetectionEngine& eng, bool advance) {
    const int w = t.width(), h = t.height();
    const Theme::ButtonBarGeom bar = Theme::computeButtonBar(w, h);
    const int bodyTop   = 16;
    const int footerTop = bar.y - 2;

    const Appetite::Stage st  = Appetite::stage();
    const uint16_t        acc = stageColour(st);
    const uint8_t         lvl = Appetite::level();
    const uint8_t         f   = Appetite::fullness();

    // ---- the player's own background, live, knocked back so the panels
    // read over it. Straight out of the DEX card.
    t.fillRect(0, footerTop, w, h - footerTop, Theme::BG);
    Theme::setBackgroundFloor(footerTop);
    Theme::Palette saved = Theme::dimPaletteForOverlay(179);
    Theme::drawActiveBackground(t, now, 0, footerTop, eng, advance);
    Theme::restorePalette(saved);
    Theme::clearBackgroundFloor();

    // ---- the panels, down the right (or the whole width when there is no
    // room for him beside them).
    const bool roomForHim = !Theme::compact() && w >= 240;
    const int  panelX  = roomForHim ? (w * 38) / 100 : 6;
    const int  panelW  = w - panelX - 6;
    const int  panelH  = Theme::large() ? 38 : Theme::compact() ? 26 : 30;
    const int  gap     = 6;
    int        py      = bodyTop + 6;

    char buf[28];

    // ---- who he is, in his own colour. The stage is the characterful fact
    // on this screen and it was only implied by the level number before.
    {
        snprintf(buf, sizeof buf, "LV %u", (unsigned)lvl);
        t.setTextSize(2);
        t.setTextColor(Theme::WHITE, Theme::BG);
        t.setCursor(panelX + 4, py);
        t.print(buf);
        const int lw = t.textWidth(buf);
        t.setTextColor(acc, Theme::BG);
        const char* sn = Appetite::stageName(st);
        int sw = t.textWidth(sn);
        if (panelX + 4 + lw + 8 + sw > w - 6) {        // no room at 2x: drop to 1x
            t.setTextSize(1);
            sw = t.textWidth(sn);
            t.setCursor(w - 6 - sw, py + 4);
        } else {
            t.setCursor(w - 6 - sw, py);
        }
        t.print(sn);
        t.setTextSize(1);
        py += 20;
    }
    // How far along this level he is.
    {
        const uint32_t into = Appetite::xpIntoLevel();
        const uint32_t span = Appetite::xpSpanOfLevel();
        if (lvl >= AppetiteCfg::LEVEL_MAX) snprintf(buf, sizeof buf, "MAX");
        else snprintf(buf, sizeof buf, "%lu/%lu", (unsigned long)into, (unsigned long)span);
        meterPanel(t, panelX, py, panelW, panelH, "XP", buf, into, span, acc);
        py += panelH + gap;
    }

    // Belly.
    {
        const char* word = Appetite::hibernating() ? "ASLEEP"
                         : f == 0                  ? "STARVING"
                         : Appetite::hungry()      ? "HUNGRY"
                         : f >= AppetiteCfg::FULLNESS_MAX ? "STUFFED" : "FED";
        const uint16_t col = Appetite::hibernating() ? Theme::VAPOR_PURPLE
                           : f == 0                 ? Theme::RED
                           : Appetite::hungry()     ? Theme::AMBER : Theme::GREEN;
        snprintf(buf, sizeof buf, "%u%%", (unsigned)f);
        if (py + panelH <= footerTop) {
            meterPanel(t, panelX, py, panelW, panelH, word, buf, f, AppetiteCfg::FULLNESS_MAX, col);
            py += panelH + gap;
        }
    }

    // ---- today's diet, as the DEX's own glyphs. A picture of what he ate
    // beats a list of the words for it.
    {
        Theme::bodyFontOn(t);
        const int labelH = t.fontHeight();
        const int icoProbe = Theme::large() ? 12 : 9;
        if (py + labelH + 4 + icoProbe * 2 > footerTop) {
            // No room for it on this panel. The two meters and who he is are
            // the screen; the diet is the part that gives way.
            Theme::bodyFontOff(t);
        } else {
        t.setTextColor(Theme::CYAN, Theme::BG);
        t.setCursor(panelX + 5, py);
        t.print("ATE TODAY");
        Theme::bodyFontOff(t);

        const int icoS = Theme::large() ? 12 : 9;
        const int step = icoS * 2 + 7;
        const int iy   = py + labelH + 4 + icoS;
        int       ix   = panelX + 5 + icoS;
        uint8_t   shown = 0;
        for (uint8_t i = 0; i < CATALOGUE_N && ix + icoS <= w - 6; i++) {
            const DetectionType ty = catalogueAt(i);
            if (!Appetite::typeCountToday(ty)) continue;
            Theme::drawTypeIcon(t, ty, ix, iy, icoS);
            ix += step;
            shown++;
        }
        if (!shown) {
            Theme::bodyFontOn(t);
            t.setTextColor(Theme::PURPLE, Theme::BG);
            t.setCursor(panelX + 5, iy - labelH / 2);
            t.print("nothing yet");
            Theme::bodyFontOff(t);
        }
        py = iy + icoS + 6;

        // What is left of today's learning, small, under the diet it bought.
        if (py + labelH <= footerTop - 2) {
            snprintf(buf, sizeof buf, "%u / %u xp today",
                     (unsigned)Appetite::xpToday(), (unsigned)AppetiteCfg::XP_CAP_PER_DAY);
            Theme::bodyFontOn(t);
            t.setTextColor(Appetite::xpToday() >= AppetiteCfg::XP_CAP_PER_DAY
                           ? Theme::AMBER : Theme::PURPLE, Theme::BG);
            t.setCursor(panelX + 5, py);
            t.print(buf);
            Theme::bodyFontOff(t);
        }
        }
    }

    // ---- him, in the coat and the aura this whole screen is about. Last
    // of the body, so a bounce lands over the background rather than under
    // it; his bubble is held because the panels own the right-hand side.
    if (roomForHim) {
        Squachy::holdBubble(true);
        // sizePct, not a smaller availHeight: the geometry still centres him
        // in the column, he is just drawn smaller inside it -- at 100 he
        // filled the half screen and his crest went up behind the title bar.
        Squachy::tick(t, panelX / 2, bodyTop, footerTop - bodyTop, now, advance,
                      1.0f, false, 0, 68);
        Squachy::holdBubble(false);
    }

    // The title bar after him, for the reason ui_outfit.cpp gives: a big
    // bounce can push his clear a few rows up into it.
    Theme::drawTitleBar(t, ">> FOOD BOWL <<");

    // ---- the bar. HIBERNATE lives here, next to the belly it pauses.
    Theme::drawButton(t, bar.x[0], bar.y, bar.w[0], bar.h, "[ BACK ]", false);
    Theme::drawButton(t, bar.x[2], bar.y, bar.w[2], bar.h,
                      Appetite::hibernating() ? "[ WAKE ]" : "[ SLEEP ]", false);
}

FoodBowlTap uiFoodBowlHit(int x, int y, int screenW, int screenH) {
    const Theme::ButtonBarGeom bar = Theme::computeButtonBar(screenW, screenH);
    if (y < bar.y || y > bar.y + bar.h) return FoodBowlTap::NONE;
    if (x >= bar.x[0] && x <= bar.x[0] + bar.w[0]) return FoodBowlTap::BACK;
    if (x >= bar.x[2] && x <= bar.x[2] + bar.w[2]) return FoodBowlTap::HIBERNATE;
    return FoodBowlTap::NONE;
}
