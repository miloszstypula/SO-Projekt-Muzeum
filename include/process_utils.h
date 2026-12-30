#ifndef PROCESS_UTILS_H
#define PROCESS_UTILS_H

#include <cerrno>
#include <cstdio>
#include <iostream>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "signal_utils.h"

inline pid_t launchProcess(const char* path, const char* shmidArg, const char* semidArg, const char* msgidArg, const char* logPath) {
    const pid_t pid = fork();

    if (pid == -1) {
        std::perror("fork");
        return -1;
    }

    if (pid == 0) {
        if (!SimulationSignals::resetChildSignals()) {
            _exit(126);
        }

        execl(path, path, shmidArg, semidArg, msgidArg, logPath, static_cast<char*>(nullptr));
        std::perror(path);
        _exit(127);
    }

    return pid;
}

inline bool waitForProcess(pid_t pid) {
    int status = 0;
    pid_t result;

    do {
        result = waitpid(pid, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        std::perror("waitpid");
        return false;
    }

    if (WIFEXITED(status)) {
        const int code = WEXITSTATUS(status);
        if (code == 0) {
            return true;
        }

        std::cerr << "Proces " << pid
                  << " zakonczyl sie kodem " << code << '\n';
    } else if (WIFSIGNALED(status)) {
        std::cerr << "Proces " << pid
                  << " zakonczony sygnalem " << WTERMSIG(status) << '\n';
    }

    return false;
}

#endif
