// What the AirTag classifier actually says yes to.
//
// Written after a board in a dense flat reported 118 trackers nearby and a
// 110-second capture off that board found 431 tag sightings, 41 distinct
// addresses, every one of them the SHORT Find My frame and not one the
// separated frame. That is the shape of a classifier answering a different
// question than the one the screen is asking.
//
// A BLE advert is a run of AD structures: [len][type][data...]. Apple's
// manufacturer data is [len][0xFF][4C][00][Continuity messages...], and
// each Continuity message is itself [type][len][body...]. The types seen
// in the wild (furiousMAC/continuity):
//   0x05 AirDrop      0x07 Proximity Pairing   0x09 AirPlay target
//   0x0C Handoff      0x0F Nearby Action       0x10 Nearby Info
//   0x12 Find My
// Only 0x12 is Find My, and only 0x12 means "this is a tracker".
#include "signatures.h"
#include "test_util.h"
#include <cstring>
#include <cstdio>

// A full-length (31-byte) Apple manufacturer advert carrying one Continuity
// message of the given type, padded out the way a real one is.
static uint8_t g_buf[31];
static const uint8_t* appleAdvert(uint8_t continuityType, uint8_t bodyLen) {
    memset(g_buf, 0, sizeof g_buf);
    g_buf[0] = 0x1E;            // length 30: the whole rest of the advert
    g_buf[1] = 0xFF;            // manufacturer specific data
    g_buf[2] = 0x4C;            // Apple, little endian
    g_buf[3] = 0x00;
    g_buf[4] = continuityType;
    g_buf[5] = bodyLen;
    for (uint8_t i = 6; i < 31; i++) g_buf[i] = (uint8_t)(0xA0 + i);   // body
    return g_buf;
}

int main() {
    suite("A separated AirTag is still caught (the case that matters)");
    {
        // 4C 00 12 19 <status> <22 bytes of rotating key>: the offline
        // finding advert a tag sends once it is away from its owner. This
        // is the only advert that means somebody may be being followed.
        const uint8_t* p = appleAdvert(0x12, 0x19);
        ck("separated tag (Find My, 0x19) reads as a tag", isAirTagPayload(p, 31));
        uint8_t st = 0;
        ck("and its frame reads as 0x19", airTagFrame(p, 31, &st) == 0x19);
    }

    suite("An unpaired AirTag is still caught");
    {
        // 4C 00 07 19 xx 00 55 -- Proximity Pairing, model 00 55.
        uint8_t p[16] = { 0x0F, 0xFF, 0x4C, 0x00, 0x07, 0x19, 0x05, 0x00, 0x55,
                          0x10, 0x00, 0x00, 0x01, 0x17, 0x17, 0x00 };
        ck("out-of-the-box tag reads as a tag", isAirTagPayload(p, 16));
    }

    suite("AirPods are not a tracker");
    {
        // The same Proximity Pairing block, a headphone model instead.
        uint8_t p[16] = { 0x0F, 0xFF, 0x4C, 0x00, 0x07, 0x19, 0x01, 0x0E, 0x20,
                          0x10, 0x00, 0x00, 0x01, 0x17, 0x17, 0x00 };
        ck("AirPods (model 0E 20) are NOT a tag", !isAirTagPayload(p, 16));
    }

    suite("A plain Apple device is not a tracker");
    {
        // These are the adverts an iPhone, iPad, Mac or Watch sends all day.
        // None of them is Find My. None of them should read as a tag.
        struct { uint8_t type; const char* name; } kinds[] = {
            { 0x05, "AirDrop (0x05)"        },
            { 0x09, "AirPlay target (0x09)" },
            { 0x0C, "Handoff (0x0C)"        },
            { 0x0F, "Nearby Action (0x0F)"  },
            { 0x10, "Nearby Info (0x10)"    },
        };
        for (auto& k : kinds) {
            char msg[80];
            snprintf(msg, sizeof msg, "%s is NOT a tag", k.name);
            ck(msg, !isAirTagPayload(appleAdvert(k.type, 0x19), 31));
        }
    }

    suite("The short Find My frame: who is it, really");
    {
        // 4C 00 12 02 -- Find My, body length 2. Sent while the owner is
        // close by. Every Apple device on the Find My network sends this,
        // not only tags, which is why 41 of them answered in two minutes.
        uint8_t p[10] = { 0x06, 0xFF, 0x4C, 0x00, 0x12, 0x02, 0x00, 0x00, 0x00, 0x00 };
        ck("short frame reads as a tag today", isAirTagPayload(p, 10));
        uint8_t st = 0;
        ck("and its frame reads as 0x02", airTagFrame(p, 10, &st) == 0x02);
    }

    return report();
}
