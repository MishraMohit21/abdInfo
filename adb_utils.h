#pragma once

#include <string>

std::string trim(const std::string& input);
std::string run_adb(const std::string& command);
std::string get_prop(const std::string& prop_name);
std::string get_devices();
std::string get_build_props();
bool set_prop(const std::string& prop_name, const std::string& value);
