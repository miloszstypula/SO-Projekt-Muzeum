#ifndef VALIDATION_H
#define VALIDATION_H

#include <charconv>
#include <cstring>

inline bool parsePositiveInt(const char* text, int& value) {
    const char* end = text + std::strlen(text);
    int parsed = 0;
    const auto result = std::from_chars(text, end, parsed);

    if (result.ec != std::errc{} || result.ptr != end || parsed <= 0) {
        return false;
    }

    value = parsed;
    return true;
}

#endif
