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

// One label on the left, one value hard right, a rule under it. The diary's
// row, so the two screens read as the same pair of pages.
static void row(TFT_eSPI& t, int w, int y, int h, const char* label, const char* value,
                uint16_t valueCol) {
    Theme::bodyFontOn(t);
    t.setTextColor(Theme::CYAN, Theme::BG);
    t.setCursor(8, y + (h - t.fontHeight()) / 2);
    t.print(label);
    t.setTextColor(valueCol, Theme::BG);
    const int vw = t.textWidth(value);
    t.setCursor(w - 8 - vw, y + (h - t.fontHeight()) / 2);
    t.print(value);
    Theme::bodyFontOff(t);
    t.drawFastHLine(4, y + h - 1, w - 8, Theme::PURPLE);
}

// A meter: an outline, a fill to `num/den`, and the label centred on it.
// Never draws a fill wider than the box, whatever the numbers say.
static void meter(TFT_eSPI& t, int x, int y, int w, int h,
                  uint32_t num, uint32_t den, uint16_t col, const char* label) {
    if (!den) den = 1;
    if (num > den) num = den;
    t.drawRect(x, y, w, h, Theme::PURPLE);
    const int inner = w - 2;
    const int fill  = (int)((uint32_t)inner * num / den);
    if (fill > 0) t.fillRect(x + 1, y + 1, fill, h - 2, col);
    if (fill < inner) t.fillRect(x + 1 + fill, y + 1, inner - fill, h - 2, Theme::BG);
    if (!label || !*label) return;
    Theme::bodyFontOn(t);
    const int lw = t.textWidth(label);
    // Over the fill it would vanish into it, so the label is drawn in the
    // background colour where it sits on the bar and in white where it does not.
    const int lx = x + (w - lw) / 2;
    t.setTextColor(Theme::WHITE);
    t.setCursor(lx, y + (h - t.fontHeight()) / 2);
    t.print(label);
    Theme::bodyFontOff(t);
}

void uiFoodBowlTick(TFT_eSPI& t, uint32_t now, const DetectionEngine& eng) {
    const int w = t.width();
    Theme::drawTitleBar(t, ">> FOOD BOWL <<");

    const int top  = 16;
    const int rowH = Theme::compact() ? 13 : Theme::large() ? 28 : 21;
    char buf[32];
    int y = top;

    // ---- level and stage ------------------------------------------------
    snprintf(buf, sizeof buf, "%u  %s", (unsigned)Appetite::level(),
             Appetite::stageName(Appetite::stage()));
    row(t, w, y, rowH, "LEVEL", buf, Theme::WHITE);
    y += rowH;

    // ---- the XP bar to the next level -----------------------------------
    {
        const uint32_t into = Appetite::xpIntoLevel();
        const uint32_t span = Appetite::xpSpanOfLevel();
        if (Appetite::level() >= AppetiteCfg::LEVEL_MAX)
            snprintf(buf, sizeof buf, "MAX  %lu XP", (unsigned long)Appetite::xp());
        else
            snprintf(buf, sizeof buf, "%lu / %lu", (unsigned long)into, (unsigned long)span);
        const int barH = rowH - 5 < 8 ? 8 : rowH - 5;
        Theme::bodyFontOn(t);
        t.setTextColor(Theme::CYAN, Theme::BG);
        t.setCursor(8, y + (rowH - t.fontHeight()) / 2);
        t.print("XP");
        Theme::bodyFontOff(t);
        const int bx = 40, bw = w - 48;
        meter(t, bx, y + (rowH - barH) / 2, bw, barH, into, span, Theme::VAPOR_PURPLE, buf);
        t.drawFastHLine(4, y + rowH - 1, w - 8, Theme::PURPLE);
        y += rowH;
    }

    // ---- the belly -------------------------------------------------------
    {
        const uint8_t f = Appetite::fullness();
        const char* word = Appetite::hibernating() ? "ASLEEP"
                         : f == 0                  ? "STARVING"
                         : Appetite::hungry()      ? "HUNGRY"
                         : f >= AppetiteCfg::FULLNESS_MAX ? "STUFFED" : "FED";
        const uint16_t col = Appetite::hibernating() ? Theme::PURPLE
                           : f == 0                 ? Theme::RED
                           : Appetite::hungry()     ? Theme::AMBER : Theme::GREEN;
        snprintf(buf, sizeof buf, "%u%%  %s", (unsigned)f, word);
        const int barH = rowH - 5 < 8 ? 8 : rowH - 5;
        Theme::bodyFontOn(t);
        t.setTextColor(Theme::CYAN, Theme::BG);
        t.setCursor(8, y + (rowH - t.fontHeight()) / 2);
        t.print("FULL");
        Theme::bodyFontOff(t);
        const int bx = 40, bw = w - 48;
        meter(t, bx, y + (rowH - barH) / 2, bw, barH, f, AppetiteCfg::FULLNESS_MAX, col, buf);
        t.drawFastHLine(4, y + rowH - 1, w - 8, Theme::PURPLE);
        y += rowH;
    }

    // ---- what he is allowed to learn today -------------------------------
    snprintf(buf, sizeof buf, "%u / %u", (unsigned)Appetite::xpToday(),
             (unsigned)AppetiteCfg::XP_CAP_PER_DAY);
    row(t, w, y, rowH, "XP TODAY", buf,
        Appetite::xpToday() >= AppetiteCfg::XP_CAP_PER_DAY ? Theme::AMBER : Theme::WHITE);
    y += rowH;

    // ---- today's diet, as the types he actually ate ----------------------
    // Walks the catalogue, so MY ALERTS is stepped over exactly as the DEX
    // and the bingo card step over it.
    {
        Theme::bodyFontOn(t);
        t.setTextColor(Theme::CYAN, Theme::BG);
        t.setCursor(8, y + (rowH - t.fontHeight()) / 2);
        t.print("TODAY'S DIET");
        Theme::bodyFontOff(t);
        t.drawFastHLine(4, y + rowH - 1, w - 8, Theme::PURPLE);
        y += rowH;

        char line[44];
        line[0] = 0;
        size_t used = 0;
        uint8_t kinds = 0;
        for (uint8_t i = 0; i < CATALOGUE_N; i++) {
            const DetectionType ty = catalogueAt(i);
            const uint16_t n = Appetite::typeCountToday(ty);
            if (!n) continue;
            kinds++;
            char one[16];
            snprintf(one, sizeof one, "%s%s %u", used ? "  " : "", Dex::shortName(ty), (unsigned)n);
            const size_t add = strlen(one);
            if (used + add >= sizeof line - 1) break;      // one line is the budget
            memcpy(line + used, one, add + 1);
            used += add;
        }
        Theme::bodyFontOn(t);
        t.setTextColor(kinds ? Theme::WHITE : Theme::PURPLE, Theme::BG);
        t.setCursor(8, y + 1);
        t.print(kinds ? line : "nothing yet today");
        Theme::bodyFontOff(t);
        y += rowH;
    }

    // ---- how long he has actually been listening -------------------------
    // The clock hunger runs on, and the only one that matters here: a board
    // that spent a week in a drawer has not aged a minute by this count.
    {
        const uint32_t m = Appetite::awakeMinutes();
        if (m >= 1440u)   snprintf(buf, sizeof buf, "%lud %luh", (unsigned long)(m / 1440u),
                                   (unsigned long)((m % 1440u) / 60u));
        else if (m >= 60) snprintf(buf, sizeof buf, "%luh %lum", (unsigned long)(m / 60u),
                                   (unsigned long)(m % 60u));
        else              snprintf(buf, sizeof buf, "%lum", (unsigned long)m);
        row(t, w, y, rowH, "AWAKE TIME", buf, Theme::WHITE);
        y += rowH;
    }

    // ---- and what he is growing into -------------------------------------
    {
        const uint8_t st = (uint8_t)Appetite::stage();
        if (st + 1 >= (uint8_t)Appetite::Stage::COUNT)
            snprintf(buf, sizeof buf, "%s", "nothing left to be");
        else
            snprintf(buf, sizeof buf, "%s at %u",
                     Appetite::stageName((Appetite::Stage)(st + 1)),
                     (unsigned)AppetiteCfg::STAGE_LEVEL[st + 1]);
        row(t, w, y, rowH, "NEXT STAGE", buf, Theme::VAPOR_YELLOW);
        y += rowH;
    }

    // ---- the hint, pulsing, exactly as the diary's does ------------------
    if (Theme::compact()) return;
    const float pulse = 0.825f + 0.175f * sinf((float)(now % 1600) / 1600.0f * 6.2831853f);
    const uint16_t col = Theme::blend(Theme::BG, Theme::CYAN, (uint16_t)(pulse * 255.0f));
    Theme::bodyFontOn(t);
    t.setTextColor(col, Theme::BG);
#if defined(SQW_SMALL)
    const char* hint = "press any button to go back";
#else
    const char* hint = "tap anywhere to go back";
#endif
    const int hw = t.textWidth(hint);
    t.setCursor((w - hw) / 2, y + (Theme::large() ? 6 : 10));
    t.print(hint);
    Theme::bodyFontOff(t);
}
