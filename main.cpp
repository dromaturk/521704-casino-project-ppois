#include "game.h"
#include "casino.h"
#include "market.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

// ---------- Новая игра ----------
Game newGame() {
    Game g;
    cout << "\nВыберите персонажа:\n";
    for (int i = 0; i < 3; i++)
        cout << " " << i + 1 << ". " << NAMES[i] << " - " << START_COINS[i] << " монет\n";
    g.character = readInt("Ваш выбор: ", 1, 3);
    g.coins = START_COINS[g.character - 1];
    for (int i : START_ITEMS[g.character - 1]) g.owns[i] = true;
    return g;
}

// ---------- Главное меню ----------
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    mt19937 rng(random_device{}());

    Game g;
    bool cont = false;
    if (loadGame(g)) {
        cout << "Найдено сохранение: " << NAMES[g.character - 1]
            << ", день " << g.day << ", монет: " << g.coins << "\n";
        cout << " 1. Продолжить\n 2. Новая игра\n";
        cont = (readInt("Ваш выбор: ", 1, 2) == 1);
    }
    if (!cont) g = newGame();
    if (g.risk < 1) chooseRisk(g);
    saveGame(g);

    while (true) {
        fixBet(g);
        cout << "\n==============================\n";
        int level = statusLevel(g);
        cout << NAMES[g.character - 1] << " | " << STATUS[level].name
            << " | День " << g.day << " (ставок: " << g.betsToday << "/" << BETS_PER_DAY << ")\n";
        cout << "Монет: " << g.coins << " | Кредит: " << g.debt << "\n";
        cout << "Ставка: " << g.bet << " (макс. " << STATUS[level].maxBet
            << ") | Риск: " << PAY[g.risk - 1].name << "\n";
        if (level < 3)
            cout << "До статуса «" << STATUS[level + 1].name << "»: " << STATUS[level + 1].need << "\n";
        if (g.coins == 0)
            cout << "Монет нет: поработайте, идите в ломбард или возьмите кредит.\n";
        cout << " 1. Слот: 1 спин\n 2. Слот: серия\n 3. Рулетка\n";
        cout << " 4. Ставка\n 5. Уровень риска\n 6. Рынок\n 7. Кредит\n";
        cout << " 8. Отработать смену (+" << SALARY << ", проходит день)\n";
        cout << " 9. Новая игра\n10. Ломбард\n 0. Сохранить и выйти\n";

        switch (readInt("Ваш выбор: ", 0, 10)) {
        case 0:
            saveGame(g);
            cout << "Игра сохранена. До встречи!\n";
            return 0;
        case 1: slotSingle(rng, g); break;
        case 2: slotSeries(rng, g); break;
        case 3: rouletteMode(rng, g); break;
        case 4: changeBet(g); break;
        case 5: chooseRisk(g); break;
        case 6: market(g); break;
        case 7: bank(g); break;
        case 10: pawnShop(g); break;
        case 8:
            g.coins += SALARY;
            cout << "Смена отработана: +" << SALARY << " монет.\n";
            endDay(rng, g);
            break;
        case 9:
            if (readInt("Стереть прогресс? 1 - да, 0 - нет: ", 0, 1) == 1) {
                g = newGame();
                chooseRisk(g);
            }
            break;
        }
        saveGame(g);
    }
}
