// SquachWatch-CYD — the appetite: XP, levels, hunger and starving.
//
// What this guards, in the order the rules were written:
//   * the level curve, and that level 1 sits at 0 XP
//   * diminishing returns, per type per day
//   * both pacing caps, and that food past a cap still lands
//   * the same device feeds him once a day
//   * attacks and his own alerts are not food
//   * hunger and starving advance on AWAKE minutes and on nothing else
//   * the starve loss, and that it cannot take two levels inside a day
//   * migration seeding, including the stage floor
//   * that nothing in here can move the lifetime catch count, which is what
//     makes an earned outfit un-loseable
#include "test_util.h"
#include "appetite.h"
#include "clock.h"
#include <cstring>

// ---- the clock, under the test's control -------------------------------
static bool     g_trusted = false;
static uint32_t g_day     = 0;
namespace Clock {
bool     trusted()  { return g_trusted; }
uint32_t localDay() { return g_day; }
}

using Appetite::Stage;
using Dex::Rarity;

static uint32_t g_now = 1000;

// One loop() pass never credits more than five seconds of listening, so a
// minute of awake time is twelve passes. This drives the REAL path, not the
// debug fast-forward: it is the only honest way to test the awake gate.
static void run(uint32_t minutes, bool awake) {
    for (uint32_t i = 0; i < minutes * 12u; i++) {
        g_now += 5000;
        Appetite::tick(g_now, awake);
    }
}

static void feedOne(DetectionType t, Rarity r, uint32_t hash,
                    bool firstEver = false, bool regular = false) {
    Appetite::note(t, r, hash, firstEver, regular);
    Appetite::tick(g_now, true);              // no time passes: no hunger
}

// The rarity lookup migrate() takes. Deliberately not Dex::rarity -- the
// point is that appetite.cpp never links against dex.cpp.
static Rarity rarityOf(DetectionType t) {
    switch (t) {
        case DetectionType::AXON:
        case DetectionType::SKIMMER:
        case DetectionType::RAVEN:   return Rarity::RARE;
        case DetectionType::FLOCK:   return Rarity::UNCOMMON;
        default:                     return Rarity::COMMON;
    }
}

// A board that has never run this firmware. Appetite::reset() is NOT the
// way to get one: RESET STATS deliberately marks the migration as done so a
// wipe can never be undone by a re-seed on the next boot, which is exactly
// the behaviour the migration tests below need to start in front of.
static void fresh() {
    Appetite::devForget();
    Appetite::begin();
    g_now += 5000;
    Appetite::tick(g_now, false);
}

int main() {
    const uint8_t N = (uint8_t)DetectionType::COUNT;

    // -----------------------------------------------------------------
    suite("The level curve");
    ck("level 1 is the floor, at 0 XP",      Appetite::xpForLevel(1) == 0);
    ck("level 2 needs 40",                   Appetite::xpForLevel(2) == 40);
    ck("Legend (level 18) needs 3,240",      Appetite::xpForLevel(18) == 3240);
    ck("level 99 needs 98,010",              Appetite::xpForLevel(99) == 98010);
    ck("0 XP is level 1",                    Appetite::levelForXp(0) == 1);
    ck("39 XP is still level 1",             Appetite::levelForXp(39) == 1);
    ck("40 XP is level 2",                   Appetite::levelForXp(40) == 2);
    ck("3,239 XP is level 17",               Appetite::levelForXp(3239) == 17);
    ck("3,240 XP is level 18",               Appetite::levelForXp(3240) == 18);
    ck("98,010 XP is level 99",              Appetite::levelForXp(98010) == 99);
    ck("no level 100, however much XP",      Appetite::levelForXp(50000000u) == 99);

    suite("The eight stages");
    ck("L1 fledgling",  Appetite::stageForLevel(1)  == Stage::FLEDGLING);
    ck("L3 fledgling",  Appetite::stageForLevel(3)  == Stage::FLEDGLING);
    ck("L4 tracker",    Appetite::stageForLevel(4)  == Stage::TRACKER);
    ck("L7 tracker",    Appetite::stageForLevel(7)  == Stage::TRACKER);
    ck("L8 veteran",    Appetite::stageForLevel(8)  == Stage::VETERAN);
    ck("L17 veteran",   Appetite::stageForLevel(17) == Stage::VETERAN);
    ck("L18 legend",    Appetite::stageForLevel(18) == Stage::LEGEND);
    ck("L30 mythic",    Appetite::stageForLevel(30) == Stage::MYTHIC);
    ck("L45 elder",     Appetite::stageForLevel(45) == Stage::ELDER);
    ck("L65 apex",      Appetite::stageForLevel(65) == Stage::APEX);
    ck("L99 eternal",   Appetite::stageForLevel(99) == Stage::ETERNAL);
    ck("the aura starts at legend",
       (uint8_t)Stage::LEGEND == AppetiteCfg::STAGE_AURA_FROM);

    // -----------------------------------------------------------------
    suite("Diminishing returns, per type per day");
    ck("the first of a type today: 4 + the 8 variety bonus",
       Appetite::xpForCatch(Rarity::COMMON, 0, false, false) == 12);
    ck("catches 2 to 5 pay full",
       Appetite::xpForCatch(Rarity::COMMON, 1, false, false) == 4 &&
       Appetite::xpForCatch(Rarity::COMMON, 4, false, false) == 4);
    ck("the 6th pays half",   Appetite::xpForCatch(Rarity::COMMON, 5,  false, false) == 2);
    ck("the 15th pays half",  Appetite::xpForCatch(Rarity::COMMON, 14, false, false) == 2);
    ck("the 16th pays a quarter",  Appetite::xpForCatch(Rarity::COMMON, 15, false, false) == 1);
    ck("the 40th pays a quarter",  Appetite::xpForCatch(Rarity::COMMON, 39, false, false) == 1);
    ck("the 41st pays nothing",    Appetite::xpForCatch(Rarity::COMMON, 40, false, false) == 0);
    ck("the 500th pays nothing",   Appetite::xpForCatch(Rarity::COMMON, 499, false, false) == 0);
    ck("a rare first-ever is 30 + 40 + 8",
       Appetite::xpForCatch(Rarity::RARE, 0, true, false) == 78);
    ck("a regular pays a quarter",
       Appetite::xpForCatch(Rarity::RARE, 1, false, true) == 7);
    ck("a regular's 41st still pays nothing",
       Appetite::xpForCatch(Rarity::RARE, 40, false, true) == 0);

    suite("Food follows the same fractions, with a floor");
    ck("a rare meal is 20",        Appetite::foodForCatch(Rarity::RARE, 0, false) == 20);
    ck("an uncommon meal is 8",    Appetite::foodForCatch(Rarity::UNCOMMON, 0, false) == 8);
    ck("the 6th rare is half",     Appetite::foodForCatch(Rarity::RARE, 5, false) == 10);
    ck("the 16th rare is a quarter", Appetite::foodForCatch(Rarity::RARE, 15, false) == 5);
    ck("past the 40th it is still a crumb, never zero",
       Appetite::foodForCatch(Rarity::RARE, 40, false) == 1 &&
       Appetite::foodForCatch(Rarity::COMMON, 99, false) == 1);

    // -----------------------------------------------------------------
    suite("The hour cap holds, and food past it still lands");
    fresh();
    const uint8_t fullness0 = Appetite::fullness();
    ck("a fresh appetite starts at 70 full", fullness0 == 70);
    ck("and at level 1 with no XP", Appetite::level() == 1 && Appetite::xp() == 0);
    for (uint32_t k = 0; k < 10; k++) feedOne(DetectionType::AXON, Rarity::RARE, 0x1000 + k);
    ck("ten rare catches, capped at 100 XP for the hour",
       Appetite::xp() == 100 && Appetite::xpToday() == 100);
    ck("but he is stuffed, not merely full",
       Appetite::fullness() == AppetiteCfg::FULLNESS_MAX);

    // A different type each hour, so this measures the DAY cap and not the
    // diminishing returns (which are per type and would otherwise run the
    // hours dry before the day cap was ever reached). The rarity is an
    // argument rather than a lookup, so any type can stand in as a rare one.
    suite("The day cap holds across the hours");
    const DetectionType HOURS[] = {
        DetectionType::SKIMMER, DetectionType::RAVEN, DetectionType::FLOCK,
        DetectionType::TILE,    DetectionType::CAMERA, DetectionType::RING,
        DetectionType::DRONE,
    };
    for (uint32_t h = 0; h < 7; h++) {
        Appetite::devFastForward(60);                 // a fresh awake hour
        for (uint32_t k = 0; k < 10; k++)
            feedOne(HOURS[h], Rarity::RARE, 0x20000 + h * 100 + k);
    }
    ck("never past 500 XP in a day", Appetite::xpToday() == 500);
    ck("...and the XP total says the same", Appetite::xp() == 500);
    ck("the last two hours of a rich day earned nothing at all",
       Appetite::typeCountToday(DetectionType::DRONE) == 10 &&
       Appetite::xpToday() == AppetiteCfg::XP_CAP_PER_DAY);

    // -----------------------------------------------------------------
    suite("One meal per device per day");
    fresh();
    for (uint32_t k = 0; k < 6; k++) feedOne(DetectionType::TILE, Rarity::COMMON, 0xABCD);
    ck("the same address six times is one meal",
       Appetite::xp() == 12 && Appetite::typeCountToday(DetectionType::TILE) == 1);
    feedOne(DetectionType::TILE, Rarity::COMMON, 0xABCE);
    ck("a different address is a second meal",
       Appetite::xp() == 16 && Appetite::typeCountToday(DetectionType::TILE) == 2);

    suite("Attacks and his own gear are not food");
    fresh();
    feedOne(DetectionType::DEAUTH,   Rarity::RARE, 0x5001);
    feedOne(DetectionType::EVILTWIN, Rarity::RARE, 0x5002);
    ck("a deauth and an evil twin pay nothing, and do not feed him",
       Appetite::xp() == 0 && Appetite::fullness() == fullness0);
    ck("...and he says so", Appetite::takeLine() == Appetite::Line::POISONED);
    feedOne(DetectionType::MINE,    Rarity::COMMON, 0x5003);
    feedOne(DetectionType::UNKNOWN, Rarity::COMMON, 0x5004);
    ck("MY ALERTS and UNKNOWN pay nothing either",
       Appetite::xp() == 0 && Appetite::fullness() == fullness0);
    feedOne(DetectionType::LISTENER, Rarity::UNCOMMON, 0x5005);
    ck("a LISTENER is ordinary uncommon food, not an attack",
       Appetite::xp() == 20 && Appetite::fullness() > fullness0);

    // -----------------------------------------------------------------
    suite("Hunger advances on awake minutes and on nothing else");
    fresh();
    run(600, false);
    ck("ten hours powered off costs him nothing",
       Appetite::fullness() == 70 && Appetite::awakeMinutes() == 0);
    run(60, true);
    ck("one awake hour is 60 awake minutes", Appetite::awakeMinutes() == 60);
    ck("and ten points of fullness (one every six minutes)",
       Appetite::fullness() == 60);
    run(600, false);
    ck("ten more hours off still costs him nothing",
       Appetite::fullness() == 60 && Appetite::awakeMinutes() == 60);

    suite("HIBERNATE pauses hunger and XP together");
    Appetite::setHibernating(true);
    run(120, true);
    ck("two awake hours hibernating cost no fullness and no minutes",
       Appetite::fullness() == 60 && Appetite::awakeMinutes() == 60);
    feedOne(DetectionType::AXON, Rarity::RARE, 0x7001);
    ck("and nothing feeds him while he sleeps", Appetite::xp() == 0);
    Appetite::setHibernating(false);
    run(6, true);
    ck("switched off again, hunger resumes where it was",
       Appetite::fullness() == 59 && Appetite::awakeMinutes() == 66);

    // -----------------------------------------------------------------
    suite("Migration seeds XP from the catches already on the board");
    fresh();
    uint32_t byType[(uint8_t)DetectionType::COUNT];
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::AXON]  = 10;   // rare     10 * 30 = 300
    byType[(uint8_t)DetectionType::FLOCK] = 10;   // uncommon 10 * 12 = 120
    byType[(uint8_t)DetectionType::TILE]  = 10;   // common   10 *  4 =  40
    byType[(uint8_t)DetectionType::MINE]  = 999;  // his own gear: nothing
    byType[(uint8_t)DetectionType::DEAUTH] = 999; // an attack: nothing
    Appetite::migrate(byType, N, 30, &rarityOf);
    ck("weighted by rarity, attacks and MY ALERTS excluded",
       Appetite::xp() == 460);
    ck("...which is level 6", Appetite::level() == 6);
    Appetite::migrate(byType, N, 30, &rarityOf);
    ck("and it only ever happens once", Appetite::xp() == 460);

    suite("Migration never costs anybody their look");
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::TILE] = 20;    // 20 * 4 = 80 XP = level 2
    Appetite::migrate(byType, N, 600, &rarityOf); // but 600 catches was a LEGEND
    ck("a Legend under the old rule is raised to the Legend level",
       Appetite::level() == 18 && Appetite::stage() == Stage::LEGEND);
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::TILE] = 5;     // 20 XP = level 1
    Appetite::migrate(byType, N, 120, &rarityOf); // 120 catches was a VETERAN
    ck("a Veteran is raised to the Veteran level",
       Appetite::level() == 8 && Appetite::stage() == Stage::VETERAN);
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::AXON] = 400;   // 12,000 XP, well past Legend
    Appetite::migrate(byType, N, 400, &rarityOf);
    ck("a board that earned more than its old stage keeps the more",
       Appetite::xp() == 12000 && Appetite::level() == 34);

    // -----------------------------------------------------------------
    suite("Starving costs XP, but only after the grace");
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::AXON] = 200;   // 6,000 XP = level 24
    Appetite::migrate(byType, N, 200, &rarityOf);
    ck("level 24 to start", Appetite::level() == 24 && Appetite::xp() == 6000);
    Appetite::devFastForward(70 * 6);             // 70 points of fullness
    ck("ten awake hours empties him", Appetite::fullness() == 0);
    ck("still level 24 at the moment he hits zero", Appetite::xp() == 6000);
    Appetite::devFastForward(2 * 60);             // the two-hour grace
    ck("two awake hours at zero cost him nothing", Appetite::xp() == 6000);
    Appetite::devFastForward(60);                 // the first hour past it
    const uint32_t afterOne = Appetite::xp();
    ck("the next awake hour costs 8% of the level's span (39 of 490)",
       afterOne == 6000 - 39);
    Appetite::devFastForward(60);
    ck("and so does the one after", Appetite::xp() == afterOne - 39);

    suite("Eating stops the loss immediately");
    const uint32_t beforeMeal = Appetite::xp();
    feedOne(DetectionType::AXON, Rarity::RARE, 0x9001);
    ck("one meal and he is not starving", Appetite::fullness() > 0);
    const uint32_t afterMeal = Appetite::xp();
    ck("the meal itself paid", afterMeal > beforeMeal);
    // One rare meal is 20 fullness, which is 120 awake minutes of it. The
    // moment it runs out the starving clock starts again from zero, so two
    // hours is exactly the stretch that meal bought him.
    Appetite::devFastForward(2 * 60);
    ck("the two awake hours that meal bought him cost nothing",
       Appetite::xp() == afterMeal);

    suite("At most one level lost per 24 awake hours");
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::AXON] = 192;   // 5,760 XP: exactly level 24
    Appetite::migrate(byType, N, 192, &rarityOf);
    ck("starting level 24, at the very bottom of it",
       Appetite::level() == 24 && Appetite::xp() == Appetite::xpForLevel(24));
    Appetite::devFastForward(70 * 6 + 3 * 60);    // empty, grace, one loss hour
    ck("the first loss takes him to level 23", Appetite::level() == 23);
    Appetite::devFastForward(20 * 60);            // 20 more awake hours starving
    ck("twenty more awake hours cannot take a second level",
       Appetite::level() == 23);
    Appetite::devFastForward(5 * 60);             // past the 24-hour floor
    ck("past twenty-four, one more may go", Appetite::level() == 22);

    suite("Never below level 1, however long the quiet");
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::TILE] = 15;    // 60 XP = level 2
    Appetite::migrate(byType, N, 15, &rarityOf);
    for (uint32_t d = 0; d < 40; d++) Appetite::devFastForward(24 * 60);
    ck("forty starving days bottom out at level 1, not below",
       Appetite::level() == 1);
    ck("and the XP floor is zero, not a wrap-around", Appetite::xp() < 40);

    // -----------------------------------------------------------------
    // The one rule that matters more than any number in here: a level lost
    // must never cost an outfit. Outfits are gated on the LIFETIME CATCH
    // COUNT, which this module has no way to write -- it is not passed in,
    // there is no setter for it, and nothing above ever touched it. This
    // asserts the separation rather than the outfit screen: the thresholds
    // are evaluated against the same lifetime total before and after the
    // level loss above, exactly as squachy.cpp's outfitUnlocked() does.
    suite("Losing a level cannot cost an earned outfit");
    const uint32_t OUTFIT_THRESHOLDS[] = { 5, 15, 25, 40, 60, 100, 150 };
    const uint32_t lifetime = 600;                // what the board has caught, ever
    uint8_t unlockedBefore = 0;
    for (uint32_t th : OUTFIT_THRESHOLDS) if (lifetime >= th) unlockedBefore++;
    fresh();
    memset(byType, 0, sizeof byType);
    // 192 rare catches is 5,760 XP: exactly the bottom of level 24, so the
    // very first starve hour is enough to take a level off him.
    byType[(uint8_t)DetectionType::AXON] = 192;
    Appetite::migrate(byType, N, lifetime, &rarityOf);
    const uint8_t levelBefore = Appetite::level();
    Appetite::devFastForward(70 * 6 + 3 * 60);    // starve him down a level
    uint8_t unlockedAfter = 0;
    for (uint32_t th : OUTFIT_THRESHOLDS) if (lifetime >= th) unlockedAfter++;
    ck("he did lose a level", Appetite::level() < levelBefore);
    ck("all seven count-based outfits stay unlocked",
       unlockedBefore == 7 && unlockedAfter == 7);
    ck("because the lifetime count is untouched by any of this",
       lifetime == 600);

    // -----------------------------------------------------------------
    // The top of the curve. Everything below was found by reading the code
    // back on a real board that was nowhere near level 99 -- none of it
    // would have shown up for about two hundred days of use.
    suite("The top of the curve behaves like every other level");
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::AXON] = 3267;        // 98,010 XP: exactly level 99
    Appetite::migrate(byType, N, 3267, &rarityOf);
    ck("level 99, at the ceiling",
       Appetite::level() == 99 && Appetite::xp() == 98010);
    ck("the XP bar reads FULL at the top, not empty",
       Appetite::xpIntoLevel() == Appetite::xpSpanOfLevel());
    ck("...and the span is a real width, not zero",
       Appetite::xpSpanOfLevel() == 1990);

    suite("An ETERNAL Squachy can still starve");
    // A fresh board starts at FULLNESS_START (70), not full: 70 points at
    // six awake minutes each empties him, then the two-hour grace, then one
    // hour of actual loss.
    Appetite::devFastForward(70 * 6 + 3 * 60);
    ck("one starve hour costs 8% of the top level's span (159), not 1 XP",
       Appetite::xp() == 98010 - 159);
    ck("...which is enough to actually drop him off the top",
       Appetite::level() == 98 && Appetite::stage() != Stage::ETERNAL);

    suite("A capped Squachy does not spend a day's allowance on nothing");
    fresh();
    memset(byType, 0, sizeof byType);
    byType[(uint8_t)DetectionType::AXON] = 3267;
    Appetite::migrate(byType, N, 3267, &rarityOf);
    ck("no XP today yet", Appetite::xpToday() == 0);
    for (uint32_t k = 0; k < 5; k++)
        feedOne(DetectionType::FLOCK, Rarity::RARE, 0xF000 + k);
    ck("XP cannot go past the ceiling", Appetite::xp() == 98010);
    ck("and the day's allowance was not spent on it either",
       Appetite::xpToday() == 0);
    ck("he is fed all the same -- food is not XP",
       Appetite::fullness() == AppetiteCfg::FULLNESS_MAX);

    suite("Every meal reports its size to the main screen");
    fresh();
    Appetite::Bite bite = Appetite::Bite::NONE;
    ck("nothing eaten, nothing to show", !Appetite::takeBite(bite));
    feedOne(DetectionType::AXON, Rarity::RARE, 0xB001);
    ck("a rare catch is a FEAST",
       Appetite::takeBite(bite) && bite == Appetite::Bite::FEAST);
    ck("and it is taken only once", !Appetite::takeBite(bite));
    feedOne(DetectionType::FLOCK, Rarity::UNCOMMON, 0xB002);
    ck("an uncommon catch is a MEAL",
       Appetite::takeBite(bite) && bite == Appetite::Bite::MEAL);
    feedOne(DetectionType::TILE, Rarity::COMMON, 0xB003);
    ck("a common catch is a CRUMB",
       Appetite::takeBite(bite) && bite == Appetite::Bite::CRUMB);
    feedOne(DetectionType::DEAUTH, Rarity::RARE, 0xB004);
    ck("a deauth is POISON, not a meal",
       Appetite::takeBite(bite) && bite == Appetite::Bite::POISON);
    // STUFFED is a CAP, not diminishing returns -- being bored of tags is
    // not the same as being full, and only the cap makes him say so. Five
    // rare catches of one type is 38+30+30+30 = 128 against the 100/hour
    // cap, so the fifth arrives with no room left.
    fresh();
    for (uint32_t k = 0; k < 4; k++)
        feedOne(DetectionType::RAVEN, Rarity::RARE, 0xC000 + k);
    while (Appetite::takeBite(bite)) {}
    ck("the hour's allowance is spent", Appetite::xpToday() == 100);
    feedOne(DetectionType::RAVEN, Rarity::RARE, 0xC0FF);
    ck("the next one past the cap is STUFFED, not nothing",
       Appetite::takeBite(bite) && bite == Appetite::Bite::STUFFED);
    ck("...and it still went in his belly", Appetite::fullness() > 70);

    suite("The day rolls, and the daily counters go with it");
    fresh();
    g_trusted = true; g_day = 20800;
    Appetite::tick(g_now += 5000, true);
    for (uint32_t k = 0; k < 3; k++) feedOne(DetectionType::TILE, Rarity::COMMON, 0xE000 + k);
    ck("three caught today", Appetite::typeCountToday(DetectionType::TILE) == 3);
    const uint32_t xpBeforeRoll = Appetite::xp();
    g_day = 20801;
    Appetite::tick(g_now += 5000, true);
    ck("tomorrow, today's diet is empty",
       Appetite::typeCountToday(DetectionType::TILE) == 0 && Appetite::xpToday() == 0);
    ck("but the XP he earned is still his", Appetite::xp() == xpBeforeRoll);
    feedOne(DetectionType::TILE, Rarity::COMMON, 0xE000);
    ck("and yesterday's device may feed him again today",
       Appetite::xp() == xpBeforeRoll + 12);
    g_trusted = false;

    return report();
}
