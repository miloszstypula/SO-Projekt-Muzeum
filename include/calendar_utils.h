#ifndef CALENDAR_UTILS_H
#define CALENDAR_UTILS_H

#include <string_view>

namespace MuseumCalendar {

constexpr int MINUTES_PER_DAY = 24 * 60;
constexpr int OPENING_MINUTE = 9 * 60;
constexpr int STANDARD_CLOSING = 18 * 60;
constexpr int EXTENDED_CLOSING = 21 * 60;
constexpr int FREE_EVENING_START = 18 * 60;
constexpr int FREE_EVENING_CLOSING = 21 * 60 + 45;
constexpr int LEAVING_DURATION = 30;

struct Date {
    int year;
    int month;
    int day;
};

enum class Weekday {
    Sunday,
    Monday,
    Tuesday,
    Wednesday,
    Thursday,
    Friday,
    Saturday
};

enum class Phase {
    InvalidTime,
    ClosedDay,
    BeforeOpening,
    Open,
    Leaving,
    AfterClosing
};

struct DaySchedule {
    bool isOpen = false;
    int openingMinute = -1;
    int closingMinute = -1;
    int leavingMinute = -1;
    bool freeEvening = false;
};

inline bool isLeapYear(int year) {
    return year % 400 == 0 ||
           (year % 4 == 0 && year % 100 != 0);
}

inline int daysInMonth(int year, int month) {
    switch (month) {
        case 2:
            return isLeapYear(year) ? 29 : 28;

        case 4:
        case 6:
        case 9:
        case 11:
            return 30;

        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            return 31;

        default:
            return 0;
    }
}

inline bool isValidDate(const Date& date) {
    return date.year >= 1 &&
           date.year <= 9999 &&
           date.month >= 1 &&
           date.month <= 12 &&
           date.day >= 1 &&
           date.day <= daysInMonth(date.year, date.month);
}

namespace Detail {

inline int parseDigits(std::string_view value) {
    if (value.empty()) {
        return -1;
    }

    int result = 0;

    for (char character : value) {
        if (character < '0' || character > '9') {
            return -1;
        }

        result = result * 10 + (character - '0');
    }

    return result;
}

// Wywolywane tylko dla poprawnych dat.
inline Weekday dayOfWeek(const Date& date) {
    constexpr int offsets[] = {
        0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4
    };

    int year = date.year;

    if (date.month < 3) {
        --year;
    }

    return static_cast<Weekday>(
        (year + year / 4 - year / 100 + year / 400
         + offsets[date.month - 1] + date.day) % 7
    );
}

} // namespace Detail

inline bool parseDate(std::string_view value, Date& date) {
    if (value.size() != 10 ||
        value[4] != '-' ||
        value[7] != '-') {
        return false;
    }

    const Date parsed{
        Detail::parseDigits(value.substr(0, 4)),
        Detail::parseDigits(value.substr(5, 2)),
        Detail::parseDigits(value.substr(8, 2))
    };

    if (!isValidDate(parsed)) {
        return false;
    }

    date = parsed;
    return true;
}

inline bool parseTime(std::string_view value, int& minute) {
    if (value.size() != 5 || value[2] != ':') {
        return false;
    }

    const int hour = Detail::parseDigits(value.substr(0, 2));
    const int minutes = Detail::parseDigits(value.substr(3, 2));

    if (hour < 0 || hour > 23 ||
        minutes < 0 || minutes > 59) {
        return false;
    }

    minute = hour * 60 + minutes;
    return true;
}

inline bool isHoliday(const Date& date) {
    return (date.month == 1 && date.day == 1) ||
           (date.month == 5 && date.day == 1) ||
           (date.month == 12 && date.day == 25);
}

inline bool getSchedule(const Date& date, DaySchedule& schedule) {
    schedule = DaySchedule{};

    if (!isValidDate(date)) {
        return false;
    }

    const Weekday weekday = Detail::dayOfWeek(date);

    if (weekday == Weekday::Tuesday || isHoliday(date)) {
        return true;
    }

    schedule.isOpen = true;
    schedule.openingMinute = OPENING_MINUTE;

    schedule.freeEvening =
        weekday == Weekday::Friday &&
        date.day <= 7 &&
        date.month != 7 &&
        date.month != 8;

    if (schedule.freeEvening) {
        schedule.closingMinute = FREE_EVENING_CLOSING;
    } else if (weekday == Weekday::Wednesday ||
               weekday == Weekday::Friday) {
        schedule.closingMinute = EXTENDED_CLOSING;
    } else {
        schedule.closingMinute = STANDARD_CLOSING;
    }

    schedule.leavingMinute =
        schedule.closingMinute - LEAVING_DURATION;

    return true;
}

inline Phase getPhase(const DaySchedule& schedule, int minute) {
    if (minute < 0 || minute >= MINUTES_PER_DAY) {
        return Phase::InvalidTime;
    }

    if (!schedule.isOpen) {
        return Phase::ClosedDay;
    }

    if (minute < schedule.openingMinute) {
        return Phase::BeforeOpening;
    }

    if (minute >= schedule.closingMinute) {
        return Phase::AfterClosing;
    }

    if (minute >= schedule.leavingMinute) {
        return Phase::Leaving;
    }

    return Phase::Open;
}

inline bool isFreeEvening(const DaySchedule& schedule, int minute) {
    return schedule.isOpen &&
           schedule.freeEvening &&
           minute >= FREE_EVENING_START &&
           minute < schedule.closingMinute;
}

} // namespace MuseumCalendar

#endif
