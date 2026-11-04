#include "market.h"

const int SELL_PERCENT = 60;      // продажа: 60% от рыночной цены
const int PAWN_PERCENT = 50;      // ломбард даёт 50% рыночной цены

const int PAWN_FEE = 20;          // выкуп на 20% дороже

const int PAWN_DAYS = 7;          // срок выкупа
const int FINE_PERCENT = 10;      // штраф за просрочку, % от платежа

const int MAX_MISSED = 3;         // после стольких просрочек - коллекторы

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
const int REAL_ESTATE[] = { 14, 18, 19, 21, 23, 25, 26, 29 };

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

long long creditLimit(const Game& g) {
    return STATUS[statusLevel(g)].creditBase + assetsValue(g) / 4;
}

// ---------- Банк ----------
void bank(Game& g) {
    const Status& st = STATUS[statusLevel(g)];
    cout << "\n============== КРЕДИТ ==============\n";
    if (g.debt > 0) {
        cout << "Остаток: " << g.debt << " | платёж в день: " << g.payment
            << " | просрочек: " << g.missed << "/" << MAX_MISSED << "\n";
        long long most = min(g.coins, g.debt);
        if (most == 0) { cout << "Гасить нечем.\n"; return; }
        long long sum = readLL("Погасить досрочно (0 - назад): ", 0, most);
        g.coins -= sum;
        g.debt -= sum;
        if (g.debt == 0) {
            g.payment = 0;
            g.missed = 0;
            cout << "Кредит закрыт.\n";
        }
        saveGame(g);
        return;
    }
    long long limit = creditLimit(g);
    cout << "Ваш статус: " << st.name << " | лимит: " << limit
        << " | ставка: " << st.creditRate << "% в день\n";
    long long sum = readLL("Сумма кредита (0 - назад): ", 0, limit);
    if (sum == 0) return;
    cout << "Срок: 1) 5 дней  2) 10 дней  3) 20 дней  0) отмена\n";
    int c = readInt("Выбор: ", 0, 3);
    if (c == 0) return;
    int days = (c == 1) ? 5 : (c == 2) ? 10 : 20;
    long long total = sum + (sum * st.creditRate * days + 99) / 100;
    long long payment = (total + days - 1) / days;
    cout << "Вернуть: " << total << " (по " << payment << " в день)\n";
    if (readInt("Оформить? 1 - да, 0 - нет: ", 0, 1) == 0) return;
    g.coins += sum;
    g.debt = total;
    g.payment = payment;
    g.missed = 0;
    saveGame(g);
}

// ---------- Смена дня ----------
void shiftPrice(Game& g, int i, int delta) {
    g.factor[i] = max(PRICE_MIN, min(g.factor[i] + delta, PRICE_MAX));
}

void randomEvent(mt19937& rng, Game& g) {
    if (uniform_int_distribution<int>(1, 100)(rng) > 15) return;
    switch (uniform_int_distribution<int>(0, 3)(rng)) {
    case 0:
        for (int i : REAL_ESTATE) shiftPrice(g, i, 20);
        cout << "  Новости: бум на рынке недвижимости, цены растут!\n";
        break;
    case 1:
        for (int i : REAL_ESTATE) shiftPrice(g, i, -20);
        cout << "  Новости: обвал недвижимости, самое время покупать.\n";
        break;
    case 2: {
        int found = uniform_int_distribution<int>(20, 100)(rng);
        g.coins += found;
        cout << "  Вы нашли кошелёк: +" << found << " монет.\n";
        break;
    }
    default: {
        int mine[ITEM_COUNT], n = 0;
        for (int i = 0; i < ITEM_COUNT; ++i)
            if (has(g, i)) mine[n++] = i;
        if (n == 0) return;
        int i = mine[uniform_int_distribution<int>(0, n - 1)(rng)];
        long long cost = max(1LL, ITEMS[i].price * 3 / 100);
        g.coins -= min(cost, g.coins);
        cout << "  Поломка: " << ITEMS[i].name << ". Ремонт: " << cost << " монет.\n";
    }
    }
}

void collectDebt(Game& g) {
    while (g.debt > 0) {
        int best = -1;
        for (int i = 0; i < ITEM_COUNT; ++i)
            if (has(g, i) && (best < 0 || sellPrice(g, i) > sellPrice(g, best)))
                best = i;
        if (best < 0) break;
        long long value = sellPrice(g, best);
        g.owns[best] = false;
        long long used = min(value, g.debt);
        g.debt -= used;
        g.coins += value - used;
        cout << "  КОЛЛЕКТОРЫ забрали: " << ITEMS[best].name
            << " (" << value << " монет)\n";
    }
    g.missed = 0;
}

void payCredit(Game& g) {
    if (g.debt == 0) return;
    long long due = min(g.payment, g.debt);
    long long paid = min(due, g.coins);
    g.coins -= paid;
    g.debt -= paid;
    if (paid == due) {
        cout << "  Платёж по кредиту: -" << paid << " (остаток: " << g.debt << ")\n";
    }
    else if (assetsValue(g) == 0) {
        // брать нечего: штрафы не растут, чтобы не было тупика
        cout << "  Платёж просрочен. Остаток: " << g.debt << "\n";
    }
    else {
        long long fine = (due * FINE_PERCENT + 99) / 100;
        g.debt += fine;
        g.missed++;
        cout << "  Просрочка " << g.missed << "/" << MAX_MISSED << ", штраф +" << fine << "\n";
        if (g.missed >= MAX_MISSED) collectDebt(g);
    }
    if (g.debt == 0) {
        g.payment = 0;
        g.missed = 0;
        cout << "  Кредит закрыт.\n";
    }
}

void tickPawn(Game& g) {
    for (int i = 0; i < ITEM_COUNT; ++i) {
        if (g.pawnDays[i] == 0) continue;
        if (--g.pawnDays[i] == 0) {
            g.owns[i] = false;
            g.pawnCost[i] = 0;
            cout << "  Ломбард: срок вышел, вещь пропала: " << ITEMS[i].name << "\n";
        }
        else if (g.pawnDays[i] == 1) {
            cout << "  Ломбард: последний день выкупить: " << ITEMS[i].name << "\n";
        }
    }
}

void endDay(mt19937& rng, Game& g) {
    g.betsToday = 0;
    g.day++;
    cout << "\n~~~~~~~~ Наступил день " << g.day << " ~~~~~~~~\n";

    tickPawn(g);
    payCredit(g);

    uniform_int_distribution<int> move(-6, 6);
    for (int i = 0; i < ITEM_COUNT; ++i) shiftPrice(g, i, move(rng));

    randomEvent(rng, g);
}

void countBet(mt19937& rng, Game& g) {
    if (++g.betsToday >= BETS_PER_DAY) endDay(rng, g);
}
