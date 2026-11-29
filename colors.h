// Display colors, set on the command line. The preview page can try others without changing the panels.
// FallingCodeSim has one color; the flight tracker's copy of this file adds the plane screen colors.
#pragma once

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

struct Rgb {
    uint8_t r = 0, g = 0, b = 0;
    bool operator==(const Rgb &o) const { return r == o.r && g == o.g && b == o.b; }
    bool operator!=(const Rgb &o) const { return !(*this == o); }
};

// Accepts "RRGGBB" or "#RRGGBB".
inline bool parseHexColor(const std::string &text, Rgb &out) {
    const char *s = text.c_str();
    if (*s == '#') ++s;
    if (strlen(s) != 6) return false;
    for (int i = 0; i < 6; ++i)
        if (!isxdigit(static_cast<unsigned char>(s[i]))) return false;
    unsigned v = 0;
    sscanf(s, "%6x", &v);
    out.r = (v >> 16) & 0xff; out.g = (v >> 8) & 0xff; out.b = v & 0xff;
    return true;
}

inline std::string toHex(const Rgb &c) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%02x%02x%02x", c.r, c.g, c.b);
    return buf;
}

struct Colors {
    Rgb rain{0, 255, 0};          // Falling code; the tail fades from this color to black
};

// Which color setting a pixel came from, for the preview page: 0 = off, then one per entry
// in colorFields(), in the same order.
enum Role : uint8_t { kRoleOff = 0, kRoleRain };

// One entry per color, used for the command line, the web page and the JSON.
struct ColorField {
    const char *key;         // Name on the web page and in JSON, e.g. "rain"
    const char *flag;        // Command-line option, e.g. "--rain-color"
    const char *description;
    Rgb Colors::*member;
};

inline const ColorField *colorFields(int &count) {
    static const ColorField fields[] = {
        {"rain", "--rain-color", "Falling code", &Colors::rain},
    };
    count = sizeof(fields) / sizeof(fields[0]);
    return fields;
}
