#pragma once
#include "game.h"

struct PayTable {
    const char* name;
    int pair;      // две одинаковые цифры
    int triple;    // 111 ... 999
    int max;       // 000
};

const PayTable PAY[RISK_COUNT] = {
    {"Спокойный", 3, 9, 60},
    {"Обычный", 2, 25, 185},
    {"Рисковый", 1, 45, 275},
    {"Всё или ничего", 0, 60, 410}
};

void chooseRisk(Game& g);
void fixBet(Game& g);
void changeBet(Game& g);
void slotSingle(mt19937& rng, Game& g);
void slotSeries(mt19937& rng, Game& g);
void rouletteMode(mt19937& rng, Game& g);
