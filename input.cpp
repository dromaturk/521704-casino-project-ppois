#include "game.h"

// ---------- Ввод ----------
long long readLL(const string& prompt, long long lo, long long hi) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) exit(0);
        try {
            size_t pos;
            long long v = stoll(line, &pos);
            if (pos == line.size() && v >= lo && v <= hi) return v;
        }
        catch (...) {}
        cout << "Некорректный ввод. Введите число от " << lo << " до " << hi << ".\n";
    }
}

int readInt(const string& prompt, int lo, int hi) {
    return static_cast<int>(readLL(prompt, lo, hi));
}
