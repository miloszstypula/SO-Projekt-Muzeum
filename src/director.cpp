#include <chrono>
#include <cstdio>
#include <iostream>
#include <set>
#include <string>
#include <vector>
#include <sys/resource.h>
#include <sys/select.h>
#include <unistd.h>

#include "config.h"
#include "shared_data.h"
#include "validation.h"
#include "process_utils.h"
#include "shared_memory.h"
#include "semaphore_utils.h"
#include "message_queue.h"
#include "signal_utils.h"
#include "log_utils.h"

namespace {
    constexpr int MAX_TEST_VISITORS = 50;

    struct DirectorLogger {
        const std::string& path;
        bool ok = true;

        void write(const std::string& event) {
            if (ok && !appendLog(path, "DYREKTOR", event)) {
                ok = false;
            }
        }
    };

    bool receiveRegistrations(
        int msgid, const std::vector<pid_t>& children,
        int visitorCount, int& received) {

        constexpr std::size_t staffCount =
            Config::CASHIER_COUNT + Config::CHECKPOINT_COUNT;

        std::set<pid_t> pendingVisitors;

        for (std::size_t i = staffCount; i < children.size(); ++i) {
            pendingVisitors.insert(children[i]);
        }

        std::vector<bool> seenNumbers(
            static_cast<std::size_t>(visitorCount) + 1, false);

        received = 0;

        while (true) {
            MuseumMessage message {};

            const ReceiveResult result =
                receiveMessage(msgid, message, 0, IPC_NOWAIT);

            if (result == ReceiveResult::Empty) {
                return pendingVisitors.empty() &&
                       received == visitorCount;
            }

            if (result == ReceiveResult::Error) {
                return false;
            }

            const int number = message.payload.value;

            if (message.type != MessageType::VISITOR_REGISTRATION ||
                number < 1 || number > visitorCount ||
                seenNumbers[number] ||
                pendingVisitors.erase(message.payload.senderPid) != 1) {
                std::cerr << "Nieprawidlowy komunikat rejestracji.\n";
                return false;
            }

            seenNumbers[number] = true;
            ++received;
        }
    }

    bool signalChildren(const std::set<pid_t>& pending,
                        int signum) {
        bool ok = true;

        for (const pid_t pid : pending) {
            if (kill(pid, signum) == -1 && errno != ESRCH) {
                std::perror("kill");
                ok = false;
            }
        }

        return ok;
    }

    bool waitForChildren(const std::vector<pid_t>& children,
                         const sigset_t& waitMask, bool startedAll,
                         std::size_t& successful, DirectorLogger& logger) {
        using namespace SimulationSignals;
        using Clock = std::chrono::steady_clock;

        std::set<pid_t> pending(children.begin(), children.end());

        bool ok = startedAll && logger.ok;
        bool stopping = false;
        bool forced = false;

        Clock::time_point deadline {};

        while (!pending.empty()) {
            if (!observePendingTermination() || !logger.ok) {
                ok = false;
            }

            if (!stopping && (!ok || terminationSignal != 0)) {
                stopping = true;

                std::cout
                    << "[DYREKTOR] Zatrzymywanie procesow potomnych.\n";

                logger.write("Zatrzymywanie procesow potomnych.");

                if (!signalChildren(pending, SIGTERM)) {
                    ok = false;
                }

                deadline = Clock::now() + std::chrono::seconds(2);
            }

            if (stopping && !forced && Clock::now() >= deadline) {
                forced = true;

                std::cout
                    << "[DYREKTOR] Wymuszone zakonczenie procesow.\n";

                logger.write("Wymuszone zakonczenie procesow.");

                if (!signalChildren(pending, SIGKILL)) {
                    ok = false;
                }
            }

            int status = 0;
            pid_t pid;

            do {
                pid = waitpid(-1, &status, forced ? 0 : WNOHANG);
            } while (pid == -1 && errno == EINTR);

            if (pid == -1) {
                std::perror("waitpid");
                return false;
            }

            if (pid > 0) {
                if (pending.erase(pid) != 1) {
                    std::cerr << "Nieznany proces potomny.\n";
                    ok = false;
                    continue;
                }

                std::string statusEvent =
                    "Proces " + std::to_string(pid);

                if (WIFEXITED(status)) {
                    statusEvent += " zakonczyl sie kodem " +
                        std::to_string(WEXITSTATUS(status));
                } else if (WIFSIGNALED(status)) {
                    statusEvent += " zakonczony sygnalem " +
                        std::to_string(WTERMSIG(status));
                }

                logger.write(statusEvent);

                if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                    ++successful;
                } else {
                    ok = false;

                    if (WIFEXITED(status)) {
                        std::cerr << "Proces " << pid
                                  << " zakonczyl sie kodem "
                                  << WEXITSTATUS(status) << '\n';
                    } else if (WIFSIGNALED(status)) {
                        std::cerr << "Proces " << pid
                                  << " zakonczony sygnalem "
                                  << WTERMSIG(status) << '\n';
                    }
                }

                continue;
            }

            if (!stopping) {
                if (!suspendForSignal(waitMask)) {
                    ok = false;
                }
            } else {
                const auto remaining =
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        deadline - Clock::now());

                if (remaining.count() <= 0) {
                    continue;
                }

                struct timespec timeout {
                    static_cast<time_t>(
                        remaining.count() / 1000000000LL),
                    static_cast<long>(
                        remaining.count() % 1000000000LL)
                };

                if (pselect(0, nullptr, nullptr, nullptr,
                            &timeout, &waitMask) == -1 &&
                    errno != EINTR) {
                    std::perror("pselect");
                    ok = false;
                    deadline = Clock::now();
                }
            }
        }

        return ok;
    }

    bool launchGroup(const char* path, int count, const char* shmidArg,
                     const char* semidArg, const char* msgidArg,
                     DirectorLogger& logger,
                     std::vector<pid_t>& children) {
        for (int i = 0; i < count; ++i) {
            if (!SimulationSignals::observePendingTermination() ||
                SimulationSignals::terminationSignal != 0) {
                return false;
            }

            const pid_t pid = launchProcess(path, shmidArg, semidArg, msgidArg,
                              logger.path.c_str());

            if (pid == -1) {
                logger.write("Blad tworzenia procesu potomnego.");
                return false;
            }

            children.push_back(pid);

            logger.write(
                "Uruchomiono proces: " + std::string(path) +
                ", PID: " + std::to_string(pid));

            if (!logger.ok) {
                return false;
            }
        }

        return true;
    }
}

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

    if (visitorCount > MAX_TEST_VISITORS) {
        std::cerr << "Na etapie testowym limit zwiedzajacych wynosi "
                  << MAX_TEST_VISITORS << ".\n";
        return 1;
    }

    sigset_t waitMask {};

    if (!SimulationSignals::initializeDirectorSignals(waitMask)) {
        return 1;
    }

    std::vector<pid_t> children;
    children.reserve(static_cast<std::size_t>(plannedProcesses - 1));

    std::string logPath;

    if (!createLogFile("logs", logPath)) {
        return 1;
    }

    DirectorLogger logger {logPath};

    logger.write("Uruchomiono program.");

    if (!logger.ok) {
        return 1;
    }

    std::cout << "[DYREKTOR] LOG: " << logPath << std::endl;

    int shmid = -1;
    MuseumState* state = createMuseumState(capacity, shmid);
    if (state == nullptr) {
        logger.write("Blad tworzenia pamieci dzielonej.");
        return 1;
    }

    const std::string shmidArg = std::to_string(shmid);

    const int semid = createMutexSemaphore();
    if (semid == -1) {
        logger.write("Blad tworzenia semafora.");
        detachSharedMemory(state);
        return 1;
    }

    const std::string semidArg = std::to_string(semid);

    const int msgid = createMessageQueue();

    if (msgid == -1) {
        logger.write("Blad tworzenia kolejki komunikatow.");
        removeSemaphore(semid);
        detachSharedMemory(state);
        return 1;
    }

    const std::string msgidArg = std::to_string(msgid);

    std::cout << "Systemy Operacyjne - Temat 3: Muzeum\n";
    std::cout << "[DYREKTOR] PID: " << getpid() << '\n';
    std::cout << "[DYREKTOR] Uruchomiono program.\n";
    std::cout << "\nKonfiguracja muzeum:\n";
    std::cout << "Pojemnosc muzeum: " << state->capacity << '\n';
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
    std::cout << "[DYREKTOR] SHMID: " << shmid << '\n';
    std::cout << "[DYREKTOR] SEMID: " << semid << '\n';
    std::cout << "[DYREKTOR] MSGID: " << msgid << '\n';
    std::cout << std::flush;

    logger.write(
        "Konfiguracja: pojemnosc " + std::to_string(capacity) +
        ", zwiedzajacy: " + std::to_string(visitorCount));

    logger.write(
        "Utworzono IPC: SHMID: " + std::to_string(shmid) +
        ", SEMID: " + std::to_string(semid) +
        ", MSGID: " + std::to_string(msgid));

    const bool startedAll = logger.ok &&
        launchGroup("./bin/cashier", Config::CASHIER_COUNT, shmidArg.c_str(), semidArg.c_str(), msgidArg.c_str(), logger, children) &&
        launchGroup("./bin/technician", Config::CHECKPOINT_COUNT, shmidArg.c_str(), semidArg.c_str(), msgidArg.c_str(), logger, children) &&
        launchGroup("./bin/visitor", visitorCount, shmidArg.c_str(), semidArg.c_str(), msgidArg.c_str(), logger, children);

    std::size_t successful = 0;

    const bool childrenOk =
        waitForChildren(children, waitMask, startedAll, successful, logger);

    std::cout << "[DYREKTOR] Utworzone procesy potomne: "
              << children.size() << '\n';
    std::cout << "[DYREKTOR] Poprawnie zakonczone procesy potomne: "
              << successful << '\n';

    const int registered = state->registeredVisitors;
    std::cout << "[DYREKTOR] Zarejestrowani zwiedzajacy: "
              << registered << " / " << visitorCount << '\n';

    logger.write(
        "Utworzone procesy potomne: " +
        std::to_string(children.size()));

    logger.write(
        "Poprawnie zakonczone procesy potomne: " +
        std::to_string(successful));

    logger.write(
        "Zarejestrowani zwiedzajacy: " +
        std::to_string(registered) + " / " +
        std::to_string(visitorCount));

    int received = 0;

    const bool messagesValid =
        receiveRegistrations(msgid, children, visitorCount, received);

    std::cout << "[DYREKTOR] Odebrane komunikaty rejestracji: "
              << received << " / " << visitorCount << '\n';

    logger.write(
        "Odebrane komunikaty rejestracji: " +
        std::to_string(received) + " / " +
        std::to_string(visitorCount));

    if (!messagesValid) {
        logger.write("Niepelne lub niepoprawne komunikaty rejestracji.");
    }

    const bool queueRemoved = removeMessageQueue(msgid);

    logger.write(queueRemoved ?
        "Usunieto kolejke komunikatow." :
        "Blad usuwania kolejki komunikatow.");

    if (queueRemoved) {
        std::cout << "[DYREKTOR] Usunieto kolejke komunikatow.\n";
    }

    const bool semaphoreRemoved = removeSemaphore(semid);

    logger.write(semaphoreRemoved ?
        "Usunieto semafor." :
        "Blad usuwania semafora.");
    if (semaphoreRemoved) {
        std::cout << "[DYREKTOR] Usunieto semafor.\n";
    }

    const bool detached = detachSharedMemory(state);

    logger.write(detached ?
        "Odlaczono pamiec dzielona." :
        "Blad odlaczania pamieci dzielonej.");
    if (detached) {
        std::cout << "[DYREKTOR] Odlaczono pamiec dzielona.\n";
    }

    const bool signalStateValid =
        SimulationSignals::observePendingTermination();

    if (SimulationSignals::terminationSignal != 0) {
        logger.write(
            "Przerwano symulacje sygnalem: " +
            std::to_string(SimulationSignals::terminationSignal));
        std::cout << "[DYREKTOR] Przerwano symulacje sygnalem: "
                  << SimulationSignals::terminationSignal << '\n';

        if (!queueRemoved || !semaphoreRemoved || !detached || !logger.ok) {
            return 1;
        }

        return 128 + SimulationSignals::terminationSignal;
    }

    if (!signalStateValid || !logger.ok || !childrenOk || !startedAll ||
        successful != children.size() ||
        registered != visitorCount || received != registered ||
        !messagesValid || !queueRemoved ||
        !semaphoreRemoved || !detached) {
        logger.write("Wystapil blad podczas uruchamiania symulacji.");
        std::cerr << "[DYREKTOR] Wystapil blad podczas uruchamiania symulacji.\n";
        return 1;
    }

    logger.write("Wszystkie procesy zakonczone.");

    if (!logger.ok) {
        return 1;
    }

    std::cout << "[DYREKTOR] Wszystkie procesy zakonczone.\n";
    return 0;
}
