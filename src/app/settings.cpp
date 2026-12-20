#include "app/settings.h"

#include <sstream>
#include <stdexcept>

namespace kawai {

namespace {

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r");
    if (first == std::string::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

void replaceAll(std::string& text, const std::string& from, const std::string& to) {
    for (auto at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size()))
        text.replace(at, from.size(), to);
}

bool parseBool(const std::string& key, const std::string& value) {
    if (value == "true") return true;
    if (value == "false") return false;
    throw std::runtime_error(key + ": expected true or false, got \"" + value + "\"");
}

int parseNumber(const std::string& key, const std::string& value, int min, int max) {
    const bool number = !value.empty() && value.size() <= 8 &&
                        value.find_first_not_of("0123456789") == std::string::npos;
    if (!number || std::stoi(value) < min || std::stoi(value) > max)
        throw std::runtime_error(key + ": expected a number from " + std::to_string(min) + " to " +
                                 std::to_string(max) + ", got \"" + value + "\"");
    return std::stoi(value);
}

Mode parseMode(const std::string& value) {
    for (const Mode mode : {Mode::Classic, Mode::CustomTime, Mode::Untimed})
        if (value == modeName(mode)) return mode;
    throw std::runtime_error("mode: expected classic, customTime or untimed, got \"" + value + "\"");
}

}  // namespace

const char* modeName(Mode mode) {
    return mode == Mode::Classic ? "classic" : mode == Mode::CustomTime ? "customTime" : "untimed";
}

std::string formatChoices(const ModeChoice& mode, bool sound, bool music, const std::string& name) {
    return std::string("mode = ") + modeName(mode.mode) + "\nminutes = " + std::to_string(mode.minutes) +
           "\nsound = " + (sound ? "true" : "false") + "\nmusic = " + (music ? "true" : "false") + "\nname = " + name +
           "\n";
}

KeyValues parseKeyValues(const std::string& text) {
    KeyValues result;
    // Editors on Windows may start the file with a byte order mark.
    std::istringstream in(text.rfind("\xEF\xBB\xBF", 0) == 0 ? text.substr(3) : text);
    for (std::string line; std::getline(in, line);) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto equals = line.find('=');
        if (equals == std::string::npos) throw std::runtime_error("expected key = value: " + line);
        result[trim(line.substr(0, equals))] = trim(line.substr(equals + 1));
    }
    return result;
}

void applySettings(const KeyValues& values, Settings& settings) {
    for (const auto& [key, value] : values) {
        if (key == "assets") settings.assets = value;
        else if (key == "seed") settings.seed = static_cast<std::uint32_t>(parseNumber(key, value, 0, 0xFFFFFF));
        else if (key == "sound") settings.sound = parseBool(key, value);
        else if (key == "music") settings.music = parseBool(key, value);
        else if (key == "name") settings.name = value;
        else if (key == "touch") settings.touch = parseBool(key, value);
        else if (key == "mode") settings.mode.mode = parseMode(value);
        else if (key == "minutes")
            settings.mode.minutes = parseNumber(key, value, ModeChoice::kMinMinutes, ModeChoice::kMaxMinutes);
        else if (key == "clearBeatsTimeUp") settings.fixes.clearBeatsTimeUp = parseBool(key, value);
        else if (key == "fullBonusInMessage") settings.fixes.fullBonusInMessage = parseBool(key, value);
        else throw std::runtime_error("unknown setting: " + key);
    }
}

std::string format(std::string text, const std::map<std::string, int>& values) {
    replaceAll(text, "\\n", "\n");
    for (const auto& [name, value] : values) replaceAll(text, "{" + name + "}", std::to_string(value));
    return text;
}

}  // namespace kawai
