#ifndef SHARED_MEMORY_H
#define SHARED_MEMORY_H

#include <cstdio>
#include <new>
#include <sys/ipc.h>
#include <sys/shm.h>

#include "shared_data.h"

inline MuseumState* attachSharedMemory(int shmid, int flags = 0) {
    void* address = shmat(shmid, nullptr, flags);

    if (address == reinterpret_cast<void*>(-1)) {
        std::perror("shmat");
        return nullptr;
    }

    return static_cast<MuseumState*>(address);
}

inline bool detachSharedMemory(const MuseumState* state) {
    if (shmdt(state) == -1) {
        std::perror("shmdt");
        return false;
    }

    return true;
}

inline bool markSharedMemoryForRemoval(int shmid) {
    if (shmctl(shmid, IPC_RMID, nullptr) == -1) {
        std::perror("shmctl IPC_RMID");
        return false;
    }

    return true;
}

inline MuseumState* createMuseumState(int capacity, int& shmid) {
    shmid = shmget(IPC_PRIVATE, sizeof(MuseumState), IPC_CREAT | 0600);

    if (shmid == -1) {
        std::perror("shmget");
        return nullptr;
    }

    MuseumState* state = attachSharedMemory(shmid);

    if (state == nullptr) {
        markSharedMemoryForRemoval(shmid);
        return nullptr;
    }

    if (!markSharedMemoryForRemoval(shmid)) {
        detachSharedMemory(state);
        return nullptr;
    }

    new (state) MuseumState{};
    state->capacity = capacity;
    state->admissionOpen = true;

    return state;
}

#endif
