// What the TRACKER column on the main screen is allowed to count.
//
// The rule is "tags NOT KNOWN to be with their owner" -- not "tags known to
// be AWAY from one". The difference is the whole test, because it is exactly
// the simplification somebody will reach for later:
//
//   owner state exists only for Find My (frame 0x02 / 0x19) and Find Hub
//   (frame 0x41). A Tile and a Samsung tag never report it at all, so an
//   inclusive `owner == OWNER_AWAY` test would silently drop both brands
//   out of the count and nobody would notice, because the number would
//   still look plausible.
//
// Written after this board read 118 trackers nearby in a flat with none: a
// leaked counter plus every Apple device being classified as a tag. The
// column now means something, so what it means needs pinning down.
#include "test_util.h"
#include "detection.h"
#include <Arduino.h>
#include <cstring>

static DetectionEngine eng;

static void seed(DetectionType type, uint8_t owner, uint8_t id) {
    Detection d;
    memset(&d, 0, sizeof d);
    const uint8_t mac[6] = { 0x02, 0x11, 0x22, 0x33, 0x44, id };
    memcpy(d.mac, mac, 6);
    d.type   = type;
    d.owner  = owner;
    d.rssi   = -60;
    d.active = true;
    d.firstSeen = d.lastSeen = millis();
    d.hits   = 1;
    eng.postBle(d);   // the shim appends; the public path the radios use
}

int main() {
    suite("A tag sitting with its owner is not a tracking problem");
    seed(DetectionType::AIRTAG, OWNER_WITH, 1);
    ck("it is still logged and still counted as a device",
       eng.countByType(DetectionType::AIRTAG) == 1);
    ck("but it does NOT reach the TRACKER column",
       eng.countSeparatedByType(DetectionType::AIRTAG) == 0);

    suite("A tag away from its owner is the one that matters");
    seed(DetectionType::AIRTAG, OWNER_AWAY, 2);
    ck("it reaches the column", eng.countSeparatedByType(DetectionType::AIRTAG) == 1);
    ck("and both are still in the log", eng.countByType(DetectionType::AIRTAG) == 2);

    suite("A tag nobody has set up still counts");
    // Out of the box or freshly reset: no owner to be with or apart from.
    // This is the one a person finds in their coat lining.
    seed(DetectionType::AIRTAG, OWNER_UNKNOWN, 3);
    ck("unpaired tag reaches the column",
       eng.countSeparatedByType(DetectionType::AIRTAG) == 2);

    suite("Brands that never report owner state must not vanish");
    // THE REGRESSION THIS FILE EXISTS FOR. Tile and the Samsung tags carry
    // no owner field, so an `== OWNER_AWAY` test would zero them both.
    seed(DetectionType::TILE,         OWNER_UNKNOWN, 4);
    seed(DetectionType::SAMSUNG_TAG,  OWNER_UNKNOWN, 5);
    ck("a Tile still counts",         eng.countSeparatedByType(DetectionType::TILE) == 1);
    ck("a Samsung tag still counts",  eng.countSeparatedByType(DetectionType::SAMSUNG_TAG) == 1);

    suite("Find Hub reports owner state, so it is honoured");
    seed(DetectionType::GOOGLE_TAG, OWNER_WITH, 6);
    ck("a Find Hub tag with its owner does not count",
       eng.countSeparatedByType(DetectionType::GOOGLE_TAG) == 0);
    seed(DetectionType::GOOGLE_TAG, OWNER_AWAY, 7);
    ck("a Find Hub tag away from its owner does",
       eng.countSeparatedByType(DetectionType::GOOGLE_TAG) == 1);

    suite("An out-of-range type cannot read off the end of the array");
    ck("COUNT itself answers zero",
       eng.countSeparatedByType(DetectionType::COUNT) == 0);

    return report();
}
