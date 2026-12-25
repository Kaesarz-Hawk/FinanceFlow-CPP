#include "finance/finance_service.hpp"
#include "finance/dates.hpp"
#include "finance/money.hpp"
#include "finance/user_repository.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

TEST_CASE("user repository registers and authenticates a user") {
    const auto path = std::filesystem::temp_directory_path() / "finance-flow-users-test.txt";
    std::filesystem::remove(path);
    finance::UserRepository users(path);
    CHECK(users.register_user("test-user", "test-password"));
    CHECK(users.authenticate("test-user", "test-password"));
    CHECK_FALSE(users.authenticate("test-user", "wrong"));
    std::filesystem::remove(path);
}

TEST_CASE("finance service persists transactions") {
    const auto directory = std::filesystem::temp_directory_path() / "finance-flow-service-test";
    std::filesystem::create_directories(directory);
    std::filesystem::remove(directory / "finance_db_test-user.txt");
    finance::FinanceService service("test-user", directory);
    finance::Transaction transaction;
    transaction.type = finance::TransactionType::income;
    transaction.amount_minor = 4550;
    transaction.category = "Salary";
    transaction.note = "Test";
    transaction.date = "2026-01-01";
    service.add_transaction(transaction);
    CHECK(service.transactions().size() == 1);
    CHECK(service.balance_info().income_minor == 4550);
    std::filesystem::remove_all(directory);
}

TEST_CASE("money parsing is strict and preserves cents") {
    CHECK(finance::parse_money("1234567.89") == 123456789);
    CHECK(finance::format_money(123456789) == "1234567.89");
    CHECK_THROWS(finance::parse_money("2.345"));
    CHECK_THROWS(finance::parse_money("12abc"));
}

TEST_CASE("calendar validation includes leap years") {
    CHECK(finance::is_valid_date("2024-02-29"));
    CHECK_FALSE(finance::is_valid_date("2023-02-29"));
    CHECK_FALSE(finance::is_valid_date("2024-13-01"));
}

TEST_CASE("transaction validation, budget month and category matching") {
    const auto directory = std::filesystem::temp_directory_path() / "finance-flow-budget-test";
    std::filesystem::create_directories(directory);
    finance::FinanceService service("budget-user", directory);
    finance::Transaction expense;
    expense.type = finance::TransactionType::expense;
    expense.amount_minor = 8000;
    expense.category = " Food ";
    expense.date = finance::current_month() + "-10";
    service.add_transaction(expense);
    finance::Transaction previous = expense;
    previous.amount_minor = 50000;
    previous.date = "2020-01-10";
    service.add_transaction(previous);
    service.set_budget("food", 10000);
    const auto budgets = service.budget_status();
    REQUIRE(budgets.size() == 1);
    CHECK(budgets[0].spent_minor == 8000);
    CHECK_THROWS(service.add_transaction(finance::Transaction{
        "", finance::TransactionType::expense, -1, "Food", "", "2024-02-30"}));
    std::filesystem::remove_all(directory);
}

TEST_CASE("CSV export quotes cells and protects spreadsheet formulas") {
    const auto directory = std::filesystem::temp_directory_path() / "finance-flow-csv-test";
    std::filesystem::create_directories(directory);
    finance::FinanceService service("csv-user", directory);
    finance::Transaction tx;
    tx.amount_minor = 100;
    tx.category = "Food, \"home\"";
    tx.note = "=1+1";
    tx.date = "2024-01-01";
    service.add_transaction(tx);
    const auto path = directory / "export.csv";
    service.export_csv(path);
    std::ifstream input(path, std::ios::binary);
    const std::string content((std::istreambuf_iterator<char>(input)),
                              std::istreambuf_iterator<char>());
    CHECK(content.find("\"Food, \"\"home\"\"\"") != std::string::npos);
    CHECK(content.find("'=1+1") != std::string::npos);
    input.close();
    std::filesystem::remove_all(directory);
}

TEST_CASE("encoded usernames use separate text database paths") {
    const auto directory = std::filesystem::temp_directory_path() / "finance-flow-isolation-test";
    std::filesystem::create_directories(directory);
    finance::FinanceService dotted("a.b", directory);
    finance::FinanceService underscored("a_b", directory);
    finance::Transaction tx;
    tx.amount_minor = 100;
    tx.category = "Test";
    tx.date = "2024-01-01";
    dotted.add_transaction(tx);
    CHECK(underscored.transactions().empty());
    std::filesystem::remove_all(directory);
}
