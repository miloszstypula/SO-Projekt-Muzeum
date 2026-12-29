#ifndef SIGNAL_UTILS_H
#define SIGNAL_UTILS_H

#include <cerrno>
#include <cstdio>
#include <signal.h>
#include <unistd.h>

namespace SimulationSignals {

    inline volatile sig_atomic_t terminationSignal = 0;
    inline volatile sig_atomic_t childEvent = 0;

    constexpr int MANAGED_SIGNALS[] = {
        SIGINT, SIGTERM, SIGCHLD
    };

    inline void handleSignal(int signum) {
        if (signum == SIGCHLD) {
            childEvent = 1;
        } else if (signum == SIGINT || signum == SIGTERM) {
            if (terminationSignal == 0) {
                terminationSignal = signum;
            }
        }
    }

    inline bool makeSignalSet(sigset_t& signals) {
        if (sigemptyset(&signals) == -1) {
            std::perror("sigemptyset");
            return false;
        }

        for (const int signum : MANAGED_SIGNALS) {
            if (sigaddset(&signals, signum) == -1) {
                std::perror("sigaddset");
                return false;
            }
        }

        return true;
    }

    inline bool initializeDirectorSignals(sigset_t& waitMask) {
        sigset_t managed {};

        if (!makeSignalSet(managed)) {
            return false;
        }

        if (sigprocmask(SIG_BLOCK, &managed, &waitMask) == -1) {
            std::perror("sigprocmask SIG_BLOCK");
            return false;
        }

        struct sigaction action {};
        action.sa_handler = handleSignal;
        action.sa_mask = managed;

        for (const int signum : MANAGED_SIGNALS) {
            action.sa_flags =
                signum == SIGCHLD ? SA_NOCLDSTOP : 0;

            if (sigaction(signum, &action, nullptr) == -1) {
                std::perror("sigaction");
                return false;
            }

            if (sigdelset(&waitMask, signum) == -1) {
                std::perror("sigdelset");
                return false;
            }
        }

        return true;
    }

    inline bool observePendingTermination() {
        if (terminationSignal != 0) {
            return true;
        }

        sigset_t pending {};

        if (sigpending(&pending) == -1) {
            std::perror("sigpending");
            return false;
        }

        if (sigismember(&pending, SIGINT) == 1) {
            terminationSignal = SIGINT;
        } else if (sigismember(&pending, SIGTERM) == 1) {
            terminationSignal = SIGTERM;
        }

        return true;
    }

    inline bool suspendForSignal(const sigset_t& waitMask) {
        if (sigsuspend(&waitMask) == -1 && errno == EINTR) {
            return true;
        }

        std::perror("sigsuspend");
        return false;
    }

    inline bool resetChildSignals() {
        sigset_t managed {};

        if (!makeSignalSet(managed)) {
            return false;
        }

        struct sigaction action {};
        action.sa_handler = SIG_DFL;

        if (sigemptyset(&action.sa_mask) == -1) {
            std::perror("sigemptyset");
            return false;
        }

        for (const int signum : MANAGED_SIGNALS) {
            if (sigaction(signum, &action, nullptr) == -1) {
                std::perror("sigaction SIG_DFL");
                return false;
            }
        }

        if (sigprocmask(SIG_UNBLOCK, &managed, nullptr) == -1) {
            std::perror("sigprocmask SIG_UNBLOCK");
            return false;
        }

        return true;
    }
}

#endif
