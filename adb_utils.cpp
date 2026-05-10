#include "adb_utils.h"

#include <array>
#include <cctype>
#include <cstdio>
#include <memory>
#include <stdexcept>

std::string trim(const std::string& input) {
    std::size_t start = 0;
    while (start < input.size() &&
           std::isspace(static_cast<unsigned char>(input[start])) != 0) {
        ++start;
    }

    if (start == input.size()) {
        return "";
    }

    std::size_t end = input.size() - 1;
    while (end > start &&
           std::isspace(static_cast<unsigned char>(input[end])) != 0) {
        --end;
    }

    return input.substr(start, end - start + 1);
}

std::string run_adb(const std::string& command) {
    std::array<char, 256> buffer{};
    std::string result;

    std::string full_command = "adb " + command + " 2>/dev/null";
    FILE* pipe = popen(full_command.c_str(), "r");
    if (pipe == nullptr) {
        throw std::runtime_error("Failed to run adb command");
    }

    std::unique_ptr<FILE, int (*)(FILE*)> pipe_guard(pipe, pclose);
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe_guard.get()) != nullptr) {
        result += buffer.data();
    }

    return trim(result);
}

std::string get_prop(const std::string& prop_name) {
    return run_adb("shell getprop " + prop_name);
}

std::string get_devices() {
    return run_adb("devices");
}

std::string get_build_props() {
    return run_adb("shell getprop | grep -i build");
}

bool set_prop(const std::string& prop_name, const std::string& value) {
    run_adb("shell setprop " + prop_name + " \"" + value + "\"");
    return get_prop(prop_name) == value;
}
