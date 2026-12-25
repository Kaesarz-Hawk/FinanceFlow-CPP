#include "finance/validation.hpp"

#include <algorithm>
#include <cctype>

namespace finance {

std::string trim(const std::string& value) {
    auto first = std::find_if_not(value.begin(), value.end(),
                                  [](unsigned char ch) { return std::isspace(ch) != 0; });
    auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
                    return std::isspace(ch) != 0;
                }).base();
    return first < last ? std::string(first, last) : std::string();
}

std::string category_key(const std::string& value) {
    std::string result = trim(value);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return result;
}

std::string escape_browser_text(const std::string& value) {
    std::string result;
    result.reserve(value.size());
    for (char ch : value) {
        result.push_back(ch);
        if (ch == '@') {
            result.push_back('@');
        }
    }
    return result;
}

std::size_t utf8_character_count(const std::string& value) {
    std::size_t count = 0;
    for (unsigned char ch : value) {
        if ((ch & 0xc0) != 0x80) {
            ++count;
        }
    }
    return count;
}

}  // namespace finance
