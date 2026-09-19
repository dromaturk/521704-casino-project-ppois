#include <iomanip>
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
