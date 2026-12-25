#pragma once

#include <string>
#include <vector>

namespace finance {

enum class TransactionType { income, expense };

struct Transaction {
    std::string id;
    TransactionType type = TransactionType::expense;
    double amount = 0.0;
    std::string category;
    std::string note;
    std::string date;
};

struct Budget {
    std::string category;
    double limit = 0.0;
    double spent = 0.0;
};

struct ReportStats {
    double income = 0.0;
    double expense = 0.0;
    double savings = 0.0;
};

}
