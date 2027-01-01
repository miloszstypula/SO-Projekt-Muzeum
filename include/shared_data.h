#ifndef SHARED_DATA_H
#define SHARED_DATA_H

#include <sys/types.h>
#include "config.h"
#include "calendar_utils.h"

enum class Gender {
    Unspecified,
    Female,
    Male
};

struct VisitorData {
    pid_t pid;
    int age;
    Gender gender;
    bool eea;
    bool hasReservation;
    int bagLengthCm;
    int bagWidthCm;
    int bagHeightCm;
    pid_t guardianPid;
};

struct CheckpointState {
    int occupied;
    Gender activeGender;
};

struct MuseumState {
    int capacity;
    int insideCount;
    int registeredVisitors;
    int soldTickets;
    int reservedTickets;
    int admittedCount;
    int rejectedCount;
    int exitedCount;
    bool admissionOpen;
    bool evacuationRequested;

    MuseumCalendar::Date simulationDate{};
    int simulationMinute = -1;
    MuseumCalendar::DaySchedule daySchedule{};
    CheckpointState checkpoints[Config::CHECKPOINT_COUNT];
};

#endif
