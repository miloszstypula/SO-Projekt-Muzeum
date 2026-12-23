#include <cstdio>
#include <iostream>
#include <sys/resource.h>
#include <unistd.h>

#include "config.h"
#include "shared_data.h"
#include "validation.h"

int main(int argc, char* argv[]) {
    int capacity = Config::DEFAULT_CAPACITY;
    int visitorCount = Config::DEFAULT_VISITOR_COUNT;

    if (argc > 3 ||
        (argc >= 2 && !parsePositiveInt(argv[1], capacity)) ||
        (argc >= 3 && !parsePositiveInt(argv[2], visitorCount))) {
        std::cerr << "Uzycie: " << argv[0]
                  << " [pojemnosc [liczba_zwiedzajacych]]\n"
                  << "Parametry musza byc dodatnimi liczbami calkowitymi.\n";
        return 1;
    }

    struct rlimit limits {};
    if (getrlimit(RLIMIT_NPROC, &limits) == -1) {
        std::perror("getrlimit");
        return 1;
    }

    const rlim_t plannedProcesses =
        static_cast<rlim_t>(visitorCount) + 1 +
        Config::CASHIER_COUNT + Config::CHECKPOINT_COUNT;

    if (limits.rlim_cur != RLIM_INFINITY &&
        plannedProcesses > limits.rlim_cur) {
        std::cerr << "Planowana liczba procesow przekracza limit uzytkownika.\n";
        return 1;
    }

    MuseumState state {};
    state.capacity = capacity;
    state.admissionOpen = true;

    std::cout << "Systemy Operacyjne - Temat 3: Muzeum\n";
    std::cout << "[DYREKTOR] PID: " << getpid() << '\n';
    std::cout << "[DYREKTOR] Uruchomiono program.\n";
    std::cout << "\nKonfiguracja muzeum:\n";
    std::cout << "Pojemnosc muzeum: " << state.capacity << '\n';
    std::cout << "Liczba zwiedzajacych: " << visitorCount << '\n';
    std::cout << "Liczba stanowisk kontroli: "
              << Config::CHECKPOINT_COUNT << '\n';
    std::cout << "Pojemnosc stanowiska: "
              << Config::CHECKPOINT_CAPACITY << '\n';
    std::cout << "Maksymalna liczba wyprzedzen: "
              << Config::MAX_QUEUE_OVERTAKES << '\n';
    std::cout << "Minimalny wiek bez opiekuna: "
              << Config::MIN_UNACCOMPANIED_AGE << '\n';
    std::cout << "Planowana liczba procesow: " << plannedProcesses << '\n';
    return 0;
}
