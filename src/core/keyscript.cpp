#include "core/keyscript.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace sortarium {

const std::vector<std::string>& keyNames() {
    static const std::vector<std::string> names = {
        "tab", "space", "right", "plus", "minus", "r", "escape",
        "1", "2", "3", "4", "5", "6", "7", "8"};
    return names;
}

namespace {
std::string canonicalKey(std::string k) {
    std::transform(k.begin(), k.end(), k.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (k == "+") return "plus";
    if (k == "-") return "minus";
    if (k == "quit") return "escape";
    return k;
}
} // namespace

KeyScript parseKeyScript(const std::string& text) {
    KeyScript script;
    std::istringstream lines(text);
    std::string line;
    int lineNo = 0;
    int lastFrame = 0;
    while (std::getline(lines, line)) {
        ++lineNo;
        line = line.substr(0, line.find('#'));
        std::istringstream words(line);
        std::string frameText, key, extra;
        if (!(words >> frameText)) continue; // blank or comment
        auto fail = [&](const std::string& why) {
            script.presses.clear();
            script.error = "line " + std::to_string(lineNo) + ": " + why;
            return script;
        };
        if (!std::all_of(frameText.begin(), frameText.end(), [](unsigned char c) { return std::isdigit(c); }) ||
            frameText.size() > 9) {
            return fail("'" + frameText + "' is not a frame number");
        }
        if (!(words >> key)) return fail("missing key after frame " + frameText);
        if (words >> extra) return fail("one key per line, found '" + extra + "'");
        const int frame = std::stoi(frameText);
        if (frame < lastFrame) return fail("frame " + frameText + " comes before frame " + std::to_string(lastFrame));
        key = canonicalKey(key);
        if (std::find(keyNames().begin(), keyNames().end(), key) == keyNames().end()) {
            return fail("unknown key '" + key + "'");
        }
        script.presses.push_back({frame, key});
        lastFrame = frame;
    }
    return script;
}

} // namespace sortarium
