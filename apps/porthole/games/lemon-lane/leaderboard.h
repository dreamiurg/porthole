#pragma once
#include "app.h"
#include "save.h"
#include "ui.h"
#include "utf8.h"

namespace lemon {
struct Leaderboard {
  struct Player {
    char name[sizeof(Profile::name)];
    Records records;
    bool me;
  };
  struct Row {
    const char* name;
    int coins, rank;
    bool me;
  };
  Player players[MAX_PROFILES]{};
  int count = 0;

  void enter(const AppEnter& e, Save& current) {
    count = 0;
    current = {};
    for (int i = 0; i < e.n && count < MAX_PROFILES; ++i) {
      Save saved;
      if (e.saves) load(saved,e.saves[i].data,e.saves[i].len);
      Player& p = players[count++];
      utf8::copy(p.name,sizeof p.name,e.all[i].name,ui::NAME_LEN);
      p.me = e.who && e.who->id == e.all[i].id;
      p.records = saved.records;
      if (p.me) current = saved;
    }
  }

  // Read our live result even before the shell has flushed the last sale.
  int rows(Row* out, const Records& mine, bool five) const {
    int n = 0;
    for (int i = 0; i < count; ++i) {
      const Player& p = players[i];
      const Records& r = p.me ? mine : p.records;
      if (five ? r.firstFive < 0 : !r.day) continue;
      const int coins = five ? r.firstFive : r.best;
      int j = n++;
      for (; j && out[j-1].coins < coins; --j) out[j] = out[j-1];
      out[j] = {p.name,coins,0,p.me};
    }
    for (int i = 0; i < n; ++i)
      out[i].rank = i && out[i].coins == out[i-1].coins ? out[i-1].rank : i+1;
    return n;
  }
};
}  // namespace lemon
