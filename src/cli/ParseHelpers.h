#pragma once

#include <string>
#include <optional>
#include <iostream>

namespace m2c {

/// Safely parse a string to float. Returns std::nullopt on failure.
inline std::optional<float> safeParseFloat(const std::string& str,
                                            const std::string& optionName) {
    try {
        size_t pos = 0;
        float val = std::stof(str, &pos);
        if (pos != str.size()) {
            std::cerr << "Error: '" << str
                      << "' is not a valid number for " << optionName << "\n";
            return std::nullopt;
        }
        return val;
    } catch (const std::exception&) {
        std::cerr << "Error: '" << str
                  << "' is not a valid number for " << optionName << "\n";
        return std::nullopt;
    }
}

/// Safely parse a string to int. Returns std::nullopt on failure.
inline std::optional<int> safeParseInt(const std::string& str,
                                       const std::string& optionName) {
    try {
        size_t pos = 0;
        int val = std::stoi(str, &pos);
        if (pos != str.size()) {
            std::cerr << "Error: '" << str
                      << "' is not a valid integer for " << optionName << "\n";
            return std::nullopt;
        }
        return val;
    } catch (const std::exception&) {
        std::cerr << "Error: '" << str
                  << "' is not a valid integer for " << optionName << "\n";
        return std::nullopt;
    }
}

} // namespace m2c
