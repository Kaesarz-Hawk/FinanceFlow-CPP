#pragma once

#include "finance/models.hpp"
#include "finance/database.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace finance {

class FinanceService {
public:
    explicit FinanceService(std::string username,
                            std::filesystem::path directory = {});

    void add_transaction(Transaction transaction);
    bool edit_transaction(const std::string& id, const Transaction& transaction);
    bool delete_transaction(const std::string& id);
    const std::vector<Transaction>& transactions() const;
    std::vector<Transaction> filtered_transactions(const std::string& type) const;
    ReportStats balance_info() const;
    void set_budget(const std::string& category, std::int64_t limit_minor);
    bool delete_budget(const std::string& category);
    std::vector<Budget> budget_status(const std::string& month = {}) const;
    std::vector<std::string> available_years() const;
    ReportStats report_for_period(const std::string& year, int month,
                                  std::vector<Transaction>& period) const;
    void export_csv(const std::filesystem::path& path) const;

private:
    Database database_;
    std::int64_t user_id_ = 0;
    std::vector<Transaction> transactions_;
    std::vector<Budget> budgets_;
    void load();
    void save_transactions() const;
    void save_budgets() const;
};

std::string transaction_type_name(TransactionType type);
TransactionType parse_transaction_type(const std::string& type);

}
