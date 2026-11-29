// SquachWatch-CYD — the appetite's numbers, all of them, in one place.
//
// This file is only constants. Every number the appetite system uses lives
// here so it can be tuned without reading a line of logic; appetite.cpp
// holds the rules and never hard-codes a value that belongs here.
// docs/APPETITE.md explains each of these in plain words.
//
// Part of SquachWatch-CYD. Licensed GPL-3.0, like the rest of the project.
#pragma once
#include <stdint.h>

namespace AppetiteCfg {

// ---- XP per catch, by the DEX's rarity for the type (see Dex::rarity) ----
static const uint16_t XP_COMMON   = 4;    // a Tile, an AirTag, a doorbell
static const uint16_t XP_UNCOMMON = 12;   // a Flock, a drone, a listener
static const uint16_t XP_RARE     = 30;   // an Axon, a skimmer, a Raven

// ---- one-off bonuses, added on top of the rarity XP ----
static const uint16_t XP_FIRST_EVER_OF_TYPE  = 40;  // the very first of a type, ever
static const uint16_t XP_FIRST_OF_TYPE_TODAY = 8;   // variety: first of that type today

// ---- fullness per catch, by the same rarity ----
static const uint8_t FOOD_COMMON   = 3;
static const uint8_t FOOD_UNCOMMON = 8;
static const uint8_t FOOD_RARE     = 20;
// Any catch that feeds him at all feeds him at least this much, however
// far the diminishing returns have cut it down. A crumb is still a crumb.
static const uint8_t FOOD_MIN      = 1;

// ---- diminishing returns, counted per detection type per day ----
// Catch 1..DR_FULL_UPTO of a type today pays full XP; up to DR_HALF_UPTO
// pays half; up to DR_QUARTER_UPTO pays a quarter; past that, no XP at all
// (the catch is still counted everywhere else -- it just stops being food
// for the level).
static const uint16_t DR_FULL_UPTO    = 5;
static const uint16_t DR_HALF_UPTO    = 15;
static const uint16_t DR_QUARTER_UPTO = 40;

// ---- the regulars discount ----
// A device seen on this many different days is furniture: the Ring across
// the road, the telly, your own doorbell. It still feeds him, at a quarter.
// Matches Regulars::DAYS_TO_BE; raising it here does not change who gets a
// name, only who gets the discount.
static const uint8_t  REGULAR_DAYS = 3;
static const uint16_t REGULAR_NUM  = 1;    // 1/4 = 25%
static const uint16_t REGULAR_DEN  = 4;

// ---- the same device, again today ----
// A daily set of salted hashes: one device feeds him once per day at most.
// 512 slots is 2 KB of RAM. The salt is redrawn every day roll, so nothing
// in the table can be matched back to a device after the day turns.
static const uint16_t SEEN_SLOTS = 512;

// ---- pacing, so a target-rich spot cannot rocket him ----
static const uint16_t XP_CAP_PER_AWAKE_HOUR = 100;  // per awake hour
static const uint16_t XP_CAP_PER_DAY        = 500;  // per day
// Food past a cap still fills his belly; it just earns no XP. With the day
// cap at 500 the fastest possible Legend is about a week, level 50 about
// 50 days and level 99 about 200 days.

// ---- the level curve ----
// Total XP to have reached level L is LEVEL_XP_K * L * L. Level 1 sits at
// 0 XP (the floor), and LEVEL_MAX 99 is 98,010 XP.
static const uint32_t LEVEL_XP_K = 10;
static const uint8_t  LEVEL_MIN  = 1;
static const uint8_t  LEVEL_MAX  = 99;

// ---- the eight growth stages, by level ----
// Eight so a stage fits the three spare bits in the SquachMesh appearance
// word (see squachmesh.h). The first four keep the looks they already had.
static const uint8_t STAGE_LEVEL[8] = { 1, 4, 8, 18, 30, 45, 65, 99 };
//                                      FLEDGLING TRACKER VETERAN LEGEND
//                                      MYTHIC ELDER APEX ETERNAL
// At and above this stage index the aura is lit (LEGEND).
static const uint8_t STAGE_AURA_FROM = 3;

// ---- hunger: only ever advances on awake minutes ----
static const uint8_t  FULLNESS_MAX   = 100;
static const uint8_t  FULLNESS_START = 70;   // on first boot only
// One point off every this many awake minutes: full to empty in about ten
// awake hours.
static const uint8_t  HUNGER_DROP_EVERY_AWAKE_MIN = 6;
static const uint8_t  HUNGER_DROP                 = 1;
static const uint8_t  HUNGRY_BELOW   = 35;   // below this he says he is hungry
// STARVING is fullness 0. He loses nothing for this many awake hours at 0.
static const uint8_t  STARVE_GRACE_HOURS = 2;
// After the grace, every awake hour costs him this percentage of the XP
// span of his CURRENT level (the span is LEVEL_XP_K * (2L + 1)).
static const uint8_t  STARVE_LOSS_PCT = 8;
// And however long he starves, he cannot drop more than one level inside
// this many awake hours. Eating anything stops the loss immediately.
static const uint8_t  STARVE_LEVEL_FLOOR_HOURS = 24;

// ---- the day ----
// With a trusted clock the day is Clock::localDay(), the same number the
// regulars count in. Without one, the day rolls every this many awake
// minutes (24 awake hours).
static const uint32_t FALLBACK_DAY_AWAKE_MIN = 1440;

// ---- attacks are not food ----
// DEAUTH and EVIL TWIN are someone attacking the air around him: no XP, no
// fullness, and he says so. HACKER is pentest hardware sitting in the room
// rather than an attack in progress, so by default it feeds him like any
// other RARE catch. Set this to 1 to treat it as poison too.
static const uint8_t POISON_HACKER = 0;

// ---- housekeeping ----
// The queue pushLog() drops a catch into, drained in loop(). Eight bytes a
// slot. A flood that overruns it loses the overflow, which is what the
// pacing caps would have done with it anyway.
static const uint8_t  QUEUE_SLOTS   = 32;
// How often the state reaches flash, and it is also written before an OTA
// restart. Five minutes, following DetectionEngine::saveLifetime()'s rule
// that a flash write stalls both cores and so stays rare.
static const uint32_t SAVE_EVERY_MS = 300000;
// How long between two of the same kind of spoken line, so he mentions
// being hungry without going on about it.
static const uint32_t LINE_COOLDOWN_MS = 180000;

}  // namespace AppetiteCfg
