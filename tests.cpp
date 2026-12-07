// Тесты казино на Catch2 v3.
// Исходники подключаются прямо сюда (чтобы видеть внутренние функции без
// правки кода), поэтому отдельно компилировать их НЕ нужно.
#include <catch2/catch_all.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

// main() игры переименовываем. Он идёт первым: windows.h должен быть до using namespace std
#define main casino_main
#include "main.cpp"
#undef main

struct InputClosed {};                      // вместо exit(0) при конце ввода
#define exit(code) throw InputClosed{}
#include "input.cpp"
#undef exit

#define sleep_for(duration) get_id()        // без задержек анимации
#include "casino.cpp"
#undef sleep_for

#include "market.cpp"
#include "save.cpp"

namespace fs = std::filesystem;

// Подменяет ввод/вывод и уводит save.txt во временную папку,
// чтобы тесты не затёрли настоящее сохранение.
struct Env {
    fs::path old = fs::current_path();
    fs::path dir = fs::temp_directory_path() /
        ("casino_test_" + to_string(chrono::steady_clock::now().time_since_epoch().count()));
    istringstream in;
    ostringstream out;
    streambuf* oldIn;
    streambuf* oldOut;
    explicit Env(const string& input = "") : in(input) {
        fs::create_directories(dir);
        fs::current_path(dir);
        oldIn = cin.rdbuf(in.rdbuf());
        oldOut = cout.rdbuf(out.rdbuf());
        cin.clear();
    }
    ~Env() {
        cin.rdbuf(oldIn);
        cout.rdbuf(oldOut);
        cin.clear();
        error_code ec;
        fs::current_path(old, ec);
        fs::remove_all(dir, ec);
    }
    bool printed(const string& s) const { return out.str().find(s) != string::npos; }
};

Game player(long long coins, initializer_list<int> items = {}) {
    Game g;
    g.character = 1;
    g.coins = coins;
    g.risk = 2;
    for (int i : items) g.owns[i] = true;
    return g;
}

// ---------- Подбор seed (работает с любой стандартной библиотекой) ----------
template <class Pred>
unsigned findSeed(Pred pred) {
    for (unsigned s = 0; s < 1000000; s++) {
        mt19937 r(s);
        if (pred(r)) return s;
    }
    throw runtime_error("seed not found");
}

unsigned slotSeed(Kind kind) {
    return findSeed([kind](mt19937& r) {
        uniform_int_distribution<int> dist(0, 9);
        int d[3];
        for (int& x : d) x = dist(r);
        return evalSlot(d, 1, 2).kind == kind;
    });
}

unsigned rouletteSeed(int wanted) {
    return findSeed([wanted](mt19937& r) {
        uniform_int_distribution<int> dist(0, 36);
        for (int i = 0; i < 16; i++) dist(r);
        return dist(r) == wanted;
    });
}

// kind: 0..3 - тип события, -1 - события нет
unsigned eventSeed(int kind) {
    return findSeed([kind](mt19937& r) {
        bool happens = uniform_int_distribution<int>(1, 100)(r) <= 15;
        if (kind < 0) return !happens;
        return happens && uniform_int_distribution<int>(0, 3)(r) == kind;
    });
}

// ================= Ввод =================
TEST_CASE("Ввод: повторяет запрос до корректного числа", "[input]") {
    Env env("abc\n\n12x\n99\n999999999999999999999\n5\n");
    REQUIRE(readInt("? ", 1, 10) == 5);
    REQUIRE(env.printed("Некорректный ввод"));
}

TEST_CASE("Ввод: границы диапазона и конец потока", "[input]") {
    Env env("1\n10\n");
    REQUIRE(readLL("? ", 1, 10) == 1);
    REQUIRE(readLL("? ", 1, 10) == 10);
    REQUIRE_THROWS_AS(readLL("? ", 1, 10), InputClosed);
}

// ================= Слот =================
TEST_CASE("Слот: выплаты по всем комбинациям", "[slot]") {
    const int none[3] = { 1, 2, 3 }, zeros[3] = { 0, 0, 0 }, sevens[3] = { 7, 7, 7 };
    const int pairs[3][3] = { {4, 4, 1}, {1, 4, 4}, {4, 1, 4} };
    for (int risk = 1; risk <= RISK_COUNT; risk++) {
        const PayTable& p = PAY[risk - 1];
        CHECK(evalSlot(none, 10, risk).kind == LOSE);
        CHECK(evalSlot(none, 10, risk).net == -10);
        CHECK(evalSlot(zeros, 10, risk).kind == MAXWIN);
        CHECK(evalSlot(zeros, 10, risk).net == 10LL * p.max - 10);
        CHECK(evalSlot(sevens, 10, risk).kind == TRIPLE);
        CHECK(evalSlot(sevens, 10, risk).net == 10LL * p.triple - 10);
        for (const auto& d : pairs) {
            CHECK(evalSlot(d, 10, risk).kind == PAIR);
            CHECK(evalSlot(d, 10, risk).net == 10LL * p.pair - 10);
        }
    }
}

TEST_CASE("Слот: теоретический RTP", "[slot]") {
    CHECK(theoreticalRTP(1) == Catch::Approx(0.951));
    CHECK(theoreticalRTP(2) == Catch::Approx(0.950));
    CHECK(theoreticalRTP(3) == Catch::Approx(0.950));
    CHECK(theoreticalRTP(4) == Catch::Approx(0.950));
}

TEST_CASE("Слот: спин меняет баланс и печатает результат", "[slot]") {
    Env env;
    auto spin = [](Kind kind, int risk) {
        mt19937 rng(slotSeed(kind));
        Game g = player(100);
        g.bet = 10;
        g.risk = risk;
        SlotOutcome o = playSpin(rng, g, 0);
        CHECK(o.kind == kind);
        CHECK(g.coins == 100 + o.net);
    };
    spin(MAXWIN, 2);
    spin(TRIPLE, 2);
    spin(PAIR, 2);
    spin(PAIR, 3);
    spin(PAIR, 4);
    spin(LOSE, 2);
    CHECK(env.printed("MAXWIN"));
    CHECK(env.printed("Тройка!"));
    CHECK(env.printed("Пара +"));
    CHECK(env.printed("ставка вернулась"));
}

TEST_CASE("Слот: один спин", "[slot]") {
    Env env;
    mt19937 rng(1);
    Game broke = player(0);
    slotSingle(rng, broke);
    CHECK(env.printed("Нет монет"));
    CHECK(broke.betsToday == 0);

    Game g = player(100);
    slotSingle(rng, g);
    CHECK(g.betsToday == 1);
    CHECK(fs::exists(SAVE_FILE));
}

TEST_CASE("Слот: серия спинов", "[slot]") {
    Env env("0\n3\n5\n");
    mt19937 rng(1);
    Game g = player(1000);
    slotSeries(rng, g);             // отмена
    CHECK(g.betsToday == 0);
    slotSeries(rng, g);             // 3 спина
    CHECK(g.betsToday == 3);
    CHECK(env.printed("Спинов: 3"));

    Game broke = player(0);
    slotSeries(rng, broke);
    CHECK(env.printed("серия остановлена"));
}

// ================= Ставка и риск =================
TEST_CASE("Риск: выбор уровня", "[bet]") {
    Env env("3\n");
    Game g;
    chooseRisk(g);
    CHECK(g.risk == 3);
    CHECK(env.printed("RTP"));
}

TEST_CASE("Ставка: лимит и автоматическое снижение", "[bet]") {
    Env env;
    CHECK(betCap(player(5)) == 5);
    CHECK(betCap(player(1000)) == 10);

    Game g = player(1000);
    g.bet = 100;
    fixBet(g);
    CHECK(g.bet == 10);

    Game poor = player(5);
    poor.bet = 10;
    fixBet(poor);
    CHECK(poor.bet == 1);

    Game broke = player(0);
    broke.bet = 10;
    fixBet(broke);
    CHECK(broke.bet == 10);
}

TEST_CASE("Ставка: ручная смена", "[bet]") {
    Env env("2\n0\n");
    Game g = player(1000);
    changeBet(g);
    CHECK(g.bet == 10);
    changeBet(g);
    CHECK(g.bet == 10);
}

// ================= Рулетка =================
TEST_CASE("Рулетка: цвета", "[roulette]") {
    int red = 0;
    for (int n = 0; n <= 36; n++) red += isRed(n);
    CHECK(red == 18);
    CHECK(colorName(0) == "зеро");
    CHECK(colorName(1) == "красное");
    CHECK(colorName(2) == "чёрное");
}

TEST_CASE("Рулетка: преимущество казино одинаково у всех ставок", "[roulette]") {
    for (int type = R_RED; type <= R_STRAIGHT; type++) {
        RBet b;
        b.type = type;
        b.value = (type == R_STRAIGHT) ? 17 : 2;
        int total = 0;
        for (int n = 0; n <= 36; n++) {
            int m = rbetPayout(b, n);
            total += m > 0 ? m : -1;
        }
        INFO("тип ставки " << type);
        CHECK(total == -1);
        CHECK_FALSE(rbetName(b).empty());
    }
}

TEST_CASE("Рулетка: конкретные выигрыши", "[roulette]") {
    CHECK(rbetPayout({ R_STRAIGHT, 0 }, 0) == 35);
    CHECK(rbetPayout({ R_RED, 0 }, 0) == 0);
    CHECK(rbetPayout({ R_DOZEN, 1 }, 12) == 2);
    CHECK(rbetPayout({ R_DOZEN, 2 }, 13) == 2);
    CHECK(rbetPayout({ R_COLUMN, 3 }, 36) == 2);
    CHECK(rbetPayout({ R_LOW, 0 }, 18) == 1);
    CHECK(rbetPayout({ R_HIGH, 0 }, 19) == 1);
}

TEST_CASE("Рулетка: выбор типа ставки", "[roulette]") {
    Env env("7\n2\n8\n3\n9\n36\n1\n");
    RBet d = chooseRBet();
    CHECK(d.type == R_DOZEN);
    CHECK(d.value == 2);
    RBet c = chooseRBet();
    CHECK(c.type == R_COLUMN);
    CHECK(c.value == 3);
    RBet s = chooseRBet();
    CHECK(s.type == R_STRAIGHT);
    CHECK(s.value == 36);
    CHECK(chooseRBet().type == R_RED);
}

TEST_CASE("Рулетка: победа и проигрыш", "[roulette]") {
    Env env("1\n1\n0\n");             // красное, крутить, назад
    Game g = player(100);
    g.bet = 10;
    SECTION("победа") {
        mt19937 rng(rouletteSeed(1));
        rouletteMode(rng, g);
        CHECK(g.coins == 110);
    }
    SECTION("проигрыш") {
        mt19937 rng(rouletteSeed(0));
        rouletteMode(rng, g);
        CHECK(g.coins == 90);
    }
    CHECK(g.betsToday == 1);
}

TEST_CASE("Рулетка: меню и пустой баланс", "[roulette]") {
    Env env("1\n2\n2\n3\n2\n0\n");
    mt19937 rng(1);
    Game g = player(100);
    rouletteMode(rng, g);
    CHECK(g.bet == 10);
    CHECK(env.printed("Чёрное"));

    Game broke = player(0);
    rouletteMode(rng, broke);
    CHECK(env.printed("Нет монет"));
}

// ================= Имущество и статус =================
TEST_CASE("Имущество: цены и заложенные вещи", "[market]") {
    Game g = player(0, { 5 });
    CHECK(marketPrice(g, 5) == 100);
    CHECK(sellPrice(g, 5) == 60);
    CHECK(assetsValue(g) == 60);
    g.factor[5] = 125;
    CHECK(marketPrice(g, 5) == 125);
    CHECK(sellPrice(g, 5) == 75);
    g.pawnDays[5] = 3;
    CHECK_FALSE(has(g, 5));
    CHECK(assetsValue(g) == 0);
}

TEST_CASE("Статус: уровни и лимит кредита", "[market]") {
    CHECK(statusLevel(player(0)) == 0);
    CHECK(statusLevel(player(0, { 14 })) == 1);
    CHECK(statusLevel(player(0, { 19 })) == 1);
    CHECK(statusLevel(player(0, { 15 })) == 1);
    CHECK(statusLevel(player(0, { 18, 15 })) == 2);
    CHECK(statusLevel(player(0, { 19, 22 })) == 3);
    CHECK(creditLimit(player(0)) == 100);
    CHECK(creditLimit(player(0, { 14 })) == 500 + 540 / 4);
}

// ================= Рынок =================
TEST_CASE("Рынок: покупка", "[market]") {
    // купить тостер, повторно, слишком дорогое, отмена, выход
    Env env("1\n1\n1\n1\n1\n30\n1\n0\n0\n");
    Game g = player(100);
    market(g);
    CHECK(g.owns[0]);
    CHECK(g.coins == 85);
    CHECK(env.printed("уже есть"));
    CHECK(env.printed("Недостаточно монет"));
}

TEST_CASE("Рынок: продажа и инвентарь", "[market]") {
    // инвентарь, продать холодильник, продать чужое, отмена, выход
    Env env("3\n2\n6\n2\n30\n2\n0\n0\n");
    Game g = player(0, { 5, 0 });
    g.pawnDays[0] = 2;
    market(g);
    CHECK_FALSE(g.owns[5]);
    CHECK(g.coins == 60);
    CHECK(env.printed("[в ломбарде]"));
    CHECK(env.printed("Этой вещи у вас нет"));
}

TEST_CASE("Рынок: пустой инвентарь", "[market]") {
    Env env("3\n0\n");
    Game g = player(0);
    market(g);
    CHECK(env.printed("нет имущества"));
}

// ================= Ломбард =================
TEST_CASE("Ломбард: заложить и выкупить", "[pawn]") {
    Env env("1\n6\n2\n6\n0\n");
    Game g = player(100, { 5 });
    pawnShop(g);
    CHECK(g.coins == 90);            // +50 и -60
    CHECK(g.owns[5]);
    CHECK(g.pawnDays[5] == 0);
    CHECK(g.pawnCost[5] == 0);
}

TEST_CASE("Ломбард: ошибки", "[pawn]") {
    // нечего выкупать; заложить; отмена; чужая вещь; выкуп не той; нет денег
    Env env("2\n1\n6\n1\n0\n1\n30\n2\n1\n2\n6\n0\n");
    Game g = player(0, { 5, 0 });
    pawnShop(g);
    CHECK(g.pawnDays[5] == 7);
    CHECK(g.pawnCost[5] == 60);
    CHECK(g.coins == 50);
    CHECK(env.printed("Нечего."));
    CHECK(env.printed("заложить нельзя"));
    CHECK(env.printed("нет в ломбарде"));
    CHECK(env.printed("Не хватает монет"));
}

TEST_CASE("Ломбард: истечение срока", "[pawn]") {
    Env env;
    Game g = player(0, { 5, 0 });
    g.pawnDays[5] = 1;
    g.pawnCost[5] = 60;
    g.pawnDays[0] = 2;
    tickPawn(g);
    CHECK_FALSE(g.owns[5]);
    CHECK(g.pawnCost[5] == 0);
    CHECK(g.pawnDays[0] == 1);
    CHECK(env.printed("последний день"));
}

// ================= Банк =================
TEST_CASE("Банк: оформление на все сроки", "[bank]") {
    struct Case { int term; long long debt, payment; };
    for (Case c : { Case{1, 120, 24}, Case{2, 140, 14}, Case{3, 180, 9} }) {
        Env env("100\n" + to_string(c.term) + "\n1\n");
        Game g = player(0);
        bank(g);
        CHECK(g.coins == 100);
        CHECK(g.debt == c.debt);
        CHECK(g.payment == c.payment);
    }
}

TEST_CASE("Банк: отмена на каждом шаге", "[bank]") {
    Env env("0\n100\n0\n100\n1\n0\n");
    Game g = player(0);
    bank(g);
    bank(g);
    bank(g);
    CHECK(g.coins == 0);
    CHECK(g.debt == 0);
}

TEST_CASE("Банк: досрочное погашение", "[bank]") {
    Env env("40\n80\n");
    Game g = player(200);
    g.debt = 120;
    g.payment = 24;
    g.missed = 1;
    bank(g);
    CHECK(g.debt == 80);
    bank(g);
    CHECK(g.debt == 0);
    CHECK(g.payment == 0);
    CHECK(g.missed == 0);
    CHECK(g.coins == 80);

    Game broke = player(0);
    broke.debt = 10;
    bank(broke);
    CHECK(env.printed("Гасить нечем"));
}

TEST_CASE("Кредит: платёж и закрытие", "[bank]") {
    Env env;
    Game g = player(50);
    payCredit(g);                    // долга нет
    CHECK(g.coins == 50);
    g.debt = 30;
    g.payment = 20;
    payCredit(g);
    CHECK(g.debt == 10);
    payCredit(g);
    CHECK(g.debt == 0);
    CHECK(g.payment == 0);
    CHECK(g.coins == 20);
}

TEST_CASE("Кредит: просрочка со штрафом и без", "[bank]") {
    Env env;
    Game g = player(0, { 0 });
    g.debt = 100;
    g.payment = 20;
    payCredit(g);
    CHECK(g.debt == 102);
    CHECK(g.missed == 1);

    Game empty = player(0);
    empty.debt = 100;
    empty.payment = 20;
    payCredit(empty);
    CHECK(empty.debt == 100);
    CHECK(empty.missed == 0);
}

TEST_CASE("Кредит: коллекторы забирают самое дорогое", "[bank]") {
    Env env;
    Game g = player(0, { 0, 5 });
    g.debt = 50;
    g.payment = 20;
    g.missed = 2;
    payCredit(g);
    CHECK_FALSE(g.owns[5]);
    CHECK(g.owns[0]);
    CHECK(g.debt == 0);
    CHECK(g.coins == 8);

    Game big = player(0, { 0, 5 });
    big.debt = 1000;
    collectDebt(big);
    CHECK(big.debt == 931);
    CHECK_FALSE(big.owns[0]);
}

// ================= Дни и события =================
TEST_CASE("Цены не выходят за границы", "[day]") {
    Game g;
    shiftPrice(g, 0, 1000);
    CHECK(g.factor[0] == PRICE_MAX);
    shiftPrice(g, 0, -1000);
    CHECK(g.factor[0] == PRICE_MIN);
}

TEST_CASE("Случайные события", "[day]") {
    Env env;
    Game g = player(1000, { 5 });
    auto run = [&g](int kind) {
        mt19937 rng(eventSeed(kind));
        randomEvent(rng, g);
    };
    run(-1);
    CHECK(g.coins == 1000);
    run(0);
    CHECK(g.factor[19] == 120);
    run(1);
    CHECK(g.factor[19] == 100);
    run(2);
    CHECK(g.coins >= 1020);
    CHECK(g.coins <= 1100);
    long long before = g.coins;
    run(3);
    CHECK(g.coins == before - 3);

    Game empty = player(10);
    mt19937 rng(eventSeed(3));
    randomEvent(rng, empty);
    CHECK(empty.coins == 10);
}

TEST_CASE("Смена дня после 10 ставок", "[day]") {
    Env env;
    mt19937 rng(1);
    Game g = player(100);
    for (int i = 0; i < BETS_PER_DAY - 1; i++) countBet(rng, g);
    CHECK(g.day == 1);
    countBet(rng, g);
    CHECK(g.day == 2);
    CHECK(g.betsToday == 0);
    for (int f : g.factor) {
        CHECK(f >= PRICE_MIN);
        CHECK(f <= PRICE_MAX);
    }
}

// ================= Сохранение =================
TEST_CASE("Сохранение: все поля восстанавливаются", "[save]") {
    Env env;
    Game g = player(1234, { 5, 19 });
    g.character = 3;
    g.bet = 100;
    g.risk = 4;
    g.day = 7;
    g.debt = 500;
    g.payment = 50;
    g.missed = 2;
    g.betsToday = 4;
    g.factor[3] = 111;
    g.pawnDays[5] = 3;
    g.pawnCost[5] = 60;
    saveGame(g);
    Game t;
    REQUIRE(loadGame(t));
    CHECK(t.character == 3);
    CHECK(t.coins == 1234);
    CHECK(t.bet == 100);
    CHECK(t.risk == 4);
    CHECK(t.day == 7);
    CHECK(t.debt == 500);
    CHECK(t.payment == 50);
    CHECK(t.missed == 2);
    CHECK(t.betsToday == 4);
    CHECK(t.factor[3] == 111);
    CHECK(t.owns[19]);
    CHECK_FALSE(t.owns[0]);
    CHECK(t.pawnDays[5] == 3);
    CHECK(t.pawnCost[5] == 60);
}

TEST_CASE("Загрузка: нет файла или он испорчен", "[save]") {
    Env env;
    Game g;
    CHECK_FALSE(loadGame(g));
    for (const char* text : { "мусор", "0 100", "4 100", "1 -5" }) {
        ofstream(SAVE_FILE) << text;
        INFO(text);
        CHECK_FALSE(loadGame(g));
    }
}

TEST_CASE("Загрузка: старые форматы и некорректные значения", "[save]") {
    Env env;
    Game g;
    ofstream(SAVE_FILE) << "1 100";
    REQUIRE(loadGame(g));
    CHECK(g.owns[9]);                // выданы стартовые вещи
    CHECK(g.risk == 0);

    ostringstream s;
    s << "2 100\n";
    for (int i = 0; i < ITEM_COUNT; i++) s << "0 ";
    s << "\n7 9\n-3 95 50 0\n";
    for (int i = 0; i < ITEM_COUNT; i++) s << "500 ";
    ofstream(SAVE_FILE) << s.str();
    REQUIRE(loadGame(g));
    CHECK(g.bet == 1);               // ставки 7 не существует
    CHECK(g.risk == RISK_COUNT);
    CHECK(g.day == 1);
    CHECK(g.betsToday == BETS_PER_DAY - 1);
    CHECK(g.factor[0] == PRICE_MAX);
    CHECK(g.payment == 10);          // (95 + 9) / 10
}

// ================= Новая игра и главное меню =================
TEST_CASE("Новая игра: все персонажи", "[main]") {
    for (int c = 1; c <= 3; c++) {
        Env env(to_string(c) + "\n");
        Game g = newGame();
        CHECK(g.coins == START_COINS[c - 1]);
        for (int i : START_ITEMS[c - 1]) CHECK(g.owns[i]);
    }
}

TEST_CASE("Главное меню: новая игра и все пункты", "[main]") {
    Env env(
        "2\n2\n"            // персонаж, риск
        "1\n"               // слот
        "2\n0\n"            // серия, назад
        "3\n1\n0\n"         // рулетка, назад
        "4\n0\n5\n1\n"      // ставка, риск
        "6\n0\n7\n0\n10\n0\n"  // рынок, кредит, ломбард
        "8\n"               // смена
        "9\n0\n"            // новая игра: нет
        "9\n1\n1\n3\n"      // новая игра: да
        "0\n");
    REQUIRE(casino_main() == 0);
    Game g;
    REQUIRE(loadGame(g));
    CHECK(g.character == 1);
    CHECK(g.risk == 3);
    CHECK(env.printed("Смена отработана"));
    CHECK(env.printed("Игра сохранена"));
}

TEST_CASE("Главное меню: продолжить сохранение", "[main]") {
    Env env("1\n0\n");
    saveGame(player(0));
    REQUIRE(casino_main() == 0);
    CHECK(env.printed("Найдено сохранение"));
    CHECK(env.printed("Монет нет"));
}
