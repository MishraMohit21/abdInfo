#include "adb_utils.h"

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int kWidth = 28;

void print_usage() {
    std::cout << "Usage:\n"
              << "  adbinfo --all\n"
              << "  adbinfo --prop <property>\n"
              << "  adbinfo --build-tags\n"
              << "  adbinfo --build-props\n"
              << "  adbinfo --setprop <property> <value>\n"
              << "  adbinfo --verify-build <expected_build>\n";
}

void print_field(const std::string& key, const std::string& value) {
    std::cout << std::left << std::setw(kWidth) << key << ": " << value << "\n";
}

void print_section_header(const std::string& title) {
    std::cout << "\n[" << title << "]\n";
}

bool has_connected_device(const std::string& devices_output) {
    std::size_t header_pos = devices_output.find("List of devices attached");
    if (header_pos == std::string::npos) {
        return false;
    }

    std::string rest = devices_output.substr(header_pos);
    return rest.find("\tdevice") != std::string::npos;
}

void print_all_common_props() {
    print_section_header("Device");
    print_field("Brand", get_prop("ro.product.brand"));
    print_field("Model", get_prop("ro.product.model"));
    print_field("Device", get_prop("ro.product.device"));
    print_field("Board Platform", get_prop("ro.board.platform"));
    print_field("Build Type", get_prop("ro.build.type"));

    print_section_header("Android Build");
    print_field("Android Version", get_prop("ro.build.version.release"));
    print_field("SDK", get_prop("ro.build.version.sdk"));
    print_field("Build ID", get_prop("ro.build.id"));
    print_field("Display ID", get_prop("ro.build.display.id"));
    print_field("Incremental", get_prop("ro.build.version.incremental"));
    print_field("Build Date", get_prop("ro.build.date"));
    print_field("Security Patch", get_prop("ro.build.version.security_patch"));
    print_field("Description", get_prop("ro.build.description"));

    print_section_header("Build Tags");
    print_field("ro.build.tags", get_prop("ro.build.tags"));
    print_field("ro.system.build.tags", get_prop("ro.system.build.tags"));
    print_field("ro.vendor.build.tags", get_prop("ro.vendor.build.tags"));
    print_field("ro.product.build.tags", get_prop("ro.product.build.tags"));

    print_section_header("Fingerprints");
    print_field("ro.build.fingerprint", get_prop("ro.build.fingerprint"));
    print_field("ro.system.build.fingerprint", get_prop("ro.system.build.fingerprint"));
    print_field("ro.vendor.build.fingerprint", get_prop("ro.vendor.build.fingerprint"));
    print_field("ro.product.build.fingerprint", get_prop("ro.product.build.fingerprint"));
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            print_usage();
            return 1;
        }

        std::vector<std::string> args(argv + 1, argv + argc);
        for (const std::string& arg : args) {
            if (arg == "--help" || arg == "-h") {
                print_usage();
                return 0;
            }
        }

        const std::string devices = get_devices();
        if (!has_connected_device(devices)) {
            std::cerr << "Error: No connected Android device found.\n";
            return 1;
        }

        for (std::size_t i = 0; i < args.size(); ++i) {
            const std::string& arg = args[i];

            if (arg == "--all") {
                print_all_common_props();
                return 0;
            }

            if (arg == "--prop") {
                if (i + 1 >= args.size()) {
                    std::cerr << "Error: --prop requires a property name.\n";
                    return 1;
                }
                const std::string prop_name = args[++i];
                print_field(prop_name, get_prop(prop_name));
                return 0;
            }

            if (arg == "--verify-build") {
                if (i + 1 >= args.size()) {
                    std::cerr << "Error: --verify-build requires an expected build string.\n";
                    return 1;
                }
                const std::string expected = args[++i];
                const std::string actual = get_prop("ro.build.display.id");
                if (actual == expected) {
                    std::cout << "Build verified: " << actual << "\n";
                    return 0;
                }
                std::cout << "Build mismatch: expected \"" << expected
                          << "\", got \"" << actual << "\"\n";
                return 1;
            }

            if (arg == "--build-tags") {
                print_field("ro.build.tags", get_prop("ro.build.tags"));
                print_field("ro.system.build.tags", get_prop("ro.system.build.tags"));
                print_field("ro.vendor.build.tags", get_prop("ro.vendor.build.tags"));
                return 0;
            }

            if (arg == "--build-props") {
                std::cout << get_build_props() << "\n";
                return 0;
            }

            if (arg == "--setprop") {
                if (i + 2 >= args.size()) {
                    std::cerr << "Error: --setprop requires a property and value.\n";
                    return 1;
                }
                const std::string prop_name = args[++i];
                const std::string prop_value = args[++i];
                const bool ok = set_prop(prop_name, prop_value);
                if (ok) {
                    std::cout << "Property set: " << prop_name << "=" << prop_value << "\n";
                    return 0;
                }
                std::cerr << "Failed to set property or verify value: "
                          << prop_name << "=" << prop_value << "\n";
                return 1;
            }

            std::cerr << "Error: Unknown argument: " << arg << "\n";
            print_usage();
            return 1;
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
