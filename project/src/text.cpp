#include "text.h"

#include <algorithm>
#include <cctype>

namespace nano_edr {

std::string ToLower(const std::string& str) {
    std::string result = "";
    for (size_t i = 0; i < str.size(); i++) {
        result += tolower(static_cast<unsigned char>(str[i]));
    }
    return result;
}

bool EndsWithNoCase(const std::string& value, const std::string& suffix) {
    if (value.size() < suffix.size()) {
        return false;
    }

    return std::equal(suffix.rbegin(), suffix.rend(), value.rbegin(),
                      [](char c1, char c2) {
                          return std::tolower(static_cast<unsigned char>(c1)) ==
                                 std::tolower(static_cast<unsigned char>(c2));
                      });
}

bool StartWithNoCase(const std::string& value, const std::string& preffix) {
    if (preffix.size() > value.size()) {
        return false;
    }
    for (size_t i = 0; i < preffix.size() && i < value.size(); i++) {
        if (std::tolower(static_cast<unsigned char>(value[i])) !=
            std::tolower(static_cast<unsigned char>(preffix[i]))) {
            return false;
        }
    }
    return true;
}

bool ContainsNoCase(const std::string& str, const std::string& needle) {
    if (needle.empty()) return true;

    auto result = std::ranges::search(str, needle,
                                      [](char c1, char c2) {
                                          return std::tolower(static_cast<unsigned char>(c1)) ==
                                                 std::tolower(static_cast<unsigned char>(c2));
                                      });

    return !result.empty();
}

bool EqualNoCase(const std::string& a, const std::string& b) {
    return std::ranges::equal(a, b, [](char c1, char c2) {
        return std::tolower(static_cast<unsigned char>(c1)) ==
               std::tolower(static_cast<unsigned char>(c2));
    });
}
}  // namespace nano_edr
