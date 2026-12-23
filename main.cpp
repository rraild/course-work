#include <iomanip>
#include <iostream>
#include <random>
#include <string>

using namespace std;

struct SessionResult {
    bool success;
    int attempts;
};

struct TestCase {
    string sequence;
    int limit;
    SessionResult expected;
};

struct Statistics {
    int successes = 0;
    int totalAttempts = 0;
};

SessionResult runSession(int limit, double probability, mt19937& generator,
                         const string& sequence = "");
bool checkCounter(mt19937& generator);
Statistics simulate(int sessions, int limit, double probability, mt19937& generator);

int main() {
    mt19937 generator(42);
    if (!checkCounter(generator)) {
        return 1;
    }

    constexpr int ownerSessions = 100'000;
    constexpr int guessSessions = 1'000'000;
    cout << "Цифр\tЛимит\tТочность владельца, %\tВходы, %\tПодборы, %"
            "\tПопыток владельца в среднем\tПопыток подбора в среднем\n";
    cout << fixed << setprecision(6);
    for (int digits : {4, 6}) {
        const double guessProbability = digits == 4 ? 1.0 / 10'000 : 1.0 / 1'000'000;
        for (int limit : {3, 5, 10}) {
            for (int accuracy : {80, 90}) {
                const Statistics owner = simulate(ownerSessions, limit, accuracy / 100.0, generator);
                const Statistics guess = simulate(guessSessions, limit, guessProbability, generator);
                cout << digits << '\t' << limit << '\t' << accuracy << '\t'
                     << 100.0 * owner.successes / ownerSessions << '\t'
                     << 100.0 * guess.successes / guessSessions << '\t'
                     << static_cast<double>(owner.totalAttempts) / ownerSessions << '\t'
                     << static_cast<double>(guess.totalAttempts) / guessSessions << '\n';
            }
        }
    }
}

// Для проверки берём попытки из строки, для эксперимента — из генератора.
SessionResult runSession(int limit, double probability, mt19937& generator,
                         const string& sequence) {
    bernoulli_distribution draw(probability);
    for (int attempt = 1; attempt <= limit; ++attempt) {
        bool correct;
        if (sequence.empty()) {
            correct = draw(generator);
        } else {
            correct = sequence.at(attempt - 1) == '+';
        }
        if (correct) {
            return {true, attempt};
        }
    }
    return {false, limit};
}

bool checkCounter(mt19937& generator) {
    // '+' обозначает правильный ввод, '-' обозначает ошибку.
    const TestCase tests[] = {
        {"+--",         3,  {true, 1}},
        {"-+-",         3,  {true, 2}},
        {"--+",         3,  {true, 3}},
        {"-----+",      5,  {false, 5}},
        {"----------+", 10, {false, 10}},
    };

    bool allPassed = true;
    for (const TestCase& test : tests) {
        SessionResult result = runSession(test.limit, 0, generator, test.sequence);
        bool passed = result.success == test.expected.success
                   && result.attempts == test.expected.attempts;
        cerr << test.sequence << " | лимит " << test.limit << " | "
             << (result.success ? "успех" : "блокировка")
             << " | попыток: " << result.attempts
             << " | " << (passed ? "ОК" : "ОШИБКА") << '\n';
        allPassed = allPassed && passed;
    }
    return allPassed;
}

Statistics simulate(int sessions, int limit, double probability, mt19937& generator) {
    Statistics stats;
    for (int session = 0; session < sessions; ++session) {
        SessionResult result = runSession(limit, probability, generator);
        if (result.success) {
            ++stats.successes;
        }
        stats.totalAttempts += result.attempts;
    }
    return stats;
}
