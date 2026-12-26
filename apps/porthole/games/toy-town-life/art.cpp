#include "launcher_icon.h"
#include "art.h"
#include <algorithm>
#include "gfx565.h"
#include "packed_image.h"

namespace toytown { namespace art {
#include "generated/art_data.inc"
namespace {
template <class T, size_t N> constexpr size_t countOf(const T (&)[N]) { return N; }
// The pictures drawn since the game opened, a byte a pixel: at most 0.75 MB of PSRAM, all of it back in drop().
packed565::Kept scenes[countOf(SCENES)], dolls[countOf(DOLLS)], materials[countOf(MATERIALS)], sprites[countOf(WORLD_SPRITES)];
struct Doll {
  const uint8_t *pixels, *materials; const uint16_t* palette;
  explicit Doll(int id) : pixels(dolls[id].get(DOLLS[id])), materials(art::materials[id].get(MATERIALS[id])), palette(DOLL_PALETTES[id]) {
    if (!materials) pixels = nullptr;
  }
};
uint16_t shade(uint32_t color, int light) {
  uint32_t r = ((color >> 16) & 255) * light / 255;
  uint32_t g = ((color >> 8) & 255) * light / 255;
  uint32_t b = (color & 255) * light / 255;
  return rgb888_to_565((r << 16) | (g << 8) | b);
}
int pattern(const State& s, int pixel) {
  int x = pixel % 96, y = pixel / 96;
  if (s.outfit == 1 && y % 7 < 2) return 205;
  if (s.outfit == 2 && (x % 9 < 2 || y % 9 < 2)) return 180;
  return 255;
}
uint16_t recolor(uint16_t source, int material, const State& s, int pixel) {
  static const uint32_t skin[] = {0xffd7b8, 0xffd7b8, 0xba7c55, 0x805238};
  static const uint32_t cloth[] = {0xef9fa8, 0x72bec9, 0xb5a2d8, 0xe7be6d};
  static const uint32_t shoe[] = {0x487ba1, 0xb65f62, 0x765344};
  uint32_t color = gfx565::rgb888(source);
  int light = 140 + static_cast<int>(std::max({(color >> 16) & 255, (color >> 8) & 255, color & 255})) * 115 / 255;
  const bool plushEars=s.doll==1 && pixel/96<83 && (pixel%96<30 || pixel%96>66) && material==2;
  if ((material == 1 || plushEars) && s.hairColor) {
    static const uint32_t hair[] = {0,0x76503a,0xd8aa55,0x34485f};
    return shade(hair[s.hairColor % 4],light);
  }
  if (material == 2) return s.skin ? shade(skin[s.skin % 4], light) : source;
  if (material == 4) return s.shoes ? shade(shoe[s.shoes % 3], light) : source;
  if (material != 3) return source;
  int textile = pattern(s, pixel);
  if (s.color) return shade(cloth[s.color % 4], light * textile / 255);
  return shade(color, textile);
}
void dot(int x, int y, int radius, uint16_t color, int scale) {
  gfx565::circle(x, y, radius * scale, color);
}
void hairShape(const State& s, int x, int y, int scale) {
  if (!s.hair) return;
  static const uint32_t hair[] = {0x9b5d42, 0xbc9ac9, 0x34485f, 0x5790b5};
  static const uint32_t colors[] = {0,0x76503a,0xd8aa55,0x34485f};
  uint32_t color=s.hairColor ? colors[s.hairColor%4] : hair[s.doll%4];
  uint16_t dark = shade(color, 110), fill = shade(color, 230);
  int cy = y + (s.hair == 1 ? 30 : 62) * scale;
  int radius = s.hair == 1 ? 12 : 18;
  for (int side = 0; side < 2; ++side) {
    int cx = x + (side ? 77 : 19) * scale;
    dot(cx, cy, radius, dark, scale);
    dot(cx, cy - scale, radius - 2, fill, scale);
    dot(cx - 3 * scale, cy - 5 * scale, 3, shade(color, 255), scale);
  }
}
void accessories(const State& s, int x, int y, int scale) {
  uint16_t ink = rgb888_to_565(0x4b3e58), gold = rgb888_to_565(0xf2c36c);
  if (s.accessory == 1) {
    static const int eyes[] = {60, 78, 59, 65};
    int eyeY = y + eyes[s.doll % 4] * scale;
    for (int dx : {35, 61}) {
      gfx565::frame(x + (dx - 10) * scale, eyeY - 8 * scale, 20 * scale, 16 * scale, ink);
      gfx565::frame(x + (dx - 9) * scale, eyeY - 7 * scale, 18 * scale, 14 * scale, ink);
    }
    gfx565::hline(x + 45 * scale, eyeY, 7 * scale, ink);
  }
  if (s.accessory == 2) {
    for (int dx : {-4, 4}) for (int dy : {-4, 4})
      dot(x + (72 + dx) * scale, y + (36 + dy) * scale, 4, rgb888_to_565(0xf6bdcd), scale);
    dot(x + 72 * scale, y + 36 * scale, 3, gold, scale);
  }
}
}  // namespace

void background(int scene) {
  scene = std::max(0, std::min(4, scene));
  const uint8_t* pixels = scenes[scene].get(SCENES[scene]);
  const uint16_t* palette = SCENE_PALETTES[scene];
  if (!pixels) { gfx565::clear(palette[0]); return; }   // no memory: a plain wall, the game goes on
  for (int y = 0; y < 240; ++y) {
    uint16_t* row = gfx565::fb + y * 960;
    for (int x = 0; x < 240; ++x) {
      uint16_t color = palette[pixels[y * 240 + x]];
      row[x * 2] = row[x * 2 + 1] = color;
      row[480 + x * 2] = row[481 + x * 2] = color;
    }
  }
}
void placePicture(int scene, const gfx565::Rect& box) {
  if (box.w <= 0 || box.h <= 0) return;
  scene = std::max(0, std::min(4, scene));
  const uint8_t* pixels = scenes[scene].get(SCENES[scene]);
  if (!pixels) return;
  const int side = std::min(box.w, box.h);
  const int left = box.x + (box.w - side) / 2, top = box.y + (box.h - side) / 2;
  for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
    const int index = (y * 240 / side) * 240 + x * 240 / side;
    gfx565::pixel(left + x, top + y, SCENE_PALETTES[scene][pixels[index]]);
  }
}
void doll(const State& s, int x, int y, int scale) {
  scale = std::max(1, std::min(3, scale));
  const Doll d(s.doll % 4);
  if (!d.pixels) return;
  hairShape(s, x, y, scale);
  for (int pixel = 0; pixel < 96 * 160; ++pixel) {
    int index = d.pixels[pixel];
    if (index == 63) continue;
    uint16_t color = recolor(d.palette[index], d.materials[pixel], s, pixel);
    gfx565::rect(x + (pixel % 96) * scale, y + (pixel / 96) * scale, scale, scale, color);
  }
  accessories(s, x, y, scale);
}
namespace {
bool disc(int x,int y,int cx,int cy,int r) { return (x-cx)*(x-cx)+(y-cy)*(y-cy)<=r*r+r; }
uint32_t hairPixel(const State& s,int x,int y,uint32_t below) {
 if (!s.hair) return below;
 static const uint32_t hair[]={0x9b5d42,0xbc9ac9,0x34485f,0x5790b5};
 static const uint32_t colors[]={0,0x76503a,0xd8aa55,0x34485f};
 const uint32_t color=s.hairColor ? colors[s.hairColor%4] : hair[s.doll%4];
 const int cy=s.hair==1 ? 30 : 62, r=s.hair==1 ? 12 : 18;
 for (int cx : {19,77}) {
  if (disc(x,y,cx,cy,r)) below=shade(color,110);
  if (disc(x,y,cx,cy-1,r-2)) below=shade(color,230);
  if (disc(x,y,cx-3,cy-5,3)) below=shade(color,255);
 }
 return below;
}
bool glassesAt(const State& s,int x,int y) {
 static const int eyes[]={60,78,59,65}; const int ey=eyes[s.doll%4];
 for (int cx : {35,61}) if (x>=cx-10 && x<cx+10 && y>=ey-8 && y<ey+8 &&
     (x<cx-8 || x>=cx+8 || y<ey-6 || y>=ey+6)) return true;
 return x>=45 && x<52 && y==ey;
}
uint32_t accessoryPixel(const State& s,int x,int y,uint32_t below) {
 if (s.accessory==1 && glassesAt(s,x,y)) return rgb888_to_565(0x4b3e58);
 if (s.accessory==2) {
  for (int dx : {-4,4}) for (int dy : {-4,4}) if (disc(x,y,72+dx,36+dy,4)) below=rgb888_to_565(0xf6bdcd);
  if (disc(x,y,72,36,3)) below=rgb888_to_565(0xf2c36c);
 }
 return below;
}
uint32_t dollPixel(const State& s,const Doll& d,int x,int y) {
 uint32_t color=hairPixel(s,x,y,0x10000);
 const int pixel=y*96+x, index=d.pixels[pixel];
 if (index!=63) color=recolor(d.palette[index],d.materials[pixel],s,pixel);
 return accessoryPixel(s,x,y,color);
}
}
void detail(const State& s,const gfx565::Rect& box,int part) {
 int x=box.x,y=box.y; const int w=box.w,h=box.h;
 const int tops[]={0,8,94,134}, heights[]={160,82,40,26};
 part=std::max(0,std::min(3,part));
 const int sh=heights[part], sw=96;
 const int scale=std::min(w*256/sw,h*256/sh), dw=sw*scale/256, dh=sh*scale/256;
 x+=(w-dw)/2; y+=(h-dh)/2;
 const Doll d(s.doll%4);
 if (!d.pixels) return;
 for (int dy=0;dy<dh;++dy) for (int dx=0;dx<dw;++dx) {
  const uint32_t c=dollPixel(s,d,dx*sw/dw,tops[part]+dy*sh/dh);
  if (c<=0xffff) gfx565::pixel(x+dx,y+dy,c);
 }
}
namespace {
void worldSprite(int id, const gfx565::Rect& box, int cropPercent = 100) {
  if (box.w <= 0 || box.h <= 0) return;
  const WorldSprite& image = WORLD_SPRITES[id];
  const int sourceHeight = image.h * cropPercent / 100;
  const int scale = std::min(box.w * 256 / image.w, box.h * 256 / sourceHeight);
  const int w = image.w * scale / 256, h = sourceHeight * scale / 256;
  const uint8_t* pixels = sprites[id].get(image.pixels);
  if (!w || !h || !pixels) return;
  const int left = box.x + (box.w - w) / 2, top = box.y + box.h - h;
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const int index = pixels[(y * sourceHeight / h) * image.w + x * image.w / w];
    if (index != 63) gfx565::pixel(left + x, top + y, image.palette[index]);
  }
}
int npcSprite(int id, int pose) {
  id = std::max(0, std::min(NPC_COUNT - 1, id));
  int sprite = id;
  if (id == MINA && pose == 1) sprite = 16;
  if (id == MINA && pose >= 2) sprite = 17;
  if (id == THEO && pose == 1) sprite = 19;
  if (id == THEO && pose >= 2) sprite = 18;
  return sprite;
}
}
void npc(int id, const gfx565::Rect& box, int pose) {
  worldSprite(npcSprite(id, pose), box);
}
void npcPortrait(int id, const gfx565::Rect& box, int pose) {
  worldSprite(npcSprite(id, pose), box, 55);
}
void prop(int id, const gfx565::Rect& box) {
  static const int sprites[] = {4,5,6,7,8,9,10,11,12,13,14,15,21,20,22,23,24,25,26,27};
  id = std::max(0, std::min(PROP_COUNT - 1, id));
  worldSprite(sprites[id], box);
}
void walkingDoll(const State& state, const gfx565::Rect& box, int phase) {
  if (phase <= 0) { detail(state, box, 0); return; }
  const int scale = std::min(box.w * 256 / 96, box.h * 256 / 160);
  const int w = 96 * scale / 256, h = 160 * scale / 256;
  const Doll d(state.doll % 4);
  if (w <= 0 || h <= 0 || !d.pixels) return;
  const int left = box.x + (box.w - w) / 2, top = box.y + (box.h - h) / 2;
  const int stride = (phase / 140) % 2 ? 1 : -1;
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const int sx = x * 96 / w, sy = y * 160 / h;
    const uint32_t color = dollPixel(state, d, sx, sy);
    const int lift = sy >= 134 ? (sx < 48 ? stride : -stride) : 0;
    if (color <= 0xffff) gfx565::pixel(left + x, top + y + lift, color);
  }
}
void drop() {
  for (auto& k : scenes) k.drop();
  for (auto& k : dolls) k.drop();
  for (auto& k : materials) k.drop();
  for (auto& k : sprites) k.drop();
}
uint16_t swatch(const State& s,int category) {
 static const uint32_t skin[]={0xffd7b8,0xffd7b8,0xba7c55,0x805238};
 static const uint32_t cloth[]={0xef9fa8,0x72bec9,0xb5a2d8,0xe7be6d};
 static const uint32_t hair[]={0,0x76503a,0xd8aa55,0x34485f};
 return rgb888_to_565(category==1 ? skin[s.skin%4] : category==8 ? hair[s.hairColor%4] : cloth[s.color%4]);
}
const gfx::Sprite& icon() { return LAUNCHER_ICON; }
}}  // namespace toytown::art
