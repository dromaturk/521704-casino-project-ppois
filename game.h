#pragma once
#include <iostream>
#include <string>
#include <random>
#include <algorithm>
#include <initializer_list>
#include <cstdlib>

#pragma execution_character_set("utf-8")
using namespace std;

const string SAVE_FILE = "save.txt";

const string NAMES[3] = { "Петух", "Мужик", "Пахан" };

const long long START_COINS[3] = { 100, 1000, 10000 };

const int BETS[5] = { 1, 10, 100, 1000, 10000 };

const int BETS_PER_DAY = 10;      // столько ставок = один игровой день
const int RISK_COUNT = 4;
const int PRICE_MIN = 80;         // границы рыночной цены, % от каталога
const int PRICE_MAX = 125;
const int ITEM_COUNT = 30;

const int START_ITEMS[3][8] = {
    {0, 1, 2, 3, 4, 5, 6, 9},
    {5, 6, 8, 10, 11, 13, 15, 18},
    {16, 19, 21, 22, 23, 25, 26, 27}
};

// ---------- Состояние игры ----------
struct Game {
    int character = 0;
    long long coins = 0;
    int bet = 1;
    int risk = 0;             // 1..4, 0 = ещё не выбран
    long long day = 1;
    long long debt = 0;       // остаток по кредиту
    long long payment = 0;    // платёж в день
    int missed = 0;           // просрочки
    int pawnDays[ITEM_COUNT] = {};         // >0: вещь в ломбарде
    long long pawnCost[ITEM_COUNT] = {};   // цена выкупа
    int betsToday = 0;
    bool owns[ITEM_COUNT] = {};
    int factor[ITEM_COUNT];   // рыночная цена, % от каталога
    Game() { for (int& f : factor) f = 100; }
};

long long readLL(const string& prompt, long long lo, long long hi);
int readInt(const string& prompt, int lo, int hi);
bool loadGame(Game& g);
void saveGame(const Game& g);
