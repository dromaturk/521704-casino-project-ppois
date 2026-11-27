#include <iomanip>
#include <thread>
#include <chrono>
#include "casino.h"
#include "market.h"

// ---------- Слот: математика ----------
enum Kind { LOSE, PAIR, TRIPLE, MAXWIN };

struct SlotOutcome {
    Kind kind;
    long long net;   // изменение баланса
};

SlotOutcome evalSlot(const int d[3], long long bet, int risk) {
    const PayTable& p = PAY[risk - 1];
    Kind kind = LOSE;
    int mult = 0;
    if (d[0] == d[1] && d[1] == d[2]) {
        kind = (d[0] == 0) ? MAXWIN : TRIPLE;
        mult = (d[0] == 0) ? p.max : p.triple;
    }
    else if (d[0] == d[1] || d[1] == d[2] || d[0] == d[2]) {
        kind = PAIR;
        mult = p.pair;
    }
    return { kind, bet * mult - bet };
}

// Точная окупаемость: перебор всех 1000 комбинаций той же функцией,
// что и в игре, поэтому теория не может разойтись с выплатами.
double theoreticalRTP(int risk) {
    long long returned = 0;
    for (int x = 0; x < 1000; x++) {
        int d[3] = { x / 100, x / 10 % 10, x % 10 };
        returned += 1 + evalSlot(d, 1, risk).net;
    }
    return returned / 1000.0;
}

void chooseRisk(Game& g) {
    cout << "\nУровень риска (множитель = сколько вернётся с учётом ставки):\n";
    cout << fixed << setprecision(1);
    for (int r = 1; r <= RISK_COUNT; r++) {
        const PayTable& p = PAY[r - 1];
        cout << " " << r << ". " << p.name << ": пара x" << p.pair
            << ", тройка x" << p.triple << ", 000 x" << p.max
            << " (RTP " << 100.0 * theoreticalRTP(r) << "%)\n";
    }
    g.risk = readInt("Выбор: ", 1, RISK_COUNT);
}

// ---------- Ставка и риск ----------
// Самая большая ставка, доступная по статусу и по деньгам.
long long betCap(const Game& g) {
    return min<long long>(g.coins, STATUS[statusLevel(g)].maxBet);
}

void fixBet(Game& g) {
    if (g.coins <= 0 || g.bet <= betCap(g)) return;
    int best = BETS[0];
    for (int b : BETS)
        if (b <= betCap(g)) best = b;
    g.bet = best;
    cout << "(Ставка снижена до " << g.bet << ".)\n";
}

void changeBet(Game& g) {
    int n = 0;
    for (int b : BETS)
        if (b <= betCap(g)) n++;
    cout << "\nТекущая ставка: " << g.bet << " | лимит по статусу: "
        << STATUS[statusLevel(g)].maxBet << "\n";
    for (int i = 0; i < n; i++)
        cout << " " << i + 1 << ". " << BETS[i] << "\n";
    cout << " 0. Оставить как есть\n";
    int c = readInt("Выбор: ", 0, n);
    if (c != 0) g.bet = BETS[c - 1];
}

// ---------- Слот: игра ----------
void spinDrums(mt19937& rng, int d[3], int delayMs) {
    uniform_int_distribution<int> dist(0, 9);
    cout << "[ ";
    cout.flush();
    for (int i = 0; i < 3; i++) {
        this_thread::sleep_for(chrono::milliseconds(delayMs));
        d[i] = dist(rng);
        cout << d[i] << " ";
        cout.flush();
    }
    cout << "]";
}

SlotOutcome playSpin(mt19937& rng, Game& g, int delayMs) {
    int d[3];
    spinDrums(rng, d, delayMs);
    SlotOutcome o = evalSlot(d, g.bet, g.risk);
    g.coins += o.net;
    if (o.kind == MAXWIN) cout << "  *** MAXWIN *** +" << o.net;
    else if (o.kind == TRIPLE) cout << "  Тройка! +" << o.net;
    else if (o.net > 0) cout << "  Пара +" << o.net;
    else if (o.kind == PAIR && o.net == 0) cout << "  Пара, ставка вернулась";
    else cout << "  -" << g.bet;
    cout << "  | баланс: " << g.coins << "\n";
    return o;
}

void slotSingle(mt19937& rng, Game& g) {
    fixBet(g);
    if (g.coins < g.bet || g.coins == 0) { cout << "Нет монет на ставку.\n"; return; }
    cout << "\n ";
    playSpin(rng, g, 600);
    countBet(rng, g);
    saveGame(g);
}

void slotSeries(mt19937& rng, Game& g) {
    int n = readInt("\nСколько спинов (1-50, 0 - назад): ", 0, 50);
    if (n == 0) return;
    long long result = 0;
    int done = 0;
    for (int i = 1; i <= n; i++) {
        fixBet(g);   // статус мог измениться после смены дня
        if (g.coins < g.bet || g.coins == 0) {
            cout << "Не хватает монет: серия остановлена.\n";
            break;
        }
        cout << " #" << setw(2) << i << "  ";
        result += playSpin(rng, g, 150).net;
        done++;
        countBet(rng, g);
    }
    cout << "\nСпинов: " << done << " | результат на слоте: "
        << (result >= 0 ? "+" : "") << result << "\n";
    saveGame(g);
}

// ---------- Рулетка (европейская, 0-36) ----------
bool isRed(int n) {
    static const int RED[18] = { 1,3,5,7,9,12,14,16,18,19,21,23,25,27,30,32,34,36 };
    for (int r : RED) if (r == n) return true;
    return false;
}

string colorName(int n) {
    if (n == 0) return "зеро";
    return isRed(n) ? "красное" : "чёрное";
}

enum RType { R_RED = 1, R_BLACK, R_EVEN, R_ODD, R_LOW, R_HIGH, R_DOZEN, R_COLUMN, R_STRAIGHT };

struct RBet {
    int type = R_RED;
    int value = 0;
};

string rbetName(const RBet& b) {
    switch (b.type) {
    case R_RED: return "Красное";
    case R_BLACK: return "Чёрное";
    case R_EVEN: return "Чётное";
    case R_ODD: return "Нечётное";
    case R_LOW: return "1-18";
    case R_HIGH: return "19-36";
    case R_DOZEN: return to_string(b.value) + "-я дюжина";
    case R_COLUMN: return to_string(b.value) + "-й столбец";
    default: return "Число " + to_string(b.value);
    }
}

// Множитель чистой прибыли или 0 при проигрыше.
int rbetPayout(const RBet& b, int n) {
    if (b.type == R_STRAIGHT) return n == b.value ? 35 : 0;
    if (n == 0) return 0;
    switch (b.type) {
    case R_RED: return isRed(n) ? 1 : 0;
    case R_BLACK: return !isRed(n) ? 1 : 0;
    case R_EVEN: return n % 2 == 0 ? 1 : 0;
    case R_ODD: return n % 2 == 1 ? 1 : 0;
    case R_LOW: return n <= 18 ? 1 : 0;
    case R_HIGH: return n >= 19 ? 1 : 0;
    case R_DOZEN: return (n - 1) / 12 + 1 == b.value ? 2 : 0;
    default: return (n - 1) % 3 + 1 == b.value ? 2 : 0;   // столбец
    }
}

RBet chooseRBet() {
    cout << "\nТип ставки:\n";
    cout << " 1. Красное (x1)\n 2. Чёрное (x1)\n 3. Чётное (x1)\n 4. Нечётное (x1)\n";
    cout << " 5. 1-18 (x1)\n 6. 19-36 (x1)\n 7. Дюжина (x2)\n 8. Столбец (x2)\n";
    cout << " 9. Конкретное число (x35)\n";
    RBet b;
    b.type = readInt("Выбор: ", 1, 9);
    if (b.type == R_DOZEN) b.value = readInt("Номер дюжины (1-3): ", 1, 3);
    else if (b.type == R_COLUMN) b.value = readInt("Номер столбца (1-3): ", 1, 3);
    else if (b.type == R_STRAIGHT) b.value = readInt("Число (0-36): ", 0, 36);
    return b;
}

int spinRoulette(mt19937& rng) {
    uniform_int_distribution<int> dist(0, 36);
    cout << "\n";
    for (int i = 0; i < 16; i++) {
        cout << "\r  Шарик катится: " << setw(2) << dist(rng) << "   ";
        cout.flush();
        this_thread::sleep_for(chrono::milliseconds(50 + i * 25));
    }
    int result = dist(rng);
    cout << "\r  Выпало: " << setw(2) << result << " (" << colorName(result) << ")      \n\n";
    return result;
}

void rouletteMode(mt19937& rng, Game& g) {
    if (g.coins == 0) { cout << "Нет монет на ставку.\n"; return; }
    cout << "\n============== РУЛЕТКА ==============\n";
    RBet rb = chooseRBet();
    while (g.coins > 0) {
        fixBet(g);
        cout << "\nМонет: " << g.coins << " | ставка: " << g.bet
            << " на «" << rbetName(rb) << "»\n";
        cout << "1. Крутить\n2. Тип ставки\n3. Сумма ставки\n0. Назад\n";
        int a = readInt("Выбор: ", 0, 3);
        if (a == 0) break;
        if (a == 2) { rb = chooseRBet(); continue; }
        if (a == 3) { changeBet(g); saveGame(g); continue; }

        int mult = rbetPayout(rb, spinRoulette(rng));
        if (mult > 0) {
            long long win = static_cast<long long>(g.bet) * mult;
            g.coins += win;
            cout << "Победа! +" << win << " монет\n";
        }
        else {
            g.coins -= g.bet;
            cout << "Проигрыш. -" << g.bet << " монет\n";
        }
        countBet(rng, g);
        saveGame(g);
    }
}
