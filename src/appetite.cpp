// SquachWatch-CYD — the appetite. See appetite.h for what this is and is not.
//
// Design ideas from TamaFi v2 by CiferTech (MIT) and Pwnagotchi's age/exp
// plugins (GPL-3.0); no code copied from either. Nothing here transmits.
//
// Part of SquachWatch-CYD. Licensed GPL-3.0, like the rest of the project.
#include "appetite.h"
#include "clock.h"
#include <Preferences.h>
#include <Arduino.h>
#include <esp_random.h>
#include <string.h>

namespace Appetite {

namespace {

using namespace AppetiteCfg;

const uint8_t TYPE_N = (uint8_t)DetectionType::COUNT;

// ---------------------------------------------------------------------
// What survives a restart. One small NVS blob, written at most every
// SAVE_EVERY_MS and once more before an OTA restart -- the rule
// DetectionEngine::saveLifetime() sets for every counter on this board.
//
// Every "when" in here is an AWAKE MINUTE, not a millisecond and not a
// wall-clock time. That is the whole of rule F: a board in a drawer does
// not advance one of these, so it cannot get hungry and cannot starve.
// ---------------------------------------------------------------------
struct __attribute__((packed)) Saved {
    uint16_t version;
    uint32_t xp;
    uint32_t awakeMin;            // lifetime awake minutes
    uint32_t day;                 // the day the daily counters below belong to
    uint32_t hourBucket;          // awakeMin/60 that xpThisHour belongs to
    uint32_t lastHungerAwakeMin;  // when fullness last dropped a point
    uint32_t zeroAtAwakeMin;      // when fullness first reached 0
    uint32_t lastDropAwakeMin;    // when he last actually lost a level
    uint16_t starveHoursPaid;     // starve hours already charged for
    uint16_t xpToday;
    uint16_t xpThisHour;
    uint16_t perType[TYPE_N];     // catches of each type today
    uint8_t  fullness;
    uint8_t  migrated;            // the one-time seeding has been done
    uint8_t  hibernate;
    uint8_t  atZero;              // fullness is 0 and zeroAtAwakeMin means something
    uint8_t  everDropped;         // lastDropAwakeMin means something
};

const uint16_t VERSION = 1;

Saved s_s;
bool  s_began = false;
bool  s_dirty = false;

Preferences s_prefs;
const char* NS  = "appetite";
const char* KEY = "state";

// ---------------------------------------------------------------------
// The daily set of salted hashes: 512 slots, 2 KB, RAM only. It answers
// one question -- "has this device already fed him today" -- and it is
// wiped, salt and all, at every day roll. No address, no name and nothing
// that could be matched back to a device is ever stored, here or in flash.
// ---------------------------------------------------------------------
uint32_t s_seen[SEEN_SLOTS];
uint32_t s_salt = 0;

// ---------------------------------------------------------------------
// The ring pushLog() drops a catch into. note() writes the record, then
// publishes the head; tick() is the only reader. pushLog() already holds
// the log lock, so the two producers (the Bluetooth host task and the
// WiFi path) never write it at the same moment.
// ---------------------------------------------------------------------
struct __attribute__((packed)) Rec {
    uint32_t hash;
    uint8_t  type;
    uint8_t  rarity;
    uint8_t  flags;
    uint8_t  spare;
};
const uint8_t F_FIRST_EVER = 1 << 0;
const uint8_t F_REGULAR    = 1 << 1;

Rec               s_q[QUEUE_SLOTS];
volatile uint8_t  s_qHead = 0;      // written by note()
volatile uint8_t  s_qTail = 0;      // written by tick()

// ---- loop()-side bookkeeping, none of it worth saving ----------------
uint32_t s_lastMs  = 0;      // when tick() last ran
uint32_t s_accumMs = 0;      // awake milliseconds not yet a whole minute
uint32_t s_nowMs   = 0;
uint32_t s_savedMs = 0;
bool     s_stuffedSaid = false;     // the stuffed line, once a day

Bite  s_bite = Bite::NONE;        // the last meal, for the main screen
Stage s_stagePending = Stage::COUNT;
bool  s_stageHave    = false;
bool  s_stageUp      = false;

const uint8_t LINE_N = 9;           // Line::HIBERNATING + 1
Line     s_lineQ[4];
uint8_t  s_lineHead = 0, s_lineTail = 0;
uint32_t s_lineLast[LINE_N];
uint8_t  s_lineRot = 0;

// ---------------------------------------------------------------------
// Rules
// ---------------------------------------------------------------------
// Queues one of his lines. Defined below, used by setXp() above it.
void pushLine(Line l);


// An attack on the air around him, not a meal. He gets nothing and says so.
bool isPoison(DetectionType t) {
    if (t == DetectionType::DEAUTH || t == DetectionType::EVILTWIN) return true;
    if (POISON_HACKER && t == DetectionType::HACKER) return true;
    return false;
}

// Nothing to eat here either, but nothing to complain about: MY ALERTS are
// the owner's own gear (so he cannot be farmed off it) and UNKNOWN is not a
// kind of thing. LISTENER is NOT in this list -- the DEX calls it UNCOMMON
// and its kind is LISTENER, not ATTACK, so it is ordinary food.
bool isNoFood(DetectionType t) {
    return t == DetectionType::MINE || t == DetectionType::UNKNOWN ||
           (uint8_t)t >= TYPE_N;
}

uint16_t baseXp(Dex::Rarity r) {
    switch (r) {
        case Dex::Rarity::RARE:     return XP_RARE;
        case Dex::Rarity::UNCOMMON: return XP_UNCOMMON;
        default:                    return XP_COMMON;
    }
}
uint8_t baseFood(Dex::Rarity r) {
    switch (r) {
        case Dex::Rarity::RARE:     return FOOD_RARE;
        case Dex::Rarity::UNCOMMON: return FOOD_UNCOMMON;
        default:                    return FOOD_COMMON;
    }
}

// The diminishing-returns fraction for the n-th catch of a type today,
// applied as a numerator over a denominator so there is no floating point
// anywhere in the appetite.
void drFraction(uint16_t n, uint16_t& num, uint16_t& den) {
    if      (n <= DR_FULL_UPTO)    { num = 1; den = 1; }
    else if (n <= DR_HALF_UPTO)    { num = 1; den = 2; }
    else if (n <= DR_QUARTER_UPTO) { num = 1; den = 4; }
    else                           { num = 0; den = 1; }
}

uint32_t freshSalt() {
    uint32_t s = esp_random();
    if (!s) s = 0x9E3779B9u;          // never zero: zero is "empty slot"
    return s;
}

bool seenToday(uint32_t h) {
    if (!h) h = 1;
    const uint16_t i = (uint16_t)(h % SEEN_SLOTS);
    for (uint16_t k = 0; k < 8; k++) {
        const uint16_t j = (uint16_t)((i + k) % SEEN_SLOTS);
        if (s_seen[j] == 0) return false;      // an empty slot ends the probe
        if (s_seen[j] == h) return true;
    }
    return false;
}

void markSeen(uint32_t h) {
    if (!h) h = 1;
    const uint16_t i = (uint16_t)(h % SEEN_SLOTS);
    for (uint16_t k = 0; k < 8; k++) {
        const uint16_t j = (uint16_t)((i + k) % SEEN_SLOTS);
        if (s_seen[j] == 0 || s_seen[j] == h) { s_seen[j] = h; return; }
    }
    // Eight in a row taken: overwrite the first. One missed de-dupe is one
    // extra meal, and the two XP caps bound what that can ever be worth.
    s_seen[i] = h;
}

// The width of a level: what the bar measures and what the starve loss is a
// percentage of. The top level needs its own answer -- xpForLevel(100)
// clamps back to xpForLevel(99), so the subtraction gives ZERO there, the
// starve loss floors at 1 XP an hour and an ETERNAL Squachy becomes
// immune to starving (1,970 starve hours to drop a level, against 13 at
// level 98). Carry the curve on past the top instead.
uint32_t xpSpan(uint8_t level) {
    if (level >= LEVEL_MAX) return LEVEL_XP_K * (2u * (uint32_t)LEVEL_MAX + 1u);
    return xpForLevel((uint8_t)(level + 1)) - xpForLevel(level);
}

// Every level and stage transition goes through here, so the lines and the
// celebration are raised in exactly one place whichever direction he moved.
void setXp(uint32_t nx) {
    const uint32_t ceiling = xpForLevel(LEVEL_MAX);
    if (nx > ceiling) nx = ceiling;
    if (nx == s_s.xp) return;
    const uint8_t oldL = levelForXp(s_s.xp);
    const Stage   oldS = stageForLevel(oldL);
    s_s.xp = nx;
    const uint8_t newL = levelForXp(nx);
    const Stage   newS = stageForLevel(newL);
    if (newL != oldL) pushLine(newL > oldL ? Line::LEVEL_UP : Line::LEVEL_DOWN);
    if (newS != oldS) {
        s_stagePending = newS;
        s_stageUp      = (uint8_t)newS > (uint8_t)oldS;
        s_stageHave    = true;
    }
    s_dirty = true;
}

void feed(uint8_t food) {
    if (!food) return;
    const uint16_t f = (uint16_t)s_s.fullness + food;
    s_s.fullness = f > FULLNESS_MAX ? FULLNESS_MAX : (uint8_t)f;
    // Eating anything at all stops the starving clock dead.
    if (s_s.fullness) { s_s.atZero = 0; s_s.starveHoursPaid = 0; }
    s_dirty = true;
}

void rollDay(uint32_t d) {
    s_s.day        = d;
    s_s.xpToday    = 0;
    s_s.xpThisHour = 0;
    memset(s_s.perType, 0, sizeof s_s.perType);
    memset(s_seen, 0, sizeof s_seen);
    s_salt         = freshSalt();
    s_stuffedSaid  = false;
    s_dirty        = true;
}

// With a trusted clock the day is the one the regulars count in. Without
// one it rolls every FALLBACK_DAY_AWAKE_MIN awake minutes, and the small
// numbers that produces cannot collide with a real day number (which is
// days since 1970, about 20,800 today).
uint32_t currentDay() {
    if (Clock::trusted()) {
        const uint32_t d = Clock::localDay();
        if (d) return d;
    }
    return 1u + s_s.awakeMin / FALLBACK_DAY_AWAKE_MIN;
}

void consume(const Rec& r) {
    const DetectionType t = (DetectionType)r.type;
    if (isPoison(t)) { pushLine(Line::POISONED); s_bite = Bite::POISON; return; }
    if (isNoFood(t)) return;
    // The same device, again today: one meal per device per day.
    if (seenToday(r.hash)) return;
    markSeen(r.hash);

    const uint16_t before    = s_s.perType[(uint8_t)t];
    const bool     firstEver = (r.flags & F_FIRST_EVER) != 0;
    const bool     regular   = (r.flags & F_REGULAR) != 0;

    uint16_t gain = xpForCatch((Dex::Rarity)r.rarity, before, firstEver, regular);
    const uint8_t food = foodForCatch((Dex::Rarity)r.rarity, before, regular);
    if (s_s.perType[(uint8_t)t] < 0xFFFFu) s_s.perType[(uint8_t)t]++;

    // The two caps. Food that arrives past one still fills his belly; it
    // just stops being worth anything, and he says so once a day.
    bool capped = false;
    if (gain) {
        const uint16_t dayLeft  = s_s.xpToday    < XP_CAP_PER_DAY        ? (uint16_t)(XP_CAP_PER_DAY - s_s.xpToday)        : 0;
        const uint16_t hourLeft = s_s.xpThisHour < XP_CAP_PER_AWAKE_HOUR ? (uint16_t)(XP_CAP_PER_AWAKE_HOUR - s_s.xpThisHour) : 0;
        const uint16_t room     = dayLeft < hourLeft ? dayLeft : hourLeft;
        if (gain > room) { gain = room; capped = true; }
    }

    feed(food);
    // How big a mouthful that was, in the terms the screen cares about.
    // Measured against the rarity bands rather than an absolute: a full
    // common catch and a quartered rare are both honestly a MEAL.
    if (food >= FOOD_RARE)          s_bite = Bite::FEAST;
    else if (food >= FOOD_UNCOMMON) s_bite = Bite::MEAL;
    else                            s_bite = Bite::CRUMB;
    if (gain) {
        // At the very top of the curve the XP cannot be banked, and an
        // allowance spent on nothing would have the FOOD BOWL counting a
        // day's learning he never did.
        const uint32_t ceiling = xpForLevel(LEVEL_MAX);
        if (s_s.xp >= ceiling) {
            gain = 0;
            capped = true;
        } else {
            if (s_s.xp + gain > ceiling) gain = (uint16_t)(ceiling - s_s.xp);
            s_s.xpToday    = (uint16_t)(s_s.xpToday + gain);
            s_s.xpThisHour = (uint16_t)(s_s.xpThisHour + gain);
            setXp(s_s.xp + gain);
        }
    }
    if (!gain) {
        if (capped) {
            s_bite = Bite::STUFFED;
            if (!s_stuffedSaid) { s_stuffedSaid = true; pushLine(Line::STUFFED); }
        }
    }
    if (firstEver) pushLine(Line::NEW_TASTE);
    s_dirty = true;
}

void starveOnce() {
    const uint8_t  L    = levelForXp(s_s.xp);
    uint32_t       loss = xpSpan(L) * STARVE_LOSS_PCT / 100u;
    if (!loss) loss = 1;
    uint32_t nx = s_s.xp > loss ? s_s.xp - loss : 0;
    if (levelForXp(nx) < L) {
        const uint32_t floorMin = (uint32_t)STARVE_LEVEL_FLOOR_HOURS * 60u;
        if (s_s.everDropped && (s_s.awakeMin - s_s.lastDropAwakeMin) < floorMin) {
            // He may not cross a second level boundary yet: hold him at the
            // bottom of the one he is in.
            nx = xpForLevel(L);
        } else {
            s_s.everDropped      = 1;
            s_s.lastDropAwakeMin = s_s.awakeMin;
        }
    }
    setXp(nx);
}

// One awake minute really went by. The only place hunger and starving move.
void awakeMinute() {
    s_s.awakeMin++;

    while (s_s.awakeMin - s_s.lastHungerAwakeMin >= HUNGER_DROP_EVERY_AWAKE_MIN) {
        s_s.lastHungerAwakeMin += HUNGER_DROP_EVERY_AWAKE_MIN;
        s_s.fullness = s_s.fullness > HUNGER_DROP ? (uint8_t)(s_s.fullness - HUNGER_DROP) : 0;
        s_dirty = true;
    }
    if (!s_s.fullness && !s_s.atZero) {
        s_s.atZero          = 1;
        s_s.zeroAtAwakeMin  = s_s.awakeMin;
        s_s.starveHoursPaid = 0;
        s_dirty = true;
    }

    const uint32_t hb = s_s.awakeMin / 60u;
    if (hb != s_s.hourBucket) { s_s.hourBucket = hb; s_s.xpThisHour = 0; s_dirty = true; }

    if (s_s.atZero) {
        const uint32_t since    = s_s.awakeMin - s_s.zeroAtAwakeMin;
        const uint32_t graceMin = (uint32_t)STARVE_GRACE_HOURS * 60u;
        if (since >= graceMin) {
            const uint32_t due = (since - graceMin) / 60u;
            while (s_s.starveHoursPaid < due) { s_s.starveHoursPaid++; starveOnce(); }
        }
    }

    // Without a clock the day rolls on awake minutes, so the roll has to be
    // checked as they go by rather than only when the clock says so.
    if (!Clock::trusted()) {
        const uint32_t d = currentDay();
        if (d != s_s.day) rollDay(d);
    }
}

void save(uint32_t now) {
    s_dirty   = false;
    s_savedMs = now;
    s_prefs.putBytes(KEY, &s_s, sizeof s_s);
}

void maybeLine(Line l) {
    if (s_lineLast[(uint8_t)l] && (s_nowMs - s_lineLast[(uint8_t)l]) < LINE_COOLDOWN_MS) return;
    pushLine(l);
}

void pushLine(Line l) {
    const uint8_t next = (uint8_t)((s_lineHead + 1) % 4);
    if (next == s_lineTail) return;          // four waiting is plenty
    s_lineQ[s_lineHead] = l;
    s_lineHead = next;
    s_lineLast[(uint8_t)l] = s_nowMs ? s_nowMs : 1;
}

}  // namespace

// ---------------------------------------------------------------------
// The arithmetic
// ---------------------------------------------------------------------

uint32_t xpForLevel(uint8_t level) {
    if (level <= LEVEL_MIN) return 0;        // level 1 is the floor: 0 XP
    if (level > LEVEL_MAX)  level = LEVEL_MAX;
    return LEVEL_XP_K * (uint32_t)level * (uint32_t)level;
}

uint8_t levelForXp(uint32_t xp) {
    uint8_t L = LEVEL_MIN;
    while (L < LEVEL_MAX && xp >= LEVEL_XP_K * (uint32_t)(L + 1) * (uint32_t)(L + 1)) L++;
    return L;
}

Stage stageForLevel(uint8_t level) {
    uint8_t s = 0;
    for (uint8_t i = 0; i < (uint8_t)Stage::COUNT; i++)
        if (level >= STAGE_LEVEL[i]) s = i;
    return (Stage)s;
}

uint16_t xpForCatch(Dex::Rarity rarity, uint16_t countTodayBefore,
                    bool firstEverOfType, bool regular) {
    uint32_t v = baseXp(rarity);
    if (firstEverOfType)      v += XP_FIRST_EVER_OF_TYPE;
    if (countTodayBefore == 0) v += XP_FIRST_OF_TYPE_TODAY;
    uint16_t num, den;
    drFraction((uint16_t)(countTodayBefore + 1), num, den);
    v = v * num / den;
    if (regular) v = v * REGULAR_NUM / REGULAR_DEN;
    return (uint16_t)v;
}

uint8_t foodForCatch(Dex::Rarity rarity, uint16_t countTodayBefore, bool regular) {
    uint32_t v = baseFood(rarity);
    uint16_t num, den;
    drFraction((uint16_t)(countTodayBefore + 1), num, den);
    v = v * num / den;
    if (regular) v = v * REGULAR_NUM / REGULAR_DEN;
    if (v < FOOD_MIN) v = FOOD_MIN;
    return (uint8_t)v;
}

// ---------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------

void begin() {
    memset(&s_s, 0, sizeof s_s);
    memset(s_seen, 0, sizeof s_seen);
    memset(s_lineLast, 0, sizeof s_lineLast);
    s_s.version  = VERSION;
    s_s.fullness = FULLNESS_START;
    s_prefs.begin(NS, false);
    Saved in;
    const bool loaded = s_prefs.getBytesLength(KEY) == sizeof in &&
                        s_prefs.getBytes(KEY, &in, sizeof in) == sizeof in &&
                        in.version == VERSION;
    if (loaded) s_s = in;
    s_salt  = freshSalt();
    s_began = true;
    // A board with nothing saved starts on today, not on day zero: day zero
    // is a day neither the clock nor the awake-minute fallback ever reports,
    // so the first awake minute would "roll" into day one and throw the
    // first stretch of feeding away with it.
    if (!loaded) s_s.day = currentDay();
    s_lineHead = s_lineTail = 0;
    s_stageHave   = false;
    s_stuffedSaid = false;
    s_bite        = Bite::NONE;
    s_savedMs     = 0;
    s_dirty       = false;
    // Picks up exactly where the saved state left off: no catching up for
    // time the board spent switched off (rule F).
    s_lastMs  = 0;
    s_accumMs = 0;
}

void migrate(const uint32_t* byType, uint8_t n, uint32_t lifetimeTotal,
             Dex::Rarity (*rarityOf)(DetectionType)) {
    if (!s_began || s_s.migrated || !byType || !rarityOf) return;
    s_s.migrated = 1;
    s_dirty      = true;

    // Seeded from the catches already on the board, at the rarity weights
    // and with no diminishing returns and no caps -- this is a one-off
    // credit for work already done, not a day's feeding.
    uint32_t seed = 0;
    for (uint8_t i = 0; i < n && i < TYPE_N; i++) {
        const DetectionType t = (DetectionType)i;
        if (isPoison(t) || isNoFood(t)) continue;
        seed += (uint32_t)byType[i] * baseXp(rarityOf(t));
    }

    // And then raised, if it needs to be, so the stage he already had under
    // the old catch-count rule survives the update. Nobody loses their look.
    Stage had = Stage::FLEDGLING;
    if      (lifetimeTotal >= 500) had = Stage::LEGEND;
    else if (lifetimeTotal >= 100) had = Stage::VETERAN;
    else if (lifetimeTotal >=  25) had = Stage::TRACKER;
    const uint32_t floorXp = xpForLevel(STAGE_LEVEL[(uint8_t)had]);
    if (seed < floorXp) seed = floorXp;

    const uint32_t ceiling = xpForLevel(LEVEL_MAX);
    s_s.xp = seed > ceiling ? ceiling : seed;
    // A fresh appetite starts the day here, whatever day that turns out to be.
    s_s.day = currentDay();
}

uint32_t salt() { return s_salt; }

uint32_t hashDevice(const uint8_t* mac) {
    // FNV-1a over the six bytes and the day's salt. Six multiplies: this
    // runs on the radio task, and it is the only work done there.
    uint32_t h = 2166136261u ^ s_salt;
    for (uint8_t i = 0; i < 6; i++) { h ^= mac[i]; h *= 16777619u; }
    return h ? h : 1u;
}

void note(DetectionType type, Dex::Rarity rarity, uint32_t deviceHash,
          bool firstEverOfType, bool regular) {
    if (!s_began) return;
    const uint8_t next = (uint8_t)((s_qHead + 1) % QUEUE_SLOTS);
    if (next == s_qTail) return;             // full: drop it, say nothing
    Rec& r  = s_q[s_qHead];
    r.hash   = deviceHash;
    r.type   = (uint8_t)type;
    r.rarity = (uint8_t)rarity;
    r.flags  = (uint8_t)((firstEverOfType ? F_FIRST_EVER : 0) | (regular ? F_REGULAR : 0));
    r.spare  = 0;
    s_qHead  = next;                         // published last
}

void tick(uint32_t now, bool awake) {
    if (!s_began) return;
    s_nowMs = now;
    const bool live = awake && !s_s.hibernate;

    // The clock's day, whenever it is trustworthy, whether he is awake or not.
    if (Clock::trusted()) {
        const uint32_t d = Clock::localDay();
        if (d && d != s_s.day) rollDay(d);
    }

    // Drain the ring either way, so nothing is left in it to be eaten later;
    // records that arrived while he was not listening are simply thrown out.
    while (s_qTail != s_qHead) {
        const Rec r = s_q[s_qTail];
        s_qTail = (uint8_t)((s_qTail + 1) % QUEUE_SLOTS);
        if (live) consume(r);
    }

    if (live) {
        if (!s_lastMs) s_lastMs = now;
        uint32_t dt = now - s_lastMs;
        s_lastMs = now;
        // One pass of loop() is never five seconds of listening. A longer
        // gap is a stall, an OTA or a screen that took its time, and
        // crediting it as awake time is exactly what rule F forbids.
        if (dt > 5000u) dt = 5000u;
        s_accumMs += dt;
        while (s_accumMs >= 60000u) { s_accumMs -= 60000u; awakeMinute(); }
    } else {
        // Time he was not listening is not time at all.
        s_lastMs  = now;
        s_accumMs = 0;
    }

    if      (s_s.hibernate)                   maybeLine(Line::HIBERNATING);
    else if (live && !s_s.fullness)           maybeLine(Line::STARVING);
    else if (live && s_s.fullness < HUNGRY_BELOW) maybeLine(Line::HUNGRY);

    if (s_dirty && (now - s_savedMs) >= SAVE_EVERY_MS) save(now);
}

void flush() { if (s_began && s_dirty) save(s_nowMs); }

// ---------------------------------------------------------------------
// What the screens read
// ---------------------------------------------------------------------

uint32_t xp()           { return s_s.xp; }
uint8_t  level()        { return levelForXp(s_s.xp); }
Stage    stage()        { return stageForLevel(level()); }
uint8_t  fullness()     { return s_s.fullness; }
uint16_t xpToday()      { return s_s.xpToday; }
uint32_t awakeMinutes() { return s_s.awakeMin; }
bool     starving()     { return s_s.fullness == 0; }
bool     hungry()       { return s_s.fullness < HUNGRY_BELOW; }

uint32_t xpIntoLevel() {
    // At the top there is nothing to be part-way through: he is all the way
    // along it. Without this the bar reads EMPTY at level 99, which is the
    // opposite of what it means.
    if (level() >= LEVEL_MAX) return xpSpanOfLevel();
    const uint32_t base = xpForLevel(level());
    return s_s.xp > base ? s_s.xp - base : 0;
}
uint32_t xpSpanOfLevel() {
    const uint32_t s = xpSpan(level());
    return s ? s : 1;                        // never divide by it
}
uint16_t typeCountToday(DetectionType t) {
    return (uint8_t)t < TYPE_N ? s_s.perType[(uint8_t)t] : 0;
}

bool hibernating() { return s_s.hibernate != 0; }
void setHibernating(bool on) {
    if (s_s.hibernate == (on ? 1 : 0)) return;
    s_s.hibernate = on ? 1 : 0;
    // Coming out of it must not hand him a backlog of hunger.
    s_lastMs  = s_nowMs;
    s_accumMs = 0;
    s_dirty   = true;
    if (on) pushLine(Line::HIBERNATING);
}

Line takeLine() {
    if (s_lineTail == s_lineHead) return Line::NONE;
    const Line l = s_lineQ[s_lineTail];
    s_lineTail = (uint8_t)((s_lineTail + 1) % 4);
    return l;
}

bool takeBite(Bite& b) {
    if (s_bite == Bite::NONE) return false;
    b = s_bite;
    s_bite = Bite::NONE;
    return true;
}

bool takeStageChange(Stage& to, bool& up) {
    if (!s_stageHave) return false;
    s_stageHave = false;
    to = s_stagePending;
    up = s_stageUp;
    return true;
}

void reset() {
    const uint8_t hib = s_s.hibernate;        // a switch, not a score
    memset(&s_s, 0, sizeof s_s);
    s_s.version   = VERSION;
    s_s.fullness  = FULLNESS_START;
    s_s.hibernate = hib;
    s_s.migrated  = 1;                        // nothing to seed from any more
    memset(s_seen, 0, sizeof s_seen);
    s_salt        = freshSalt();
    s_stageHave   = false;
    s_lineHead = s_lineTail = 0;
    s_accumMs  = 0;
    s_dirty    = true;
    if (s_began) save(s_nowMs);
}

// The host tests' only way to get a board that has never run this
// firmware. reset() cannot be it: RESET STATS marks the migration as DONE
// on purpose, so that wiping the stats can never be undone by a re-seed on
// the next boot. Nothing on the device calls this.
void devForget() {
    memset(&s_s, 0, sizeof s_s);
    s_s.version  = VERSION;
    s_s.fullness = FULLNESS_START;
    memset(s_seen, 0, sizeof s_seen);
    s_lineHead = s_lineTail = 0;
    s_stageHave = false;
    s_dirty     = false;
    if (s_began) s_prefs.remove(KEY);
    s_began = false;
}

void devFastForward(uint32_t minutes) {
    if (!s_began) return;
    for (uint32_t i = 0; i < minutes; i++) awakeMinute();
    s_dirty = true;
}

const char* stageName(Stage s) {
    switch (s) {
        case Stage::FLEDGLING: return "FLEDGLING";
        case Stage::TRACKER:   return "TRACKER";
        case Stage::VETERAN:   return "VETERAN";
        case Stage::LEGEND:    return "LEGEND";
        case Stage::MYTHIC:    return "MYTHIC";
        case Stage::ELDER:     return "ELDER";
        case Stage::APEX:      return "APEX";
        case Stage::ETERNAL:   return "ETERNAL";
        default:               return "FLEDGLING";
    }
}

const char* lineText(Line l) {
    // Three a piece, rotated rather than randomised: it costs one byte of
    // state and it cannot repeat itself twice running.
    const uint8_t k = s_lineRot++ % 3;
    switch (l) {
        case Line::HUNGRY:
            return k == 0 ? "I could eat. Find me a Flock."
                 : k == 1 ? "Peckish. Is that a doorbell I smell?"
                          : "Stomach's rumbling. Walk me somewhere interesting.";
        case Line::STARVING:
            return k == 0 ? "I am STARVING. Nothing out here but air."
                 : k == 1 ? "Running on empty. This is a quiet neighbourhood."
                          : "Feed me. I'm starting to forget things.";
        case Line::STUFFED:
            return k == 0 ? "I'm stuffed. Couldn't learn another thing today."
                 : k == 1 ? "Full. Happily, uselessly full."
                          : "That's me done. Save some for tomorrow.";
        case Line::POISONED:
            return k == 0 ? "Somebody's attacking the air! That is NOT food."
                 : k == 1 ? "Deauth! Do not eat the deauth."
                          : "That one bites back. Hiding now.";
        case Line::NEW_TASTE:
            return k == 0 ? "I have never tasted that before!"
                 : k == 1 ? "New one! Straight in the DEX."
                          : "Ooh. That's a first.";
        case Line::LEVEL_UP:
            return k == 0 ? "I levelled up! Did you see that?"
                 : k == 1 ? "Stronger. Furrier. Level up."
                          : "That's a level. I'm basically a professional.";
        case Line::LEVEL_DOWN:
            return k == 0 ? "I lost a level. I blame the quiet."
                 : k == 1 ? "Went backwards. Hunger does that."
                          : "Down a level. Let's not talk about it.";
        case Line::HIBERNATING:
            return k == 0 ? "Snoozing. Wake me when there's something to catch."
                 : k == 1 ? "Hibernating. No hunger, no homework."
                          : "Zzz. Call me when the drawer opens.";
        default:
            return "";
    }
}

}  // namespace Appetite
