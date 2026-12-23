#include "art.h"
#include <array>

namespace dawn::art {
constexpr auto rgb = rgb888_to_565;
const uint16_t palette[32] = {
  rgb(0x241930), rgb(0xfff1e8), rgb(0xffa300), rgb(0xb5213b),  // #WGR
  rgb(0x1263b9), rgb(0xbadd62), rgb(0xffed5a), rgb(0x124552),  // BgYd
  rgb(0x126354), rgb(0x23875c), rgb(0x58b650), rgb(0x90d449),  // fmla
  rgb(0xdef176), rgb(0x769c42), rgb(0x492c3f), rgb(0x784344),  // Lstb
  rgb(0xb6613c), rgb(0xe89652), rgb(0xf6d481), rgb(0xdca261),  // chPp
  rgb(0x56516a), rgb(0x93828a), rgb(0xc4ab9a), rgb(0xd54c24),  // uvVo
  rgb(0xff8235), rgb(0xf53548), rgb(0x473752), rgb(0x745067),  // Orjk
  rgb(0xf48585), rgb(0xffb591), rgb(0x52ccff), rgb(0xbbeeff),  // nNIw
};

namespace {
constexpr Tile<20, 18> fox(
  "......#.......#....."
  ".....#O#.....#O#...."
  ".....#WO#...#WO#...."
  ".....#WWO###OWO#...."
  ".....#WOhhOOOOOo#..."
  ".....#OOO#OOOO#O#..."
  "....#OOOo#OOOO#o#..."
  "....#ooOWWWWWWWW#..."
  ".....#oWWWWWW##WW#.."
  "..##..##WWWWWWWW#..."
  ".#WW#.tRR#######.##."
  ".#WWW##rrrrrrrR##WW#"
  ".#WOOO#RRRrrRR#ooWW#"
  "..#OOo#bb#RRWWO##t#."
  "..#oo#chhc#WWWO#...."
  "...##tcYcb#WWo#....."
  ".....##bb##ooob#...."
  "......####.####.....");

constexpr Tile<20, 18> mole(
  "........####........"
  "......##YYYY##......"
  ".....#GwIB#YYYG#...."
  "....#wWWIB#GGGG#...."
  "...##GwIB#GGGGGc#..."
  "..#YYGGGGGGGGGGGh#.."
  "...###bbbbbb######.."
  "....#kkkkk#kkkjj#..."
  "...#nNNNkk#kkjj#...."
  "..#nNnNnNNNkkjj#...."
  "..#nNNNNNN#kjj######"
  "...##NNN##jj##BIIII#"
  "..####wIIIIIBB#BBB#."
  "..#WWkj#BBBBB#kj##.."
  "..#Wkj#kkkkkk#kk#..."
  "...###kkkkjjj#WW#..."
  ".....#kjjjjjj#WW#..."
  "......##tt#####.....");

constexpr Tile<20, 16> fawn(
  "....G....G.........."
  "..G.G...GG.G........"
  "..YGY..GYGG........."
  "...hG..Gh..ttt......"
  "ttttccttcttPPb......"
  "tPWtPPPPttPpbt......"
  ".thPPPPPPppbt......."
  "..thPPPPPpt..ttt...."
  "..tPPPPPPptttPPPt.t."
  ".tWPtttPptPPPPWPhtht"
  ".#WPPPPpthhWPPPPhtpt"
  ".bWPppptPPcPWhPhhct."
  "..tttttPWhcPhhhcct.."
  ".....tPWpbcPccbbbt.."
  "....tPPpttppbbttt..."
  "....tttt..tttt......");

constexpr Tile<22, 23> stag(
  "....G......G.........."
  "..G.G.....GG..G......."
  "..YGY...GYG.GGG......."
  "...hG...GGGGh........."
  ".tttcbttcttttt........"
  ".tPPtPPPPhPPPt........"
  "..thPPPPPPppt........."
  "...tWWPPPPpt.........."
  "..tPWW#PPPhbt........."
  ".ttPW##PPPhbt.....tt.."
  ".#WPPPPPtPpbttttttWPt."
  ".tWWPPPtWPPhPPPWhPhpt."
  "..ttttttWPPhWPPPPPht.."
  ".......tWPPPPPWhWhht.."
  ".......tWPPPhhhhhhct.."
  ".......tWWPPpPpphcct.."
  ".......tPhcttttchcbbt."
  ".......tPhbt...tcbtht."
  ".......tPhct...tcb.ht."
  ".......tPbt....tb..ht."
  ".......tPt.....tb..pt."
  ".......tPt.....tt..tt."
  ".......ttt............");

constexpr Tile<15, 14> firefly(
  "....#.....#...."
  ".....#####....."
  "....#jWWjj#...."
  ".####W#WW######"
  "#WWw#jWWjj#wWW#"
  "#wwwI#####Iwww#"
  ".#wI#GYYYG#Iw#."
  "..##GYWWWYG##.."
  "...#YWWWWYY#..."
  "...#YWWYYYG#..."
  "..G.#GYYYG#.G.."
  ".....#GGG#....."
  "..Y...###...Y.."
  ".......Y.......");

constexpr Tile<14, 14> honey(
  "...########..."
  "..#PPPPPPPP#.."
  "..#cchhhccc#.."
  ".#rrWrrWrrR#.."
  ".#WWrWWrWWrR#."
  "..#R##RR##R#.."
  ".#GGGGGGGGGo#."
  "#GWYYWWYYYGGo#"
  "#GYWYPWWPYGGo#"
  "#GYWWWWWWYGoo#"
  "#GGYWPPWYGooO#"
  ".#GGYYYYGGoO#."
  "..#oooooooo#.."
  "...########...");

constexpr Tile<14, 14> acorn(
  "...........###"
  "......##.##Ll#"
  "......#c#Lal#."
  "....###b#mf#.."
  "..##chchbb##.."
  ".#hhbhbbccbb#."
  "#hchcbbccbbbt#"
  "#bbbbbbbbbbbt#"
  ".##POOOOhho##."
  "..#POOhhhoc#.."
  "..#Ohhhhooc#.."
  "...#hhhooc#..."
  "....##cc##...."
  "......##......");

constexpr Tile<14, 14> gem(
  "......##......"
  ".....#Wv#....."
  "....#WWVv#...."
  "...#WwWVNv#..."
  "..#WWVWWNnv#.."
  ".#wVVvVnkvvk#."
  "#VVvvVnkkvkkj#"
  "#vWWVvkkvkkjj#"
  ".#VVvkkvkkjj#."
  "..#vkkvkkjj#.."
  "...#vkvkjj#..."
  "....#vkjj#...."
  ".....#jj#....."
  "......##......");

constexpr Tile<14, 14> cap(
  "....######...."
  "...#WNNNnn#..."
  "..#NNWWnnWW#.."
  ".#NWnWWnnWWn#."
  ".#WWNnnnnnnR#."
  "#nWWnnnWWnnRR#"
  "#nnnnnWWnnnRR#"
  "#RRRnnnnnRRRR#"
  ".###RRRRRR###."
  "....#pppp#...."
  "....#WWWP#...."
  "...#WWWWPp#..."
  "...#PPPPpp#..."
  "....######....");

constexpr Tile<14, 14> quill(
  ".........####."
  ".......##WWw#."
  "......#WWWWI#."
  ".....#WWWwII#."
  "....#WWWwIBB#."
  "...#wWWwI##..."
  "...#WWwIII#..."
  "..#WWwIIBB#..."
  "..#WwIIB##...."
  "..#wIB##......"
  ".#GG##........"
  ".#G#.........."
  "#G#..........."
  "##............");

constexpr Tile<15, 13> fish(
  "......###......"
  ".....#wIB#....."
  "...##IIIIB#..##"
  "..#wWwIIBBB##w#"
  ".#wWWwwIIBBBwI#"
  "#wW#WwIIwIBBII#"
  "#wW#WwwIwIBBII#"
  "#WWWWIIIIIBBIB#"
  ".#wWWWwwIIIBBB#"
  "..##WWWWWBB##B#"
  "....######...##"
  "......#IB#....."
  ".......##......");

constexpr Tile<14, 14> bell(
  ".....####....."
  "....#GYYG#...."
  "....#G##G#...."
  "...##GYYG##..."
  "..#GYWWWYYG#.."
  "..#YWWYYGGo#.."
  "..#YWYYYGGo#.."
  "..#YYYYGGGo#.."
  ".#GYYYGGGGoo#."
  ".#GGGGGGGooo#."
  "#WYYYYYYYYYGG#"
  "#oooooooooooo#"
  ".####hGGh####."
  ".....####.....");

constexpr Tile<16, 13> chest(
  "..############.."
  ".#YGGhhhhhhGGY#."
  "#YWhGccccccGhWY#"
  "#GPhGccccccGhPG#"
  "#GhcGbbbbbbGchG#"
  "#GGGGGGGGGGGGGG#"
  "#ttttGWWWWGtttt#"
  "#cOhcG####GchOc#"
  "#cOhcGY##YGchOc#"
  "#GcccbGGGGbcccG#"
  "#GhccbbbbbbcchG#"
  "#GGGGGGGGGGGGGG#"
  ".##############.");

constexpr Tile<19, 14> hedgehog(
  ".....#....#..#....."
  "....#b#..#b##cb##.."
  "....#ch##hcchccb#.."
  "..##hccbhccbccbb#.."
  "..#cbccbtbcbtbbbc##"
  ".#cbctPhbtbbbbbtbb#"
  "..#b#PPhtbbbbbtbt#."
  "..##PPPPhhbtbbtbt##"
  ".#WPPttPPhhhbbtbtt#"
  "##WPPPPPPPPWWhhbtt#"
  ".#WWPPPNPPPWWWhbt#."
  "..#WWWWWWWWWhhbt#.."
  "...###ph########..."
  ".....###...........");

constexpr Tile<19, 19> bunny(
  ".....###..###......"
  "....#WWW##WWW#....."
  "....#WnW##WnW#....."
  "....#WnW##WnW#....."
  "....#WnW##WnW#....."
  "....#WnWWWWnW#....."
  "...#WWWWWWWWWW#...."
  "..#WWWWWWWWWWWP#..."
  "..#WWW#WWWW#WWP#..."
  "..#WWW#WWWW#WWP#..."
  "..#WNNWWnnWWNNP#..."
  "...#WWWWWWWWWP#...."
  "...##PPPPPPPP##.##."
  "..#WW#llLlflf#W#WW#"
  "..#WP#lmYflmm#P#WP#"
  "...##lfmmlmmm##PP#."
  "....#ffffffff#..#.."
  "...#WWWP##WWWP#...."
  "....####..####.....");

constexpr Tile<19, 19> chick(
  "........##........."
  ".....###Y#.##......"
  "......#YY##Y#......"
  ".....#YYYYYY##....."
  "....#WWYYYYYYG#...."
  "...#WWYYYYYYYYG#..."
  "...#YYY#YYYY#YG#..."
  "...#YYY#YYYY#YG#..."
  "...#YNNYOOOYYNG#..."
  "...#YYYYoooYYYG#..."
  "..#YGYYYYYYYYGG##.."
  ".#YGGGYYYYYYGGYYG#."
  ".#GGGYYYYYYYYGGo#.."
  "..###WYYWYYWWY##..."
  "....#PWWWWWWWW#...."
  "....#PPWWWWWWP#...."
  ".....#PPPPPPP#....."
  "......#######......"
  ".....#oo#.#oo#.....");

constexpr Tile<19, 18> owl(
  "..##...........##.."
  "..#c##.......##c#.."
  "..#hcc#######cccb#."
  "..#chhccccccchhcb#."
  "..#hPPPPcccPPPPhb#."
  ".#cPWWWWPpPWWWWPbb#"
  ".#cPW##WPpPW##WPbb#"
  ".#cPW##WPGPW##WPbb#"
  "..#hPWWPpOGPWWPhb#."
  "..#bchhPcocPhhccb#."
  "..#bbchPPPPPhcbbt#."
  "..#chbPWpWpWPbhcb#."
  "..#bhbPpWpWpPbhbb#."
  "..#bbcPPpWpPPcbbb#."
  "...#btchPPPPhctb#.."
  "....##bccccccb##..."
  ".....#YY##YY##....."
  "......##..##.......");
}  // namespace

void token(int kind, int x, int y) {
  static constexpr std::array tokens = {
    firefly.sprite(), honey.sprite(), acorn.sprite(), gem.sprite(), cap.sprite(), quill.sprite(),
    fish.sprite(), bell.sprite(), chest.sprite(), hedgehog.sprite(), bunny.sprite(), chick.sprite(), owl.sprite()
  };
  if ((unsigned)kind >= tokens.size()) return;
  const auto& s = tokens[kind];
  gfx::blit(s, x - s.w / 2, y - s.h / 2);
}

static uint8_t shadow(int x, int y) {
  if ((unsigned)x >= gfx::W || (unsigned)y >= gfx::H) return SHADOW;
  const int floor = gfx::fb[y * gfx::W + x];
  if (floor == GRASS || (floor >= FIR && floor <= SHADOW)) return SHADOW;
  if (floor >= RUSSET && floor <= EARTH) return RUSSET;
  return INDIGO;
}

void hero(int seat, int x, int y, bool step) {
  gfx::roundRect(x - 6, y + 7, 14, 4, shadow(x, y + 9));
  gfx::blit(seat == 0 ? fox.sprite() : mole.sprite(), x - 10, y - 8 - step);
  if (step) gfx::hline(x + 1, y + 9, 4, INK);
}

void deer(int x, int y, bool awake) {
  gfx::roundRect(x - 8, y + 5, 18, 4, SHADOW);
  if (!awake) {
    gfx::blit(fawn.sprite(), x - 10, y - 8);
  } else {
    gfx::blit(stag.sprite(), x - 11, y - 15);
    for (Cell p : {Cell{-13, -14}, Cell{-3, -19}, Cell{8, -10}}) {
      gfx::hline(x + p.x - 2, y + p.y, 5, GOLD);
      gfx::rect(x + p.x, y + p.y - 2, 1, 5, SUN);
      gfx::pixel(x + p.x, y + p.y, MILK);
    }
  }
}
}  // namespace dawn::art
