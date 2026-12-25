#pragma once

#include <string>
#include <cstdint>
#include <vector>

namespace finance {

enum class TransactionType { income, expense };

struct Transaction {
    std::string id;
    TransactionType type = TransactionType::expense;
    std::int64_t amount_minor = 0;
    std::string category;
    std::string note;
    std::string date;
};

struct Budget {
    std::string category;
    std::int64_t limit_minor = 0;
    std::int64_t spent_minor = 0;
};

struct ReportStats {
    std::int64_t income_minor = 0;
    std::int64_t expense_minor = 0;
    std::int64_t savings_minor = 0;
};

}  // namespace finance
