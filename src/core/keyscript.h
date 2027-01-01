#pragma once
#include <string>
#include <vector>

namespace sortarium {

// One scripted key press: press `key` at the start of frame `frame`.
struct KeyPress {
    int frame;
    std::string key; // a name from keyNames(), lower case
};

// The key names a script may use: tab, space, right, plus, minus, r, 1-8, escape.
// "+", "-" and "quit" are accepted as aliases for plus, minus and escape.
const std::vector<std::string>& keyNames();

struct KeyScript {
    std::vector<KeyPress> presses; // in frame order
    std::string error;             // empty if the script parsed
};

// Parses lines of "FRAME KEY". Blank lines and text after '#' are ignored.
// Frames must not go backwards; several keys may share a frame.
KeyScript parseKeyScript(const std::string& text);

} // namespace sortarium
