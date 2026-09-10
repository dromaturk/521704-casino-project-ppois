#include <fstream>
#include "game.h"

// ---------- Сохранение / загрузка ----------
// Первые поля совпадают с v0.3, новые дописаны в конец.
bool loadGame(Game& g) {
    ifstream f(SAVE_FILE);
    if (!f) return false;
    Game t;
    if (!(f >> t.character >> t.coins)) return false;
    if (t.character < 1 || t.character > 3 || t.coins < 0) return false;

    int count = 0;
    for (; count < ITEM_COUNT; ++count) {
        int value;
        if (!(f >> value)) break;
        t.owns[count] = (value == 1);
    }
    if (count == 0)
        for (int i : START_ITEMS[t.character - 1]) t.owns[i] = true;

    int bet, level;
    if (f >> bet >> level) {
        for (int b : BETS)
            if (b == bet) t.bet = bet;
        // старые уровни 5-9 превращаются в самый рискованный
        if (level >= 1) t.risk = min(level, RISK_COUNT);
    }

    long long day, debt;
    int betsToday, won;
    if (f >> day >> debt >> betsToday >> won) {
        t.day = max(1LL, day);
        t.debt = max(0LL, debt);
        t.betsToday = max(0, min(betsToday, BETS_PER_DAY - 1));
        for (int i = 0; i < ITEM_COUNT; ++i) {
            int v;
            if (!(f >> v)) break;
            t.factor[i] = max(PRICE_MIN, min(v, PRICE_MAX));
        }
        long long payment;
        int missed;
        if (f >> payment >> missed) {
            t.payment = max(0LL, payment);
            t.missed = max(0, missed);
            for (int i = 0; i < ITEM_COUNT; ++i) {
                int days;
                long long cost;
                if (!(f >> days >> cost)) break;
                t.pawnDays[i] = max(0, days);
                t.pawnCost[i] = max(0LL, cost);
            }
        }
        // долг из прошлой версии превращается в кредит на 10 дней
        if (t.debt > 0 && t.payment == 0) t.payment = (t.debt + 9) / 10;
    }
    g = t;
    return true;
}

void saveGame(const Game& g) {
    ofstream f(SAVE_FILE, ios::trunc);
    f << g.character << "\n" << g.coins << "\n";
    for (int i = 0; i < ITEM_COUNT; ++i)
        f << (g.owns[i] ? 1 : 0) << (i + 1 == ITEM_COUNT ? '\n' : ' ');
    f << g.bet << " " << g.risk << "\n";
    f << g.day << " " << g.debt << " " << g.betsToday << " " << 0 << "\n";
    for (int i = 0; i < ITEM_COUNT; ++i)
        f << g.factor[i] << (i + 1 == ITEM_COUNT ? '\n' : ' ');
    f << g.payment << " " << g.missed << "\n";
    for (int i = 0; i < ITEM_COUNT; ++i)
        f << g.pawnDays[i] << " " << g.pawnCost[i] << "\n";
}
