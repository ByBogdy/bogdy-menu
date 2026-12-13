// Bogdy Menu - key edge detection, with no game or Windows dependency (unit tested in tests/unit).
//
// Why (issues #162 and #165): ViceHook can report the same physical press more than once. Under the
// VIctory-AMD layer it reads a pad through both XInput and SDL 3 ("SDL 3 loaded by the layer: its gamepads
// are read too"), and each source sends its own key-down; keyboard auto-repeat also arrives as key-downs.
// The menu used to count every key-down as a new press, so one press could fire an item twice (two vehicles).
// A press is now only an up -> down edge of the merged key state, and a second edge of the same key within a
// short window of the previous press (or of its release) is the duplicate of that press, not a new one.
#pragma once

namespace inputcore {
// Reserve Alt+F4 for the window. Always forward releases to clear a held key.
constexpr bool windowClosePress(bool f4, bool alt, bool up) { return f4 && alt && !up; }

// Pad buttons: two sources can report one press, a frame or two apart.
constexpr double kPadDebounce = 0.10;  // seconds from a press; faster than anyone taps a button on purpose
constexpr double kPadRelease = 0.05;   // seconds from a release: the other source's late copy of the same press
// Keyboard keys: one source, so only a same-instant duplicate; a fast typist's double letter must still count.
constexpr double kKeyDebounce = 0.03;
constexpr double kKeyRelease = 0.0;

struct Window {
    double sincePress, sinceRelease;
};
constexpr Window kPad{kPadDebounce, kPadRelease};
constexpr Window kKey{kKeyDebounce, kKeyRelease};

// One key's state, merged over every source that reports it (keyboard handler, pad poll).
struct KeyEdge {
    bool handlerDown = false;  // as the keyboard handler last reported it
    bool pollDown = false;     // as the pad poll last saw it
    double lastPressAt = -1.0;
    double lastReleaseAt = -1.0;
    int presses = 0;           // presses since the frame last consumed them

    bool down() const { return handlerDown || pollDown; }

    // Counts a press unless it is a duplicate of the last one. Returns whether.
    bool press(double now, Window w) {
        if (lastPressAt >= 0.0 && now - lastPressAt < w.sincePress) return false;
        if (lastReleaseAt >= 0.0 && now - lastReleaseAt < w.sinceRelease) return false;  // a late second source
        lastPressAt = now;
        ++presses;
        return true;
    }

    // The keyboard handler: a key-down while the key is already down (auto-repeat, a second source) is no press.
    bool onHandler(bool isUp, bool wasDown, double now, Window w) {
        const bool before = down();
        handlerDown = !isUp;
        if (before && !down()) lastReleaseAt = now;
        if (isUp || wasDown || before) return false;
        return press(now, w);
    }

    // The pad poll, once a frame.
    bool onPoll(bool isDown, double now, Window w = kPad) {
        const bool before = down();
        pollDown = isDown;
        if (before && !down()) lastReleaseAt = now;
        if (!isDown || before) return false;
        return press(now, w);
    }

    // The frame's view: whether a press happened since the last call.
    bool consume() {
        const bool p = presses > 0;
        presses = 0;
        return p;
    }
};

}  // namespace inputcore
