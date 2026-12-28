#ifndef MESSAGE_QUEUE_H
#define MESSAGE_QUEUE_H

#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>

namespace MessageType {
    constexpr long VISITOR_REGISTRATION = 1;
}

struct MessagePayload {
    pid_t senderPid;
    int value;
};

struct MuseumMessage {
    long type;
    MessagePayload payload;
};

static_assert(offsetof(MuseumMessage, payload) == sizeof(long));

enum class ReceiveResult {
    Received,
    Empty,
    Error
};

inline int createMessageQueue() {
    const int msgid = msgget(IPC_PRIVATE, IPC_CREAT | 0600);

    if (msgid == -1) {
        std::perror("msgget");
    }

    return msgid;
}

inline bool removeMessageQueue(int msgid) {
    if (msgctl(msgid, IPC_RMID, nullptr) == -1) {
        std::perror("msgctl IPC_RMID");
        return false;
    }

    return true;
}

inline bool sendMessage(int msgid, const MuseumMessage& message,
                        int flags = 0) {
    int result;

    do {
        result = msgsnd(msgid, &message,
                        sizeof(message.payload), flags);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        std::perror("msgsnd");
        return false;
    }

    return true;
}

inline ReceiveResult receiveMessage(int msgid, MuseumMessage& message,
                                    long type, int flags = 0) {
    ssize_t result;

    do {
        result = msgrcv(msgid, &message,
                        sizeof(message.payload), type, flags);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        if (errno == ENOMSG && (flags & IPC_NOWAIT)) {
            return ReceiveResult::Empty;
        }

        std::perror("msgrcv");
        return ReceiveResult::Error;
    }

    if (result != static_cast<ssize_t>(sizeof(message.payload))) {
        std::fprintf(stderr, "Nieprawidlowy rozmiar komunikatu.\n");
        return ReceiveResult::Error;
    }

    return ReceiveResult::Received;
}

#endif
