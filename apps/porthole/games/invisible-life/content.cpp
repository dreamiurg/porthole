#include "content.h"

namespace invisible {
const char* const CITY_NAMES[CITY_COUNT] = {"Seattle", "Kirkland", "Bellevue", "Tacoma"};
const char* const BIN_NAMES[BIN_COUNT] = {"Compost", "Recycling", "Garbage"};

// art indexes follow tools/invisible_art.py ITEMS: can 0, jug 1, jar 2, cereal 3, carton 4, yogurt 5, news 6, banana 7, bone 8,
// pizza 9, napkin 10, leaves 11, apple 12, bag 13, chips 14, poop 15, foam 16, shred 17, foil 18, clamshell 19, fork 20.
// Bins in city order: Seattle, Kirkland, Bellevue, Tacoma.
#define SAME(text) {text, text, text, text}
#define ALL(bin) {bin, bin, bin, bin}
#define BUT_TACOMA(text, tacoma) {text, text, text, tacoma}
const Item ITEMS[] = {
    {"Soda can", 0, ALL(RECYCLE), SAME("A can can come back as a new can in about two months!")},
    {"Milk jug", 1, ALL(RECYCLE), SAME("Empty it and rinse it. Then it can become a new jug.")},
    {"Glass jar", 2, {RECYCLE, RECYCLE, RECYCLE, NOT_HERE}, SAME("Glass melts into new jars again and again, forever.")},
    {"Cereal box", 3, ALL(RECYCLE), SAME("Flatten it! Paper can be made into new paper about 7 times.")},
    {"Milk carton", 4, {RECYCLE, RECYCLE, RECYCLE, GARBAGE},
     BUT_TACOMA("Cartons go in recycling. Give it a quick rinse first.",
                "Tacoma can't recycle cartons: paper glued to plastic. Garbage!")},
    {"Yogurt cup", 5, ALL(RECYCLE), SAME("Scrape and rinse it. Clean plastic tubs get recycled.")},
    {"Newspaper", 6, ALL(RECYCLE), SAME("Old news becomes new paper, egg cartons and more.")},
    {"Banana peel", 7, ALL(COMPOST), SAME("Food scraps turn into soil that helps gardens grow.")},
    {"Chicken bone", 8, ALL(COMPOST), SAME("Bones are food too. The compost bin takes all food.")},
    {"Greasy pizza box", 9, {COMPOST, COMPOST, COMPOST, GARBAGE},
     BUT_TACOMA("Grease spoils recycling, but compost loves it!",
                "Tacoma's yard cart takes food, not pizza boxes. Garbage!")},
    {"Used napkin", 10, {COMPOST, COMPOST, COMPOST, GARBAGE},
     BUT_TACOMA("Dirty paper napkins go in compost, not recycling.",
                "Tacoma's yard cart takes no napkins. Garbage!")},
    {"Leaves", 11, ALL(COMPOST), SAME("Leaves and yard clippings make rich new soil.")},
    {"Apple core", 12, ALL(COMPOST), SAME("An apple core turns into compost in a few weeks.")},
    {"Plastic bag", 13, ALL(GARBAGE), SAME("Bags tangle the sorting machines. Stores take them back.")},
    {"Chip bag", 14, ALL(GARBAGE), SAME("Chip bags are layers glued together, so they can't be recycled.")},
    {"Dog poop bag", 15, ALL(GARBAGE), SAME("Pet poop goes in the garbage, tied up in a bag.")},
    {"Foam box", 16, ALL(GARBAGE), SAME("Foam crumbles into tiny bits that machines can't sort.")},
    {"Shredded paper", 17, {COMPOST, GARBAGE, GARBAGE, NOT_HERE},
     {"Strips are too small to recycle, so Seattle composts them!", "Strips are too small to recycle. Kirkland says: garbage.",
      "Strips are too small to recycle. Bellevue says: garbage.", "Never shown: Tacoma's carts take no shredded paper."}},
    {"Foil pie tray", 18, {RECYCLE, GARBAGE, RECYCLE, GARBAGE},
     {"Clean foil is metal. Seattle melts it into new foil!", "Same foil, different town, different bin! Kirkland can't take it.",
      "Clean foil is metal. Bellevue recycles it too!", "Tacoma's recycling can't take foil. Garbage!"}},
    {"Berry box", 19, {RECYCLE, GARBAGE, RECYCLE, GARBAGE},
     {"Clean plastic berry boxes are recycled in Seattle.", "Kirkland doesn't take plastic berry boxes. Garbage!",
      "Bellevue recycles clean plastic berry boxes.", "Tacoma doesn't take plastic berry boxes. Garbage!"}},
    {"Compostable fork", 20, {COMPOST, GARBAGE, GARBAGE, GARBAGE},
     {"Forks marked compostable can go in Seattle's compost.", "Kirkland asks for compostable forks in the garbage.",
      "Bellevue's compost takes no plastic, even compostable. Garbage!", "Tacoma's yard cart can't take compostable forks. Garbage!"}},
};
#undef SAME
#undef BUT_TACOMA
#undef ALL
const int ITEM_COUNT = sizeof ITEMS / sizeof ITEMS[0];
}  // namespace invisible
