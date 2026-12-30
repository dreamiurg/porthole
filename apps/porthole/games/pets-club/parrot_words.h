// The parrot's language pack: every word, dog command and line the parrot says, with its English meaning. Another
// language is another pack of the same shape (content only). A word's place in WORDS is its index in the parrot's save
// (read by parrot.h's hits() and lastDay()), so the list is append-only: never reorder or remove a word.
//
// Ukrainian, standard: nouns in the nominative, commands in the form people say to a dog, and every
// line written whole by hand (nothing is built by grammar rules). The bubble draws them with the 8x8 font's Ukrainian
// glyphs (os/api/font8x8_uk.h), which has no U+02BC, so the apostrophe is ASCII. The word list was checked by a Ukrainian
// speaker before it shipped.
#pragma once
#include <stdint.h>

namespace parrot {
enum Theme : uint8_t { TH_ROOM = 0, TH_COMMAND, TH_FOOD, TH_ANIMAL, TH_COLOR, TH_NUMBER,
                       TH_CLOTHES, TH_BODY, TH_OUTSIDE, TH_THING, TH_GOING, TH_ANIMAL2, THEMES };

struct Word { const char* uk; const char* en; Theme theme; };
struct Line { const char* uk; const char* en; int8_t need[2]; };   // need: the words this kid must have learned, -1 none

constexpr uint8_t LANG_UK = 1;
constexpr int MAX_WORDS = 96;   // the save keeps this many words; a bigger pack needs a new save version

// Words: twelve themes of eight. The dog's commands are in the order of the tricks (content.h's TRICK_NAMES).
inline constexpr Word WORDS[] = {
  {"м'яч", "ball", TH_ROOM}, {"миска", "bowl", TH_ROOM}, {"вікно", "window", TH_ROOM}, {"двері", "door", TH_ROOM},
  {"лампа", "lamp", TH_ROOM}, {"килим", "rug", TH_ROOM}, {"полиця", "shelf", TH_ROOM}, {"собака", "dog", TH_ROOM},
  {"сидіти", "sit", TH_COMMAND}, {"дай лапу", "shake", TH_COMMAND}, {"голос", "speak", TH_COMMAND},
  {"крутись", "spin", TH_COMMAND}, {"перекинься", "roll over", TH_COMMAND}, {"бах", "play dead", TH_COMMAND},
  {"служи", "beg", TH_COMMAND}, {"танцюй", "dance", TH_COMMAND},
  {"кістка", "bone", TH_FOOD}, {"печиво", "cookie", TH_FOOD}, {"торт", "cake", TH_FOOD}, {"яблуко", "apple", TH_FOOD},
  {"морква", "carrot", TH_FOOD}, {"молоко", "milk", TH_FOOD}, {"сир", "cheese", TH_FOOD}, {"риба", "fish", TH_FOOD},
  {"кіт", "cat", TH_ANIMAL}, {"миша", "mouse", TH_ANIMAL}, {"жаба", "frog", TH_ANIMAL}, {"качка", "duck", TH_ANIMAL},
  {"папуга", "parrot", TH_ANIMAL}, {"бджола", "bee", TH_ANIMAL}, {"метелик", "butterfly", TH_ANIMAL},
  {"білка", "squirrel", TH_ANIMAL},
  {"червоний", "red", TH_COLOR}, {"синій", "blue", TH_COLOR}, {"жовтий", "yellow", TH_COLOR},
  {"зелений", "green", TH_COLOR}, {"білий", "white", TH_COLOR}, {"чорний", "black", TH_COLOR},
  {"рожевий", "pink", TH_COLOR}, {"помаранчевий", "orange", TH_COLOR},
  {"один", "one", TH_NUMBER}, {"два", "two", TH_NUMBER}, {"три", "three", TH_NUMBER}, {"чотири", "four", TH_NUMBER},
  {"п'ять", "five", TH_NUMBER}, {"шість", "six", TH_NUMBER}, {"сім", "seven", TH_NUMBER}, {"вісім", "eight", TH_NUMBER},
  {"шапка", "hat", TH_CLOTHES}, {"шарф", "scarf", TH_CLOTHES}, {"сорочка", "shirt", TH_CLOTHES},
  {"штани", "pants", TH_CLOTHES}, {"сукня", "dress", TH_CLOTHES}, {"шкарпетка", "sock", TH_CLOTHES},
  {"чобіт", "boot", TH_CLOTHES}, {"рукавичка", "mitten", TH_CLOTHES},
  {"голова", "head", TH_BODY}, {"око", "eye", TH_BODY}, {"вухо", "ear", TH_BODY}, {"ніс", "nose", TH_BODY},
  {"рот", "mouth", TH_BODY}, {"рука", "hand", TH_BODY}, {"нога", "leg", TH_BODY}, {"хвіст", "tail", TH_BODY},
  {"сонце", "sun", TH_OUTSIDE}, {"місяць", "moon", TH_OUTSIDE}, {"зірка", "star", TH_OUTSIDE},
  {"хмара", "cloud", TH_OUTSIDE}, {"дощ", "rain", TH_OUTSIDE}, {"сніг", "snow", TH_OUTSIDE},
  {"дерево", "tree", TH_OUTSIDE}, {"квітка", "flower", TH_OUTSIDE},
  {"книга", "book", TH_THING}, {"стіл", "table", TH_THING}, {"стілець", "chair", TH_THING},
  {"ліжко", "bed", TH_THING}, {"ключ", "key", TH_THING}, {"годинник", "clock", TH_THING},
  {"парасолька", "umbrella", TH_THING}, {"подарунок", "present", TH_THING},
  {"машина", "car", TH_GOING}, {"автобус", "bus", TH_GOING}, {"потяг", "train", TH_GOING},
  {"літак", "plane", TH_GOING}, {"човен", "boat", TH_GOING}, {"велосипед", "bike", TH_GOING},
  {"ракета", "rocket", TH_GOING}, {"трактор", "tractor", TH_GOING},
  {"корова", "cow", TH_ANIMAL2}, {"кінь", "horse", TH_ANIMAL2}, {"свиня", "pig", TH_ANIMAL2},
  {"курка", "hen", TH_ANIMAL2}, {"вівця", "sheep", TH_ANIMAL2}, {"кролик", "rabbit", TH_ANIMAL2},
  {"ведмідь", "bear", TH_ANIMAL2}, {"лисиця", "fox", TH_ANIMAL2},
};
constexpr int NUM_WORDS = (int)(sizeof WORDS / sizeof WORDS[0]);
static_assert(NUM_WORDS <= MAX_WORDS, "the parrot's save keeps MAX_WORDS words");
static_assert(MAX_WORDS <= 127, "word ids are int8_t here, in pickRound and in game.h");

// Word ids the game names things by.
enum : int8_t {
  W_BALL = 0, W_BOWL, W_WINDOW, W_DOOR, W_LAMP, W_RUG, W_SHELF, W_DOG, W_SIT,
  W_BONE = 16, W_COOKIE, W_CAKE, W_APPLE, W_CARROT, W_MILK, W_CHEESE, W_FISH,
  W_CAT, W_MOUSE, W_FROG, W_DUCK, W_PARROT, W_BEE, W_BUTTERFLY, W_SQUIRREL,
  W_RED, W_BLUE, W_YELLOW, W_GREEN, W_WHITE, W_BLACK, W_PINK, W_ORANGE,
  W_ONE, W_TWO, W_THREE, W_FOUR, W_FIVE, W_SIX, W_SEVEN, W_EIGHT,
  W_HAT, W_SCARF, W_SHIRT, W_PANTS, W_DRESS, W_SOCK, W_BOOT, W_MITTEN,
  W_HEAD, W_EYE, W_EAR, W_NOSE, W_MOUTH, W_HAND, W_LEG, W_TAIL,
  W_SUN, W_MOON, W_STAR, W_CLOUD, W_RAIN, W_SNOW, W_TREE, W_FLOWER,
  W_BOOK, W_TABLE, W_CHAIR, W_BED, W_KEY, W_CLOCK, W_UMBRELLA, W_PRESENT,
  W_CAR, W_BUS, W_TRAIN, W_PLANE, W_BOAT, W_BIKE, W_ROCKET, W_TRACTOR,
  W_COW, W_HORSE, W_PIG, W_HEN, W_SHEEP, W_RABBIT, W_BEAR, W_FOX,
};
static_assert(W_FOX == NUM_WORDS - 1, "word ids follow WORDS");
inline constexpr int commandWord(int trick) { return W_SIT + trick; }   // the Ukrainian command for trick 0..7

// Lines the parrot says. The first ones need no word (greetings and thanks); the rest only once this kid has learned
// every word in `need`. Lines are said whole, never built: "Жовта качка!" is written out, not made from жовтий + качка.
enum : int { L_HELLO = 0, L_MORNING, L_THANKS, L_YUM, L_NIGHT, FREE_LINES };
inline constexpr Line LINES[] = {
  {"Привіт!", "Hello!", {-1, -1}}, {"Добрий ранок!", "Good morning!", {-1, -1}}, {"Дякую!", "Thank you!", {-1, -1}},
  {"Смачно!", "Yummy!", {-1, -1}}, {"Добраніч!", "Good night!", {-1, -1}},
  {"Червоний м'яч!", "A red ball!", {W_RED, W_BALL}}, {"Жовта качка!", "A yellow duck!", {W_YELLOW, W_DUCK}},
  {"Зелена жаба!", "A green frog!", {W_GREEN, W_FROG}}, {"Біла миша!", "A white mouse!", {W_WHITE, W_MOUSE}},
  {"Чорний кіт!", "A black cat!", {W_BLACK, W_CAT}}, {"Рожевий торт!", "A pink cake!", {W_PINK, W_CAKE}},
  {"Два коти!", "Two cats!", {W_TWO, W_CAT}}, {"Три риби!", "Three fish!", {W_THREE, W_FISH}},
  {"Чотири яблука!", "Four apples!", {W_FOUR, W_APPLE}}, {"П'ять бджіл!", "Five bees!", {W_FIVE, W_BEE}},
  {"Кіт і миша!", "A cat and a mouse!", {W_CAT, W_MOUSE}}, {"Сир і молоко!", "Cheese and milk!", {W_CHEESE, W_MILK}},
  {"Синя риба!", "A blue fish!", {W_BLUE, W_FISH}}, {"Зелене яблуко!", "A green apple!", {W_GREEN, W_APPLE}},
  {"Собака і кіт!", "A dog and a cat!", {W_DOG, W_CAT}}, {"Печиво і молоко!", "Cookies and milk!", {W_COOKIE, W_MILK}},
  {"Жовте сонце!", "A yellow sun!", {W_YELLOW, W_SUN}}, {"Білий сніг!", "White snow!", {W_WHITE, W_SNOW}},
  {"Червона шапка!", "A red hat!", {W_RED, W_HAT}}, {"Синя машина!", "A blue car!", {W_BLUE, W_CAR}},
  {"Зелене дерево!", "A green tree!", {W_GREEN, W_TREE}}, {"Рожева квітка!", "A pink flower!", {W_PINK, W_FLOWER}},
  {"Два вуха!", "Two ears!", {W_TWO, W_EAR}}, {"Три зірки!", "Three stars!", {W_THREE, W_STAR}},
  {"Чотири ноги!", "Four legs!", {W_FOUR, W_LEG}}, {"Сонце і хмара!", "The sun and a cloud!", {W_SUN, W_CLOUD}},
  {"Лисиця і кролик!", "A fox and a rabbit!", {W_FOX, W_RABBIT}},
};
constexpr int NUM_LINES = (int)(sizeof LINES / sizeof LINES[0]);
static_assert(NUM_LINES <= 32, "the save keeps a bit per line (Save::seeded)");
}  // namespace parrot
