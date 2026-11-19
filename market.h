#pragma once
#include "game.h"

// ---------- Статус клиента ----------
struct Status {
    const char* name;
    const char* need;       // что нужно, чтобы получить
    int maxBet;
    long long creditBase;
    int creditRate;         // % в день
};

const Status STATUS[4] = {
    {"Гость", "-", 10, 100, 4},
    {"Свой человек", "гараж, жильё или транспорт с мотором", 100, 500, 3},
    {"Солидный клиент", "жильё и автомобиль", 1000, 5000, 2},
    {"VIP", "квартира/коттедж/пентхаус/особняк и предмет роскоши", 10000, 30000, 1}
};

const long long SALARY = 30;      // оплата одной смены
void market(Game& g);
int statusLevel(const Game& g);
void pawnShop(Game& g);
void bank(Game& g);
void endDay(mt19937& rng, Game& g);
void countBet(mt19937& rng, Game& g);
