#pragma once
#include <array>
#include "app.h"
#include "art.h"
#include "canvas.h"
#include "leaderboard.h"
#include "ui.h"

namespace lemon {
enum class Page : uint8_t {
  Home, Price, Pour, Extra, Sign, Till, Story, How, Map, Why, Build, Menu,
  Gear, Preview, Berries, Crate, Paint, Square, Move, Cart, Live, BestDay, FirstFive, Replay
};
struct Key { int x, y, w, h = 24; };  // centre, logical pixels
using Keys = std::array<Key,5>;

class Game final : public App {
 public:
  const char* name() const override { return "Lemon Lane"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return STORE; }
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void** data, size_t* len, bool allowed) override;
  bool saveUrgent() const override { return urgent_; }
  bool wantsHome() override { bool h = exit_; exit_ = false; return h; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char*) override {}

 private:
  void show(Page p);
  void prepare();
  art::Scene crowdScene() const { return s_.place == Place::Park ? art::Scene::Pair : art::Scene::Buyers; }
  void goBack();
  void backOne();
  void act(int choice);
  void countCoins(const Input& in);
  void choose(const Input& in);
  void resumeGame();
  bool startCart() const;
  bool readers() const { return page_ == Page::Extra && s_.place == Place::Park; }
  int guestX(int i, int n) const;
  void buy(int i);
  void serve(int i);
  void goShop(int choice);
  void explore(int choice);
  void paint(int choice);
  void story(int choice);
  void pour();
  void finish(bool post);
  void preview(Gear pick);
  Keys layout() const;
  Keys shopKeys() const;
  void draw();
  void drawShop();
  void drawStory();
  void drawHome();
  void drawMap();
  void drawCrowd();
  int pourMs() const { return pouring_ ? (ms_ - pouredAt_) / 60 * 60 : 0; }
  void drawOrders(int n, const int* budgets, int num);
  void drawTill();
  void drawWhy();
  void drawSign();
  void drawMenu();
  void drawPreview();
  void drawGear();
  void drawBerries();
  void drawPaint();
  void drawSquare();
  void button(int i, const char* label, bool gold = false, const char* detail = nullptr);
  bool shop() const { return s_.gear != Gear::None; }
  bool canStock() const { return s_.cash >= 2 && s_.berries <= 4; }
  Page menu() const { return shop() ? Page::Menu : Page::Build; }

  void openCart();
  void cartPage(Stage stage);
  void cartBack();
  void cartAction(int i);
  void lesson(int i);
  void standAction(int i);
  void priceAction(int i);
  void orderAction(int i);
  void compare();
  void prepareCart();
  void refreshCart();
  const char* cartScreen() const;
  Keys cartKeys() const;
  Keys standKeys() const;
  Keys priceKeys() const;
  Quote orders() const;
  int price() const { return comparing_ ? tryPrice_ : s_.daily.price; }
  bool sweet() const { return comparing_ ? trySweet_ : s_.daily.sweet; }
  void drawCart();
  void drawStand();
  void drawMarket();
  void drawIntro();
  void drawMouse();
  void drawDay();
  void drawLine();
  void drawCartBill();
  void drawVisitors(const Quote& q);
  void drawServing(const Quote& q);
  void drawTaste(const Quote& q);
  void stepper(int y);
  void drawChoices(const Quote& q);
  void sugarKey(int i, bool added);
  uint32_t cartFrame() const;
  uint32_t today_ = 0, movedAt_ = 0;
  int oldMask_ = 0, tryPrice_ = 0;
  bool comparing_ = false, trySweet_ = false;

  void checkMorning();
  void beginLive();
  void livePage(Stop step);
  void prepareLive();
  void openMarket();
  void liveAction(int i);
  void liveBack();
  void showTown();
  void buyFruit(int fruit);
  void setQuantity(int i);
  void offerAction(int i);
  void standChoice(int i);
  const char* liveScreen() const;
  Keys liveKeys() const;
  Keys offerKeys() const;
  void drawLive();
  void drawOffer();
  void drawOfferKeys();
  void drawBatch();
  void drawRestock();
  void drawLedger();
  void drawSpecial();
  void drawClosing();
  bool liveHome() const;

  Keys projectKeys() const;
  void drawProject();
  void drawProjectMenu();
  void projectAction(int i);
  void projectBack();
  const char* projectScreen() const;
  art::Scene projectScene() const;

  bool onBoard() const { return page_ >= Page::BestDay; }
  bool newReplay() const;
  void openScores(bool five);
  void boardAction(int i);
  void returnToCart(Page page);
  void drawReplay();
  void drawResult();
  void counterAction(int i);
  void drawTrophy();
  void drawScores();
  Leaderboard board_;
  NewSpots* news_ = nullptr;
  Save s_{};
  Teach* teach_ = nullptr;
  Page page_ = Page::Home;
  ui::FreshGate gate_;
  uint32_t ms_ = 0, pouredAt_ = 0;
  bool dirty_ = false, exit_ = false, urgent_ = false, pouring_ = false;
  bool pets_ = false, newStamp_ = false, fromMenu_ = false;
  Gear pick_ = Gear::None;
  int counts_ = 0, stamp_ = 0, tint_ = 0, down_ = 0;
  Keys keys_{};
  art::Picture picture_;
  canvas::Frames<1> frames_;
};
}  // namespace lemon
