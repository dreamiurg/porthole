#include "content.h"

namespace invisible {
const char* const CITY_NAMES[CITY_COUNT] = {"Seattle", "Kirkland"};
const char* const BIN_NAMES[BIN_COUNT] = {"Compost", "Recycling", "Garbage"};

// art indexes follow tools/invisible_art.py ITEMS: can 0, jug 1, jar 2, cereal 3, carton 4, yogurt 5, news 6, banana 7, bone 8,
// pizza 9, napkin 10, leaves 11, apple 12, bag 13, chips 14, poop 15, foam 16, shred 17, foil 18, clamshell 19, fork 20.
#define SAME(text) {text, text}
const Item ITEMS[] = {
    {"Soda can", 0, {RECYCLE, RECYCLE}, SAME("A can can come back as a new can in about two months!")},
    {"Milk jug", 1, {RECYCLE, RECYCLE}, SAME("Empty it and rinse it. Then it can become a new jug.")},
    {"Glass jar", 2, {RECYCLE, RECYCLE}, SAME("Glass melts into new jars again and again, forever.")},
    {"Cereal box", 3, {RECYCLE, RECYCLE}, SAME("Flatten it! Paper can be made into new paper about 7 times.")},
    {"Milk carton", 4, {RECYCLE, RECYCLE}, SAME("Cartons go in recycling. Give it a quick rinse first.")},
    {"Yogurt cup", 5, {RECYCLE, RECYCLE}, SAME("Scrape and rinse it. Clean plastic tubs get recycled.")},
    {"Newspaper", 6, {RECYCLE, RECYCLE}, SAME("Old news becomes new paper, egg cartons and more.")},
    {"Banana peel", 7, {COMPOST, COMPOST}, SAME("Food scraps turn into soil that helps gardens grow.")},
    {"Chicken bone", 8, {COMPOST, COMPOST}, SAME("Bones are food too. The compost bin takes all food.")},
    {"Greasy pizza box", 9, {COMPOST, COMPOST}, SAME("Grease spoils recycling, but compost loves it!")},
    {"Used napkin", 10, {COMPOST, COMPOST}, SAME("Dirty paper napkins go in compost, not recycling.")},
    {"Leaves", 11, {COMPOST, COMPOST}, SAME("Leaves and yard clippings make rich new soil.")},
    {"Apple core", 12, {COMPOST, COMPOST}, SAME("An apple core turns into compost in a few weeks.")},
    {"Plastic bag", 13, {GARBAGE, GARBAGE}, SAME("Bags tangle the sorting machines. Stores take them back.")},
    {"Chip bag", 14, {GARBAGE, GARBAGE}, SAME("Chip bags are layers glued together, so they can't be recycled.")},
    {"Dog poop bag", 15, {GARBAGE, GARBAGE}, SAME("Pet poop goes in the garbage, tied up in a bag.")},
    {"Foam box", 16, {GARBAGE, GARBAGE}, SAME("Foam crumbles into tiny bits that machines can't sort.")},
    {"Shredded paper", 17, {COMPOST, GARBAGE},
     {"Strips are too small to recycle, so Seattle composts them!", "Strips are too small to recycle. Kirkland says: garbage."}},
    {"Foil pie tray", 18, {RECYCLE, GARBAGE},
     {"Clean foil is metal. Seattle melts it into new foil!", "Same foil, different town, different bin! Kirkland can't take it."}},
    {"Berry box", 19, {RECYCLE, GARBAGE},
     {"Clean plastic berry boxes are recycled in Seattle.", "Kirkland doesn't take plastic berry boxes. Garbage!"}},
    {"Compostable fork", 20, {COMPOST, GARBAGE},
     {"Forks marked compostable can go in Seattle's compost.", "Kirkland asks for compostable forks in the garbage."}},
};
#undef SAME
const int ITEM_COUNT = sizeof ITEMS / sizeof ITEMS[0];
}  // namespace invisible
