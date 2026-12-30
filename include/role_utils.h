#ifndef ROLE_UTILS_H
#define ROLE_UTILS_H

#include <cstdio>
#include <iostream>
#include <sstream>
#include <unistd.h>

#include "shared_memory.h"
#include "semaphore_utils.h"
#include "message_queue.h"
#include "log_utils.h"
#include "validation.h"

inline int runRole(int argc, char* argv[], const char* role,
                   bool registerVisitor) {
    int shmid = -1;
    int semid = -1;
    int msgid = -1;

    if (argc != 5 || !parseNonNegativeInt(argv[1], shmid) ||
        !parseNonNegativeInt(argv[2], semid) ||
        !parseNonNegativeInt(argv[3], msgid) ||
        argv[4][0] == '\0') {
        std::cerr << "Uzycie: " << argv[0] << " shmid semid msgid log_path\n";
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

    struct semid_ds semInfo {};
    SemaphoreArgument arg {};
    arg.buf = &semInfo;

    if (semctl(semid, 0, IPC_STAT, arg) == -1) {
        std::perror("semctl IPC_STAT");
        return 1;
    }

    if (semInfo.sem_nsems != 1 || semInfo.sem_perm.uid != geteuid()) {
        std::cerr << "Nieprawidlowy semafor muzeum.\n";
        return 1;
    }

    struct msqid_ds queueInfo {};

    if (msgctl(msgid, IPC_STAT, &queueInfo) == -1) {
        std::perror("msgctl IPC_STAT");
        return 1;
    }

    if (queueInfo.msg_perm.uid != geteuid() ||
        (queueInfo.msg_perm.mode & 0777) != 0600) {
        std::cerr << "Nieprawidlowa kolejka komunikatow muzeum.\n";
        return 1;
    }

    const std::string logPath = argv[4];

    if (!appendLog(logPath, role, "Uruchomiono proces.")) {
        return 1;
    }

    MuseumState* state =
        attachSharedMemory(shmid, registerVisitor ? 0 : SHM_RDONLY);
    if (state == nullptr) {
        return 1;
    }

    if (!lockMutex(semid)) {
        detachSharedMemory(state);
        return 1;
    }

    if (registerVisitor) {
        ++state->registeredVisitors;
    }

    const int capacity = state->capacity;
    const int registered = state->registeredVisitors;

    const bool unlocked = unlockMutex(semid);
    const bool detached = detachSharedMemory(state);

    if (!unlocked || !detached) {
        return 1;
    }

    if (registerVisitor) {
        const MuseumMessage registration {
            MessageType::VISITOR_REGISTRATION,
            {getpid(), registered}
        };

        if (!sendMessage(msgid, registration, IPC_NOWAIT)) {
            return 1;
        }
    }

    std::ostringstream event;

    event << "SHMID: " << shmid
          << ", SEMID: " << semid
          << ", MSGID: " << msgid
          << ", Pojemnosc muzeum: " << capacity;

    if (registerVisitor) {
        event << ", Nr rejestracji: " << registered;
    }

    if (!appendLog(logPath, role, event.str())) {
        return 1;
    }

    std::ostringstream message;

    message << '[' << role << "] PID: " << getpid()
            << ", " << event.str() << '\n';

    std::cout << message.str() << std::flush;

    return 0;
}

#endif
