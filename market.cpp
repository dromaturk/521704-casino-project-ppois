#include "market.h"

const int SELL_PERCENT = 60;      // продажа: 60% от рыночной цены
const int PAWN_PERCENT = 50;      // ломбард даёт 50% рыночной цены

const int PAWN_FEE = 20;          // выкуп на 20% дороже

const int PAWN_DAYS = 7;          // срок выкупа

// ---------- Имущество ----------
struct Item {
    const char* name;
    long long price;
};

const Item ITEMS[] = {
    {"Тостер", 15},
    {"Электрический чайник", 20},
    {"Старая микроволновка", 35},
    {"Пылесос", 45},
    {"Утюг", 50},
    {"Холодильник", 100},
    {"Стиральная машина", 140},
    {"Игровая приставка", 180},
    {"Телевизор", 200},
    {"Велосипед", 220},
    {"Ноутбук", 300},
    {"Смартфон", 350},
    {"Мотоцикл", 600},
    {"Скутер", 450},
    {"Гараж", 900},
    {"Старая легковая машина", 1200},
    {"Новая легковая машина", 3500},
    {"Пикап", 5000},
    {"Небольшой дачный дом", 6500},
    {"Однокомнатная квартира", 8000},
    {"Катер", 10000},
    {"Загородный коттедж", 18000},
    {"Спортивный автомобиль", 25000},
    {"Двухкомнатная квартира", 30000},
    {"Моторная яхта", 50000},
    {"Пентхаус", 75000},
    {"Особняк", 100000},
    {"Вертолёт", 150000},
    {"Частный самолёт", 250000},
    {"Остров", 500000}
};
static_assert(sizeof(ITEMS) / sizeof(ITEMS[0]) == ITEM_COUNT, "ITEM_COUNT");

// ---------- Расчёты экономики ----------
long long marketPrice(const Game& g, int i) {
    return ITEMS[i].price * g.factor[i] / 100;
}

long long sellPrice(const Game& g, int i) {
    return marketPrice(g, i) * SELL_PERCENT / 100;
}

// Вещь ваша и лежит дома, а не в ломбарде.
bool has(const Game& g, int i) {
    return g.owns[i] && g.pawnDays[i] == 0;
}

bool hasAny(const Game& g, initializer_list<int> list) {
    for (int i : list)
        if (has(g, i)) return true;
    return false;
}

int statusLevel(const Game& g) {
    bool home = hasAny(g, { 18, 19, 21, 23, 25, 26 });
    bool flat = hasAny(g, { 19, 21, 23, 25, 26 });
    bool car = hasAny(g, { 15, 16, 17, 22 });
    bool luxury = hasAny(g, { 22, 24, 27, 28, 29 });
    if (flat && luxury) return 3;
    if (home && car) return 2;
    if (home || car || hasAny(g, { 12, 13, 14 })) return 1;
    return 0;
}

long long assetsValue(const Game& g) {
    long long total = 0;
    for (int i = 0; i < ITEM_COUNT; ++i)
        if (has(g, i)) total += sellPrice(g, i);
    return total;
}

// ---------- Рынок ----------
void printItem(const Game& g, int i) {
    cout << i + 1 << ". " << ITEMS[i].name
        << " | цена: " << marketPrice(g, i) << " (" << g.factor[i] << "%)"
        << " | продажа: " << sellPrice(g, i);
}

void showInventory(const Game& g) {
    cout << "\n========== ВАШЕ ИМУЩЕСТВО ==========\n";
    bool hasItems = false;
    for (int i = 0; i < ITEM_COUNT; ++i) {
        if (!g.owns[i]) continue;
        hasItems = true;
        printItem(g, i);
        if (g.pawnDays[i] > 0) cout << " [в ломбарде]";
        cout << "\n";
    }
    if (!hasItems) cout << "У вас пока нет имущества.\n";
    cout << "Продажная стоимость (без заложенного): " << assetsValue(g) << "\n";
}

void market(Game& g) {
    while (true) {
        cout << "\n============== РЫНОК ==============\n";
        cout << "Баланс: " << g.coins << " монет\n";
        cout << "1. Купить\n2. Продать\n3. Моё имущество\n0. Назад\n";
        int action = readInt("Выбор: ", 0, 3);
        if (action == 0) return;

        if (action == 3) {
            showInventory(g);
        }
        else if (action == 1) {
            cout << "\n-------------- ПОКУПКА -------------\n";
            for (int i = 0; i < ITEM_COUNT; ++i) {
                printItem(g, i);
                if (g.owns[i]) cout << " [уже куплено]";
                else if (marketPrice(g, i) > g.coins) cout << " [не хватает монет]";
                cout << "\n";
            }
            int choice = readInt("Что купить (0 - назад): ", 0, ITEM_COUNT);
            if (choice == 0) continue;
            int i = choice - 1;
            if (g.owns[i]) cout << "У вас уже есть этот предмет.\n";
            else if (g.coins < marketPrice(g, i)) cout << "Недостаточно монет.\n";
            else {
                g.coins -= marketPrice(g, i);
                g.owns[i] = true;
                cout << "Куплено: " << ITEMS[i].name << "\n";
                saveGame(g);
            }
        }
        else {
            showInventory(g);
            int choice = readInt("Номер для продажи (0 - назад): ", 0, ITEM_COUNT);
            if (choice == 0) continue;
            int i = choice - 1;
            if (!has(g, i)) cout << "Этой вещи у вас нет или она в ломбарде.\n";
            else {
                long long income = sellPrice(g, i);
                g.owns[i] = false;
                g.coins += income;
                cout << "Продано: " << ITEMS[i].name << " за " << income << " монет.\n";
                saveGame(g);
            }
        }
    }
}

// ---------- Ломбард ----------
void pawnShop(Game& g) {
    while (true) {
        cout << "\n============== ЛОМБАРД ==============\n";
        cout << "Монет: " << g.coins << " | выкуп на " << PAWN_FEE
            << "% дороже, срок " << PAWN_DAYS << " дней\n";
        cout << "1. Заложить\n2. Выкупить\n0. Назад\n";
        int a = readInt("Выбор: ", 0, 2);
        if (a == 0) return;

        bool any = false;
        for (int i = 0; i < ITEM_COUNT; ++i) {
            if (a == 1 && has(g, i)) {
                long long sum = marketPrice(g, i) * PAWN_PERCENT / 100;
                cout << i + 1 << ". " << ITEMS[i].name << " | дадут: " << sum << "\n";
                any = true;
            }
            else if (a == 2 && g.pawnDays[i] > 0) {
                cout << i + 1 << ". " << ITEMS[i].name << " | выкуп: " << g.pawnCost[i]
                    << " | осталось дней: " << g.pawnDays[i] << "\n";
                any = true;
            }
        }
        if (!any) { cout << "Нечего.\n"; continue; }
        int choice = readInt("Номер (0 - назад): ", 0, ITEM_COUNT);
        if (choice == 0) continue;
        int i = choice - 1;

        if (a == 1) {
            if (!has(g, i)) { cout << "Эту вещь заложить нельзя.\n"; continue; }
            long long sum = marketPrice(g, i) * PAWN_PERCENT / 100;
            g.coins += sum;
            g.pawnCost[i] = sum * (100 + PAWN_FEE) / 100;
            g.pawnDays[i] = PAWN_DAYS;
            cout << "Заложено за " << sum << ".\n";
        }
        else {
            if (g.pawnDays[i] == 0) { cout << "Этой вещи нет в ломбарде.\n"; continue; }
            if (g.coins < g.pawnCost[i]) { cout << "Не хватает монет.\n"; continue; }
            g.coins -= g.pawnCost[i];
            g.pawnCost[i] = 0;
            g.pawnDays[i] = 0;
            cout << "Выкуплено: " << ITEMS[i].name << "\n";
        }
        saveGame(g);
    }
}
