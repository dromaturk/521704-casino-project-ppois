#include <iomanip>
#include <thread>
#include <chrono>
#include "casino.h"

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
// Самая большая доступная ставка.
long long betCap(const Game& g) {
    return g.coins;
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
    cout << "\nТекущая ставка: " << g.bet << "\n";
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
    saveGame(g);
}

void slotSeries(mt19937& rng, Game& g) {
    int n = readInt("\nСколько спинов (1-50, 0 - назад): ", 0, 50);
    if (n == 0) return;
    long long result = 0;
    int done = 0;
    for (int i = 1; i <= n; i++) {
        fixBet(g);
        if (g.coins < g.bet || g.coins == 0) {
            cout << "Не хватает монет: серия остановлена.\n";
            break;
        }
        cout << " #" << setw(2) << i << "  ";
        result += playSpin(rng, g, 150).net;
        done++;
    }
    cout << "\nСпинов: " << done << " | результат на слоте: "
        << (result >= 0 ? "+" : "") << result << "\n";
    saveGame(g);
}
