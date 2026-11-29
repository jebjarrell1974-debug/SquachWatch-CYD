// SquachWatch-CYD — the appetite: XP, levels, hunger and the growth stage.
//
// WHAT THIS IS, AND WHAT IT IS NOT.
//
// The lifetime catch count (DetectionEngine::lifetimeTotal and
// _lifetimeByType) is untouched by everything in here. It still counts
// every catch forever and still drives the count-based outfits, C1iPPY,
// the MILESTONES quips, the stat lines and the DEX. Because that number
// never goes down, nothing already earned can ever be taken away.
//
// This is a SECOND, separate number: XP. XP buys levels, levels pick the
// growth stage, and the growth stage is the only thing that moved off the
// catch count -- so his fur and his aura can now go backwards, and nothing
// else can.
//
// It feeds only on catches the firmware already makes. Nothing in here
// transmits, connects to, probes or rings anything.
//
// WHERE THE WORK HAPPENS. note() is called from the Bluetooth host task
// and from the WiFi path, so it does nothing but push one eight-byte
// record into a ring buffer. Every sum, every comparison, every flash
// write and every pixel happens in tick(), from loop(). This is the same
// split Dex and Regulars already use, and for the same reason: a flash
// write stalls both cores, and the task that receives adverts must not be
// the one doing it.
//
// NO DEVICE IDENTITY IS KEPT. The once-per-day-per-device rule needs to
// recognise a device it has already fed on today, so it keeps a table of
// salted 32-bit hashes in RAM -- never an address, never a name, never
// anything written to flash. The salt is redrawn at every day roll, which
// retires the whole table with it.
//
// Design ideas were taken from two projects that did this before, with no
// code copied from either: TamaFi v2 by CiferTech (MIT) for a virtual pet
// fed by what the radios hear, and Pwnagotchi's age/exp plugins (GPL-3.0)
// for XP, a quadratic level curve and named ranks. TamaFi's "aggressive
// mode" transmits deauth bursts; nothing of that kind is here or wanted --
// this module is receive-only, like the rest of this firmware.
//
// Part of SquachWatch-CYD. Licensed GPL-3.0, like the rest of the project.
#pragma once
#include <stdint.h>
#include "state.h"
#include "dex.h"              // Dex::Rarity only -- no call into dex.cpp
#include "appetite_config.h"

namespace Appetite {

// Eight of them, so one fits the three spare bits of the SquachMesh
// appearance word. The first four are the stages that already existed.
enum class Stage : uint8_t {
    FLEDGLING = 0, TRACKER = 1, VETERAN = 2, LEGEND = 3,
    MYTHIC    = 4, ELDER   = 5, APEX    = 6, ETERNAL = 7,
    COUNT     = 8
};
const char* stageName(Stage s);

// Something for him to say. One at a time, oldest first.
enum class Line : uint8_t {
    NONE = 0,
    HUNGRY,        // fullness under HUNGRY_BELOW
    STARVING,      // fullness at 0
    STUFFED,       // food arrived with a cap already reached -- said once
    POISONED,      // a DEAUTH or an EVIL TWIN: an attack, not a meal
    NEW_TASTE,     // the very first catch of a type, ever
    LEVEL_UP,
    LEVEL_DOWN,
    HIBERNATING    // the HIBERNATE switch is on
};

// Loads the saved state. Call before migrate().
void begin();

// Once in the life of a board: seeds XP from the catches it already has,
// using the rarity weights with no diminishing returns and no caps, then
// raises it if need be so the growth stage he had under the old
// catch-count rule is not lost on the update. Does nothing on later boots.
// `byType` is indexed by DetectionType, `n` its length. The rarity lookup
// comes in as a function pointer (pass &Dex::rarity) so this module needs
// the Dex::Rarity TYPE but never links against dex.cpp -- which is what
// lets the host test build it on its own.
void migrate(const uint32_t* byType, uint8_t n, uint32_t lifetimeTotal,
             Dex::Rarity (*rarityOf)(DetectionType));

// ---- the hot path: from the radio tasks ----------------------------------
// The daily salt an address is hashed with. Hash, pass the hash to note(),
// let the address go: this module never holds one.
uint32_t salt();
uint32_t hashDevice(const uint8_t* mac);
// One new catch. Pushes a record into the ring and returns; all of the
// reasoning about it happens later, in tick(). `firstEverOfType` must be
// read from the lifetime-by-type count BEFORE it is incremented.
void note(DetectionType type, Dex::Rarity rarity, uint32_t deviceHash,
          bool firstEverOfType, bool regular);

// ---- from loop() --------------------------------------------------------
// Drains the ring, advances hunger, rolls the day, starves him if he has
// earned it, and writes flash when it is due. `awake` must be true ONLY
// while the radios are really listening: not powered off, not resting,
// not mid-OTA, not in charge mode, not hibernating. Hunger, starving and
// XP all stop dead when it is false.
void tick(uint32_t now, bool awake);
// Writes the state now if it has changed. For an OTA restart.
void flush();

// ---- what the screens read ----------------------------------------------
uint32_t xp();
uint8_t  level();
Stage    stage();
uint8_t  fullness();
uint16_t xpToday();            // earned today, against XP_CAP_PER_DAY
uint32_t awakeMinutes();       // lifetime, and the clock hunger runs on
uint32_t xpIntoLevel();        // for the bar
uint32_t xpSpanOfLevel();      // ...and its width
uint16_t typeCountToday(DetectionType t);   // today's diet
bool     starving();
bool     hungry();

// HIBERNATE (Settings): pauses hunger, starving and XP together, for a
// board sitting in a drawer on a charger.
bool hibernating();
void setHibernating(bool on);

// What the last catch actually did to him, so the main screen can show it
// rather than only the FOOD BOWL knowing. Set when a catch is eaten, taken
// once by whoever draws him.
//
// Deliberately about the MEAL and not about the catch: a rare first-ever is
// a FEAST, the fortieth tag of the day is a CRUMB, and a catch that arrives
// past a cap still fills him, which is STUFFED. POISON is a DEAUTH or an
// EVIL TWIN -- nothing to eat and he says so.
enum class Bite : uint8_t { NONE, CRUMB, MEAL, FEAST, STUFFED, POISON };
bool takeBite(Bite& b);

// One line at a time, Line::NONE when he has nothing to add.
Line        takeLine();
const char* lineText(Line l);
// A stage he has just moved to and that has not been celebrated yet.
bool takeStageChange(Stage& to, bool& up);

// RESET STATS takes the appetite with it.
void reset();

// ---- pure arithmetic, same answers on a desktop ------------------------
uint8_t  levelForXp(uint32_t xp);
uint32_t xpForLevel(uint8_t level);     // total XP to have reached it
Stage    stageForLevel(uint8_t level);
// The XP a single catch is worth, given how many of that type have already
// been caught today. Exposed because it is the whole of the diminishing
// returns rule and it is worth a test of its own.
uint16_t xpForCatch(Dex::Rarity rarity, uint16_t countTodayBefore,
                    bool firstEverOfType, bool regular);
uint8_t  foodForCatch(Dex::Rarity rarity, uint16_t countTodayBefore, bool regular);

// The debug seam behind the HUNGER serial command: pretends this many
// awake minutes went by, so starving can be tested without the wait.
void devFastForward(uint32_t minutes);
// Wipes the saved state as if the board had never run this firmware,
// INCLUDING the "already migrated" flag that reset() deliberately keeps.
// For the host tests only; nothing on the device calls it.
void devForget();

}  // namespace Appetite
