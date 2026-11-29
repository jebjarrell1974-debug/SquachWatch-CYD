# The appetite

Squachy got hungry.

Before this, he grew by counting: 25 catches made him a TRACKER, 100 a
VETERAN, 500 a LEGEND, and that was the end of it. The count only ever went
up, so he only ever went up, and after 500 nothing more happened.

Now there are two numbers instead of one.

**The catch count has not changed.** It still counts every catch forever, it
still never goes down, and it still decides the outfits, C1iPPY, the
milestone quips, the stat lines and the DEX. **Nothing you have already
earned can ever be taken away** — that is the whole reason it was left alone.

**XP is new.** XP buys levels, levels pick his growth stage, and his growth
stage is his coat and his aura. XP can go *down*, if you let him starve. So
his look can go backwards. Nothing else can.

---

## What feeds him

He eats catches. Only catches — nothing in the appetite transmits, connects
to, probes or rings anything, and nothing was added to how the board
listens. It eats what the radios already heard.

How much a catch is worth depends on how rare the DEX says that type is:

| | XP | fullness |
|---|---|---|
| COMMON (an AirTag, a Tile, a doorbell) | 4 | 3 |
| UNCOMMON (a Flock, a drone, a listener) | 12 | 8 |
| RARE (an Axon, a skimmer, a Raven) | 30 | 20 |

On top of that:

* **The very first of a type, ever: +40 XP.** He says *"I have never tasted
  that before!"* once, and only once, for each type on the board.
* **The first of a type today: +8 XP.** Variety is worth something.

Some things are not food:

* **DEAUTH and EVIL TWIN give nothing at all** and frighten him. Those are
  somebody attacking the air around you, not a meal.
* **MY ALERTS give nothing**, so you cannot farm him off your own gear.
* **UNKNOWN gives nothing**, because it is not a kind of thing.
* **LISTENER is ordinary food.** It is an UNCOMMON catch in the DEX and its
  kind is LISTENER, not ATTACK, so a smart speaker feeds him normally.
* **HACKER is ordinary food too**, at the RARE rate, because pentest
  hardware sitting in a room is not an attack in progress. If you disagree,
  set `POISON_HACKER` to 1 and it becomes poison like the other two.

---

## Why he cannot be force-fed

Four separate brakes, so standing in a target-rich room cannot rocket him
from nothing to level 50 in an afternoon.

**1. Diminishing returns, per type per day.** The more of one thing he eats
today, the less each one is worth:

| catches of that type today | XP |
|---|---|
| 1st – 5th | full |
| 6th – 15th | half |
| 16th – 40th | a quarter |
| 41st onward | nothing |

The catch is still counted everywhere else — the log, the DEX, the bingo
card, the lifetime total. It just stops being food.

**2. One meal per device per day.** The same doorbell cannot feed him twenty
times. He keeps a table of 512 slots and remembers what has already fed him
today.

**3. The regulars eat cheap.** A device he has seen on three different days
is furniture — your own telly, the Ring across the road, the car in the next
space. It still feeds him, at **a quarter**.

**4. Two hard caps.** **100 XP per awake hour** and **500 XP per day.** Food
that arrives past a cap *still fills his belly* — he gets stuffed and happy
and says so once — but earns him nothing. The cap is on learning, not on
eating.

---

## Levels, and the eight stages

The XP needed to have reached level *L* is **10 × L × L**. Level 1 sits at
0 XP. The top is **level 99, at 98,010 XP**. There is no ceiling problem:
the levels get further apart as they go, instead of running out.

| stage | from level | total XP | aura |
|---|---|---|---|
| FLEDGLING | 1 | 0 | |
| TRACKER | 4 | 160 | |
| VETERAN | 8 | 640 | |
| **LEGEND** | 18 | 3,240 | lit |
| MYTHIC | 30 | 9,000 | lit, rose |
| ELDER | 45 | 20,250 | lit, violet |
| APEX | 65 | 42,250 | lit, jade |
| ETERNAL | 99 | 98,010 | lit, white hot |

The first four keep exactly the looks they already had. Each one past LEGEND
gets its own fur tint and tints the same fire a different colour — no new
art, so none of this costs the board any real flash.

With the 500-a-day cap, **the fastest possible LEGEND is about a week**,
level 50 is about 50 days, and level 99 is about 200 days. Those are
*fastest possible*; a quiet street is slower.

**OVER 9000 is still earned the same way** — tap his shades while the aura is
lit. And once it is earned it is yours forever: it lives in its own saved
flag, and dropping back below LEGEND does not take it off you.

---

## Hunger

He has a belly, 0 to 100, which starts at 70 on a brand new board.

* He loses **1 point every 6 awake minutes** — full to empty in about ten
  awake hours.
* Below **35** he mentions being hungry.
* At **0** he is STARVING and says so.
* Nothing happens for the first **2 awake hours** at 0. That is the grace.
* After the grace, **every awake hour costs him 8% of the XP span of the
  level he is on**.
* **He can only ever lose one level per 24 awake hours**, however long the
  quiet goes on.
* **He can never drop below level 1.**
* **Eating anything at all stops the loss immediately** — not at the next
  hour, right then.

### He does not starve while he is off

Every "when" in the appetite is an **awake minute**, and an awake minute is
counted only while the radios are actually listening. Not while the board is
switched off. Not while it is in deep sleep. Not while the radios are
resting on the watch's duty cycle. Not during an update. Not in CHARGE MODE.

And a board coming back on **does not catch up**. It picks up exactly where
the saved state left off. Leave it in a drawer for a month and he is as
hungry as he was when you put him down, not starving.

### HIBERNATE

**Settings → HIBERNATE.** Pauses hunger, starving *and* XP together, for a
board sitting on a charger with nothing to watch. He says something sleepy
while it is on. It is one switch for all three on purpose: a pet that cannot
starve but can still level would be a pet you would leave switched on in a
cupboard.

---

## THE FOOD BOWL

**Settings → FOOD BOWL.** His level and stage name, the XP bar to the next
level, how full he is, his XP today against the daily cap, and today's diet
as the types he actually ate. Tap anywhere to go back.

He has new things to say: hungry, starving, stuffed, poisoned, *"I have
never tasted that before"*, levelled up, levelled down, and hibernating. A
new stage gets the same celebration card an outfit gets — and so does a
stage *lost*, which is the one card on this board that is a condolence.

---

## Your board, on the update

A board that already has catches on it does not wake up a fledgling. On the
first boot of this firmware, once and only once, XP is seeded from the
per-type counts already in flash at the rarity weights above — no
diminishing returns, no caps, a straight credit for work already done.

Then, if that lands him *below* the stage he already had under the old
catch-count rule, he is raised to that stage's level. **Nobody loses their
look on an update.** If the seeding lands him *above* it, he keeps the
higher number.

---

## Testing it without waiting ten hours

On the serial console:

```
HUNGER            prints his level, stage, XP, fullness and awake minutes
HUNGER 420        pretends 420 awake minutes went by (empties a full belly)
HUNGER 600        ...empty, through the grace, and into the first loss
```

It only ever advances the appetite's own clock. It cannot hand him XP, and
it does nothing while he is hibernating.

The arithmetic also has host tests, which need no board at all:

```
cd test && make run-appetite_test
```

---

## Every number you can change

All of them live in **`include/appetite_config.h`**, one named constant per
line with a comment, and the logic in `src/appetite.cpp` never hard-codes a
value that belongs there. Change a number, rebuild, done.

### What a catch is worth
| name | default | what it does |
|---|---|---|
| `XP_COMMON` | 4 | XP for a COMMON catch |
| `XP_UNCOMMON` | 12 | XP for an UNCOMMON catch |
| `XP_RARE` | 30 | XP for a RARE catch |
| `XP_FIRST_EVER_OF_TYPE` | 40 | bonus for the very first of a type, ever |
| `XP_FIRST_OF_TYPE_TODAY` | 8 | bonus for the first of a type today |
| `FOOD_COMMON` | 3 | fullness from a COMMON catch |
| `FOOD_UNCOMMON` | 8 | fullness from an UNCOMMON catch |
| `FOOD_RARE` | 20 | fullness from a RARE catch |
| `FOOD_MIN` | 1 | any catch that feeds him at all feeds him at least this |

### The brakes
| name | default | what it does |
|---|---|---|
| `DR_FULL_UPTO` | 5 | catches of a type today that pay full XP |
| `DR_HALF_UPTO` | 15 | ...and up to here, half |
| `DR_QUARTER_UPTO` | 40 | ...and up to here, a quarter. Past it, nothing |
| `REGULAR_DAYS` | 3 | days seen before a device counts as a regular |
| `REGULAR_NUM` / `REGULAR_DEN` | 1 / 4 | what a regular pays: a quarter |
| `SEEN_SLOTS` | 512 | the daily per-device table. 4 bytes a slot, so 2 KB |
| `XP_CAP_PER_AWAKE_HOUR` | 100 | most XP he can earn in one awake hour |
| `XP_CAP_PER_DAY` | 500 | most XP he can earn in one day |

### Levels and stages
| name | default | what it does |
|---|---|---|
| `LEVEL_XP_K` | 10 | the curve: XP to reach level L is K × L × L |
| `LEVEL_MIN` | 1 | the floor. He can never go below it |
| `LEVEL_MAX` | 99 | the top |
| `STAGE_LEVEL[8]` | 1, 4, 8, 18, 30, 45, 65, 99 | the level each stage starts at |
| `STAGE_AURA_FROM` | 3 | the stage index the aura lights at (LEGEND) |

### Hunger
| name | default | what it does |
|---|---|---|
| `FULLNESS_MAX` | 100 | a full belly |
| `FULLNESS_START` | 70 | where a brand new board starts |
| `HUNGER_DROP_EVERY_AWAKE_MIN` | 6 | awake minutes between losing a point |
| `HUNGER_DROP` | 1 | how many points he loses each time |
| `HUNGRY_BELOW` | 35 | below this he says he is hungry |
| `STARVE_GRACE_HOURS` | 2 | awake hours at 0 before anything is lost |
| `STARVE_LOSS_PCT` | 8 | % of the current level's XP span, per awake hour |
| `STARVE_LEVEL_FLOOR_HOURS` | 24 | awake hours between one lost level and the next |

### Housekeeping
| name | default | what it does |
|---|---|---|
| `FALLBACK_DAY_AWAKE_MIN` | 1440 | with no clock, the day rolls every this many awake minutes |
| `POISON_HACKER` | 0 | set to 1 to treat HACKER as poison like DEAUTH |
| `QUEUE_SLOTS` | 32 | catches that can be waiting at once. 8 bytes a slot |
| `SAVE_EVERY_MS` | 300000 | how often the state reaches flash: five minutes |
| `LINE_COOLDOWN_MS` | 180000 | how long between two of the same kind of line |

---

## What it costs the board

Measured on `[env:cyd]`, against the same tree without any of this:

| | before | after | added |
|---|---|---|---|
| RAM | 101,704 | 104,208 | **+2,504 bytes** |
| Flash | 1,870,357 | 1,879,353 | **+8,996 bytes** |

Most of the RAM is the 2 KB daily per-device table; the rest is the catch
queue and the saved state. The target was about 3 KB for the whole module.

Flash on this board is tight. The 2.8" CYD build sits at **95.6%** after
this. What that leaves is **84.7 KB of headroom in each of the two 1.875 MB
app slots** in `partitions_ota.csv`, so over-the-air updates still fit — but
if you add to the appetite, watch the `Flash:` line PlatformIO prints at the
end of a build, because that is the budget you are spending, not RAM.

The NVS partition is 20 KB and already shared by about a dozen namespaces.
The appetite's own blob is 83 bytes, written at most once every five
minutes, which works out at roughly one erase per page every ten hours —
about 120 years against the flash's 100,000-cycle rating, and a fifth of
the pressure `saveLifetime()` already puts on it by writing once a minute.

---

## How it stays out of the way of detection

**Nothing in the appetite is allowed to slow down a catch.** `pushLog()` runs
on the Bluetooth host task, and the WiFi path runs from the radio task, so
what happens there is: read one array entry, hash six bytes, write eight
bytes into a ring buffer, return. No sums, no decisions, no flash, no
allocation.

Everything else — all the arithmetic, the hunger clock, the day roll, the
starving, the flash writes and every pixel — happens in `tick()`, from
`loop()`. This is the same split `Dex` and `Regulars` already use, and for
the same reason: a flash write stalls both cores for a millisecond and
longer when a page has to be erased, and the task that receives adverts must
never be the one doing it.

State reaches flash **at most once every five minutes**, plus once more
before an OTA restart — the rule `DetectionEngine::saveLifetime()` sets for
every counter on this board.

## It does not remember your devices

The once-per-device-per-day rule has to recognise a device it already fed on
today. It does that **without keeping anything that identifies one**:

* No MAC address, SSID, name or device ID is stored, anywhere, ever.
* Addresses are hashed to 32 bits with a **salt**, and the hash is all that
  is kept.
* The table is **RAM only**. None of it is written to flash.
* **The salt is thrown away and redrawn at every day roll**, which retires
  the entire table with it.

A 32-bit salted hash cannot be turned back into an address, and after the
day turns there is no longer a salt that would match it to one anyway.

## On the air

The growth stage (0–7) rides in the three bits of the SquachMesh appearance
word that were spare, so a visiting Squachy turns up in his own coat. The
aura bit is set from LEGEND up, as before. **The payload is exactly the
length it has always been**, and a board running older firmware ignores
spare bits — so it draws a visitor the way it always did rather than
misreading anything.

---

## Credit, and the licence

The design borrows from two projects that did a version of this first.
**No code was copied from either**; the ideas are credited in the file
headers of `src/appetite.cpp` and `include/appetite.h`.

* **TamaFi v2** by CiferTech (MIT) — a virtual pet fed by what the radios
  hear. Worth saying plainly: TamaFi has an "aggressive mode" that transmits
  deauth bursts at nearby networks. **None of that is here and none of it is
  wanted.** This firmware receives; it does not transmit at anything.
* **Pwnagotchi's `age` and `exp` plugins** (GPL-3.0) — XP from captures, a
  quadratic level curve, and named ranks you climb.

SquachWatch-CYD is **GPL-3.0**, and everything added here is GPL-3.0 with
it.

**If you hand out boards flashed with this, you owe the people you hand them
to the source code.** That is not optional and it is not a formality — it is
the deal the GPL makes, and it is the same deal that let this fork exist in
the first place. In practice: give them the URL of the repository you built
from (including this branch), or hand over the source alongside the board.
If you changed anything, they are entitled to *your* changed source, not
just upstream's.
