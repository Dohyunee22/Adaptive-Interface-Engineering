
#pragma once

#include <stdint.h>
#include <string.h>

namespace MatrixExt {

constexpr int Width = 9;
constexpr int Height = 8;

constexpr uint8_t PixelCap = 60;

constexpr uint32_t AmbientTTL = 2500u;
constexpr uint32_t RecoveryTTL = 1200u;

enum class Mode : uint8_t {
    Bar,
    Light,
    Number,
    Ambient,
    Geometry,
    Circle,
    Diagonal,
    Night,
    Status,
    Left,
    Right,
    Notice,
    Standby,
    Diagnostic,
    Off,
    Count
};

enum class Link : uint8_t {
    Local,
    Waiting,
    Ready,
    Lost,
    Recovered
};

struct Frame {

    uint8_t pixels[Height][Width] = {};

    void put(int x, int y, uint8_t intensity) {

        if (x < 0 || x >= Width ||
            y < 0 || y >= Height) {
            return;
        }

        pixels[y][x] =
            intensity > PixelCap ? PixelCap : intensity;
    }

    unsigned lit() const {

        unsigned count = 0;

        for (int y=0; y<Height; ++y)
            for (int x=0; x<Width; ++x)
                if (pixels[y][x]) ++count;

        return count;
    }
};

inline bool validLevel(int value) {
    return value >= 0 && value <= 100;
}

inline uint8_t intensityFor(int value) {

    if (!validLevel(value)) return 0;

    return uint8_t((value * PixelCap + 99) / 100);
}

inline const char* name(Mode mode) {

    switch (mode) {
        case Mode::Bar:        return "bar";
        case Mode::Light:      return "light";
        case Mode::Number:     return "number";
        case Mode::Ambient:    return "ambient";
        case Mode::Geometry:   return "geometry";
        case Mode::Circle:     return "circle";
        case Mode::Diagonal:   return "diagonal";
        case Mode::Night:      return "night";
        case Mode::Status:     return "status";
        case Mode::Left:       return "left";
        case Mode::Right:      return "right";
        case Mode::Notice:     return "notice";
        case Mode::Standby:    return "standby";
        case Mode::Diagnostic: return "diagnostic";
        case Mode::Off:        return "off";
        default:              return "invalid";
    }
}

inline bool parse(const char* input, Mode& result) {

    if (!input) return false;

    for (unsigned i=0; i<unsigned(Mode::Count); ++i) {

        Mode candidate = Mode(i);

        if (strcmp(input, name(candidate)) == 0) {
            result = candidate;
            return true;
        }
    }

    return false;
}

inline bool ambientFresh(
    bool seen,
    uint16_t raw,
    uint32_t sampled,
    uint32_t now
) {
    return seen &&
           raw <= 4095u &&
           uint32_t(now-sampled) <= AmbientTTL;
}

// This tracks local Receiver connectivity only.
// It does not imply Sender command confirmation.

struct LinkTracker {

    bool everReady = false;
    bool previousReady = false;
    bool recovering = false;

    uint32_t recoveredAt = 0;

    Link update(
        bool networkEnabled,
        bool acceptingRemote,
        uint32_t now
    ) {

        if (!networkEnabled) {

            everReady = false;
            previousReady = false;
            recovering = false;

            return Link::Local;
        }

        if (!acceptingRemote) {

            previousReady = false;
            recovering = false;

            return everReady
                ? Link::Lost
                : Link::Waiting;
        }

        if (!previousReady && everReady) {

            recovering = true;
            recoveredAt = now;
        }

        previousReady = true;
        everReady = true;

        if (recovering &&
            uint32_t(now-recoveredAt) >= RecoveryTTL) {

            recovering = false;
        }

        return recovering
            ? Link::Recovered
            : Link::Ready;
    }
};

inline void drawRows(
    Frame& frame,
    const char* const (&rows)[Height],
    uint8_t power
) {

    for (int y=0; y<Height; ++y) {

        const size_t n = strlen(rows[y]);

        for (int x=0; x<Width; ++x) {

            if (size_t(x)<n && rows[y][x]=='1') {
                frame.put(x,y,power);
            }
        }
    }
}

inline void digit(
    Frame& frame,
    unsigned number,
    int x,
    int y,
    uint8_t power
) {

    static constexpr uint8_t glyphs[10][5] = {
        {7,5,5,5,7}, // 0
        {2,6,2,2,7}, // 1
        {7,1,7,4,7}, // 2
        {7,1,7,1,7}, // 3
        {5,5,7,1,1}, // 4
        {7,4,7,1,7}, // 5
        {7,4,7,5,7}, // 6
        {7,1,1,2,2}, // 7
        {7,5,7,5,7}, // 8
        {7,5,7,1,7}  // 9
    };

    if (number>9) return;

    for (int row=0; row<5; ++row)
        for (int col=0; col<3; ++col)
            if (glyphs[number][row] & (4u>>col))
                frame.put(x+col,y+row,power);
}

inline void number(
    Frame& frame,
    int value,
    uint8_t power
) {

    if (!validLevel(value)) return;

    if (value == 100) {

        for (int y=1; y<=5; ++y)
            frame.put(0,y,power);

        digit(frame,0,2,1,power);
        digit(frame,0,6,1,power);

    } else if (value>=10) {

        digit(frame,unsigned(value/10),1,1,power);
        digit(frame,unsigned(value%10),5,1,power);

    } else {

        digit(frame,unsigned(value),3,1,power);
    }
}

inline void status(
    Frame& frame,
    Link link,
    uint8_t power
) {

    static const char* const local[8] = {
        "000000000",
        "001000000",
        "001000000",
        "001000000",
        "001000000",
        "001111100",
        "000000000",
        "000000000"
    };

    static const char* const ready[8] = {
        "000000000",
        "000000010",
        "000000110",
        "000001100",
        "010011000",
        "011110000",
        "001100000",
        "000000000"
    };

    static const char* const waiting[8] = {
        "000000000",
        "001111100",
        "001000100",
        "000101000",
        "000010000",
        "000101000",
        "001000100",
        "001111100"
    };

    static const char* const lost[8] = {
        "000010000",
        "000101000",
        "001010100",
        "010010010",
        "100010001",
        "100000001",
        "100010001",
        "111111111"
    };

    static const char* const recovered[8] = {
        "000111000",
        "001000100",
        "010000010",
        "000000010",
        "010000010",
        "010000100",
        "001111000",
        "011100000"
    };

    switch (link) {

        case Link::Local:
            drawRows(frame,local,power);
            break;

        case Link::Ready:
            drawRows(frame,ready,power);
            break;

        case Link::Waiting:
            drawRows(frame,waiting,power);
            break;

        case Link::Lost:
            drawRows(frame,lost,power);
            break;

        case Link::Recovered:
            drawRows(frame,recovered,power);
            break;
    }
}

inline Frame build(
    Mode mode,
    int value,
    Link link = Link::Local,
    bool fresh = false,
    uint16_t raw = 0
) {

    Frame frame;

    // A zero light setting must not cause
    // an unsolicited Matrix indication.

    if (!validLevel(value) || value == 0) {
        return frame;
    }

    if (unsigned(mode)>=unsigned(Mode::Count)) {
        return frame;
    }

    const uint8_t power = intensityFor(value);

    switch (mode) {

        case Mode::Light:

            for (int y=0; y<Height; ++y)
                for (int x=0; x<Width; ++x)
                    frame.put(x,y,power);

            break;

        case Mode::Number:

            number(frame,value,power);
            break;

        case Mode::Ambient: {

            if (!fresh || raw>4095u) {

                // Missing sample indication,
                // not a fabricated ADC reading.

                frame.put(3,4,power);
                frame.put(4,4,power);
                frame.put(5,4,power);

                break;
            }

            const unsigned count =
                (unsigned(raw)*72u+4094u)/4095u;

            for (unsigned i=0; i<count; ++i) {

                int x = int(i%9u);
                int y = 7-int(i/9u);

                frame.put(x,y,power);
            }

            break;
        }

        case Mode::Geometry:

            for (int y=0; y<Height; ++y)
                for (int x=0; x<Width; ++x)
                    if ((x<4 && y<4) ||
                        (x>4 && y>=4))
                        frame.put(x,y,power);

            break;

        case Mode::Circle:

            for (int y=0; y<Height; ++y)
                for (int x=0; x<Width; ++x) {

                    int dx = 2*x-8;
                    int dy = 2*y-7;

                    int radius2 = dx*dx+dy*dy;

                    if (radius2>=28 && radius2<=65)
                        frame.put(x,y,power);
                }

            break;

        case Mode::Diagonal:

            for (int y=0; y<Height; ++y)
                for (int x=0; x<Width; ++x)
                    if ((x+y)%4<2)
                        frame.put(x,y,power);

            break;

        case Mode::Night:

            for (int x=2; x<=6; ++x)
                frame.put(x,7,power>12?12:power);

            break;

        case Mode::Status:

            status(frame,link,power);
            break;

        case Mode::Left:
        case Mode::Right: {

            static const char* const arrow[8] = {
                "000000000",
                "000001000",
                "000000100",
                "011111110",
                "011111110",
                "000000100",
                "000001000",
                "000000000"
            };

            for (int y=0; y<Height; ++y)
                for (int x=0; x<Width; ++x)
                    if (arrow[y][x]=='1')
                        frame.put(
                            mode==Mode::Left ? 8-x : x,
                            y,power
                        );

            break;
        }

        case Mode::Notice:

            for (int y=1; y<=4; ++y)
                frame.put(4,y,power);

            frame.put(4,6,power);
            break;

        case Mode::Standby:

            frame.put(4,3,power>8?8:power);
            break;

        case Mode::Diagnostic:

            for (int y=0; y<Height; ++y)
                for (int x=0; x<Width; ++x)
                    if ((x+y)%2==0)
                        frame.put(x,y,power);

            break;

        case Mode::Bar:

            // The original validated renderer
            // handles this mode without modification.
            break;

        case Mode::Off:
        default:
            break;
    }

    return frame;
}

} // namespace MatrixExt
