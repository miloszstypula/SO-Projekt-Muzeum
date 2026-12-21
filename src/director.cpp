#include <iostream>
#include <unistd.h>
#include "config.h"

int main() {
    std::cout << "Systemy Operacyjne - Temat 3: Muzeum\n";
    std::cout << "[DYREKTOR] PID: " << getpid() << '\n';
    std::cout << "[DYREKTOR] Uruchomiono program.\n";

    std::cout << "\nKonfiguracja muzeum:\n";
    std::cout << "Liczba stanowisk kontroli: "
              << Config::CHECKPOINT_COUNT << '\n';
    std::cout << "Pojemnosc stanowiska: "
              << Config::CHECKPOINT_CAPACITY << '\n';
    std::cout << "Maksymalna liczba wyprzedzen: "
              << Config::MAX_QUEUE_OVERTAKES << '\n';
    std::cout << "Minimalny wiek bez opiekuna: "
              << Config::MIN_UNACCOMPANIED_AGE << '\n';

    return 0;
}
