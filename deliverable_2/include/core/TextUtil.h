#ifndef VH_CORE_TEXTUTIL_H
#define VH_CORE_TEXTUTIL_H

#include <string>

// Small text helpers. std::string is permitted by the project rules; the number formatting
// is written out by hand so the engine does not lean on a library routine for it, and so
// that "infinity" prints as a symbol rather than as a sentinel number in every distance
// table the state panel shows.

namespace vh {

class TextUtil {
public:
    static std::string fromInt(long long value) {
        if (value == 0) { return std::string("0"); }
        bool negative = value < 0;
        unsigned long long magnitude;
        if (negative) {
            magnitude = (unsigned long long)(-(value + 1)) + 1ULL;  // safe for the minimum
        } else {
            magnitude = (unsigned long long)value;
        }
        char digits[24];
        int length = 0;
        while (magnitude > 0ULL) {
            digits[length] = (char)('0' + (int)(magnitude % 10ULL));
            magnitude = magnitude / 10ULL;
            length = length + 1;
        }
        std::string out;
        if (negative) { out += '-'; }
        for (int i = length - 1; i >= 0; i = i - 1) { out += digits[i]; }
        return out;
    }

    // Prints a distance, showing the unreachable sentinel as the infinity symbol so a
    // distance table never shows a meaningless large number.
    static std::string fromDistance(long long value, long long infinityValue) {
        if (value >= infinityValue) { return std::string("inf"); }
        return fromInt(value);
    }

    static std::string padRight(const std::string& text, int width) {
        std::string out = text;
        while ((int)out.size() < width) { out += ' '; }
        return out;
    }

    static std::string padLeft(const std::string& text, int width) {
        std::string out = text;
        while ((int)out.size() < width) { out = std::string(" ") + out; }
        return out;
    }

    static std::string repeat(char character, int times) {
        std::string out;
        for (int i = 0; i < times; i = i + 1) { out += character; }
        return out;
    }
};

} // namespace vh

#endif
