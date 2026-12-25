#include "finance/money.hpp"
#include "finance/validation.hpp"

#include <limits>
#include <stdexcept>

namespace finance {

std::int64_t parse_money(const std::string& input) {
    const std::string text = trim(input);
    if (text.empty()) {
        throw std::invalid_argument("Amount is required.");
    }
    std::size_t position = 0;
    bool negative = false;
    if (text[position] == '+' || text[position] == '-') {
        negative = text[position] == '-';
        ++position;
    }
    if (position == text.size()) {
        throw std::invalid_argument("Enter a valid amount with at most two decimal places.");
    }
    std::int64_t whole = 0;
    bool digit_seen = false;
    while (position < text.size() && text[position] >= '0' && text[position] <= '9') {
        digit_seen = true;
        const int digit = text[position++] - '0';
        if (whole > (std::numeric_limits<std::int64_t>::max() / 100 - digit) / 10) {
            throw std::out_of_range("Amount is too large.");
        }
        whole = whole * 10 + digit;
    }
    int fraction = 0;
    if (position < text.size() && text[position] == '.') {
        ++position;
        if (position == text.size() || text.size() - position > 2) {
            throw std::invalid_argument("Enter a valid amount with at most two decimal places.");
        }
        for (int place = 10; position < text.size(); place /= 10) {
            const char ch = text[position++];
            if (ch < '0' || ch > '9') {
                throw std::invalid_argument(
                    "Enter a valid amount with at most two decimal places.");
            }
            fraction += (ch - '0') * place;
        }
    }
    if (!digit_seen || position != text.size()) {
        throw std::invalid_argument("Enter a valid amount with at most two decimal places.");
    }
    const std::int64_t max_value = std::numeric_limits<std::int64_t>::max();
    if (whole == max_value / 100 && fraction > max_value % 100) {
        throw std::out_of_range("Amount is too large.");
    }
    const std::int64_t result = whole * 100 + fraction;
    return negative ? -result : result;
}

std::string format_money(std::int64_t minor_units) {
    const bool negative = minor_units < 0;
    const std::uint64_t magnitude = negative ? static_cast<std::uint64_t>(-(minor_units + 1)) + 1
                                             : static_cast<std::uint64_t>(minor_units);
    return std::string(negative ? "-" : "") + std::to_string(magnitude / 100) + "." +
           (magnitude % 100 < 10 ? "0" : "") + std::to_string(magnitude % 100);
}

}  // namespace finance
