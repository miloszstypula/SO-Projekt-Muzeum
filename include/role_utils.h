#ifndef ROLE_UTILS_H
#define ROLE_UTILS_H

#include <cstdio>
#include <iostream>
#include <sstream>
#include <unistd.h>

#include "shared_memory.h"
#include "validation.h"

inline int runRoleReadOnly(int argc, char* argv[], const char* role) {
    int shmid = -1;

    if (argc != 2 || !parseNonNegativeInt(argv[1], shmid)) {
        std::cerr << "Uzycie: " << argv[0] << " shmid\n";
        return 1;
    }

    struct shmid_ds info {};
    if (shmctl(shmid, IPC_STAT, &info) == -1) {
        std::perror("shmctl IPC_STAT");
        return 1;
    }

    if (info.shm_segsz != sizeof(MuseumState) ||
        info.shm_perm.uid != geteuid()) {
        std::cerr << "Nieprawidlowy segment pamieci muzeum.\n";
        return 1;
    }

    const MuseumState* state = attachSharedMemory(shmid, SHM_RDONLY);
    if (state == nullptr) {
        return 1;
    }

    std::ostringstream message;
    message << '[' << role << "] PID: " << getpid()
            << ", SHMID: " << shmid
            << ", Pojemnosc muzeum: " << state->capacity << '\n';
    std::cout << message.str() << std::flush;

    return detachSharedMemory(state) ? 0 : 1;
}

#endif
