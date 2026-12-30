#ifndef LOG_UTILS_H
#define LOG_UTILS_H

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <string>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

inline bool closeLogDescriptor(int fd) {
    if (close(fd) == -1) {
        std::perror("close log");
        return false;
    }

    return true;
}

inline bool createLogFile(const std::string& directory,
                          std::string& path) {
    if (mkdir(directory.c_str(), 0700) == -1 &&
        errno != EEXIST) {
        std::perror("mkdir logs");
        return false;
    }

    struct stat directoryInfo {};

    if (lstat(directory.c_str(), &directoryInfo) == -1) {
        std::perror("lstat logs");
        return false;
    }

    if (!S_ISDIR(directoryInfo.st_mode) ||
        directoryInfo.st_uid != geteuid() ||
        (directoryInfo.st_mode & 0777) != 0700) {
        std::fprintf(stderr,
                     "Nieprawidlowy katalog logow.\n");
        return false;
    }

    std::string candidate =
        directory + "/museum-XXXXXX.log";

    const int fd = mkstemps(candidate.data(), 4);

    if (fd == -1) {
        std::perror("mkstemps");
        return false;
    }

    const bool permissions = fchmod(fd, 0600) == 0;

    if (!permissions) {
        std::perror("fchmod log");
    }

    const bool closed = closeLogDescriptor(fd);

    if (!permissions || !closed) {
        if (unlink(candidate.c_str()) == -1) {
            std::perror("unlink log");
        }

        return false;
    }

    path = candidate;

    return true;
}

inline bool lockLogFile(int fd) {
    struct flock lock {};

    lock.l_type = F_WRLCK;
    lock.l_whence = SEEK_SET;
    lock.l_start = 0;
    lock.l_len = 0;

    int result;

    do {
        result = fcntl(fd, F_SETLKW, &lock);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        std::perror("fcntl F_SETLKW");
        return false;
    }

    return true;
}

inline bool buildLogRecord(const char* role,
                           const std::string& event,
                           std::string& record) {
    struct timespec now {};

    if (clock_gettime(CLOCK_REALTIME, &now) == -1) {
        std::perror("clock_gettime");
        return false;
    }

    struct tm timeInfo {};

    if (gmtime_r(&now.tv_sec, &timeInfo) == nullptr) {
        std::perror("gmtime_r");
        return false;
    }

    char timestamp[32] {};

    if (strftime(timestamp, sizeof(timestamp),
                 "%Y-%m-%dT%H:%M:%S", &timeInfo) == 0) {
        std::fprintf(stderr, "Blad formatowania czasu.\n");
        return false;
    }

    std::string cleanEvent = event;

    for (char& character : cleanEvent) {
        if (character == '\n' || character == '\r') {
            character = ' ';
        }
    }

    std::ostringstream line;

    line << timestamp << '.'
         << std::setfill('0') << std::setw(3)
         << now.tv_nsec / 1000000L << 'Z'
         << " [" << role << "] PID: " << getpid()
         << " | " << cleanEvent << '\n';

    record = line.str();

    return true;
}

inline bool writeLogRecord(int fd, const std::string& record) {
    std::size_t written = 0;

    while (written < record.size()) {
        const ssize_t result =
            write(fd, record.data() + written,
                  record.size() - written);

        if (result == -1) {
            if (errno == EINTR) {
                continue;
            }

            std::perror("write log");
            return false;
        }

        if (result == 0) {
            std::fprintf(stderr, "Niepelny zapis logu.\n");
            return false;
        }

        written += static_cast<std::size_t>(result);
    }

    return true;
}

inline bool appendLog(const std::string& path,
                      const char* role,
                      const std::string& event) {
    int fd;

    do {
        fd = open(path.c_str(),
                  O_WRONLY | O_APPEND | O_CLOEXEC |
                  O_NOFOLLOW | O_NONBLOCK);
    } while (fd == -1 && errno == EINTR);

    if (fd == -1) {
        std::perror("open log");
        return false;
    }

    struct stat info {};
    bool ok = false;

    if (fstat(fd, &info) == -1) {
        std::perror("fstat log");
    } else if (!S_ISREG(info.st_mode) ||
               info.st_uid != geteuid() ||
               (info.st_mode & 0777) != 0600) {
        std::fprintf(stderr, "Nieprawidlowy plik logu.\n");
    } else if (lockLogFile(fd)) {
        std::string record;

        ok = buildLogRecord(role, event, record) &&
             writeLogRecord(fd, record);
    }

    const bool closed = closeLogDescriptor(fd);

    return ok && closed;
}

#endif
