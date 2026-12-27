#ifndef SEMAPHORE_UTILS_H
#define SEMAPHORE_UTILS_H

#include <cerrno>
#include <cstdio>
#include <sys/ipc.h>
#include <sys/sem.h>

union SemaphoreArgument {
    int val;
    struct semid_ds* buf;
    unsigned short* array;
};

inline bool removeSemaphore(int semid) {
    if (semctl(semid, 0, IPC_RMID) == -1) {
        std::perror("semctl IPC_RMID");
        return false;
    }

    return true;
}

inline int createMutexSemaphore() {
    const int semid = semget(IPC_PRIVATE, 1, IPC_CREAT | 0600);

    if (semid == -1) {
        std::perror("semget");
        return -1;
    }

    SemaphoreArgument arg {};
    arg.val = 1;

    if (semctl(semid, 0, SETVAL, arg) == -1) {
        std::perror("semctl SETVAL");
        removeSemaphore(semid);
        return -1;
    }

    return semid;
}

inline bool changeMutex(int semid, short delta) {
    struct sembuf operation {0, delta, SEM_UNDO};
    int result;

    do {
        result = semop(semid, &operation, 1);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        std::perror("semop");
        return false;
    }

    return true;
}

inline bool lockMutex(int semid) {
    return changeMutex(semid, -1);
}

inline bool unlockMutex(int semid) {
    return changeMutex(semid, 1);
}

#endif
