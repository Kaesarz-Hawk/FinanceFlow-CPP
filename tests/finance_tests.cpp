#include "finance/finance_service.hpp"
#include "finance/dates.hpp"
#include "finance/legacy_importer.hpp"
#include "finance/money.hpp"
#include "finance/user_repository.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

TEST_CASE("user repository registers and authenticates a user") {
    const auto path = std::filesystem::temp_directory_path() / "finance-flow-users-test";
    std::filesystem::remove_all(path);
    {
        finance::UserRepository users(path);
        CHECK(users.register_user("test-user", "test-password"));
        CHECK(users.authenticate("test-user", "test-password"));
        CHECK_FALSE(users.authenticate("test-user", "wrong"));
        CHECK_FALSE(users.register_user("short", "short"));
    }
    std::filesystem::remove_all(path);
}

TEST_CASE("finance service persists transactions") {
    const auto directory = std::filesystem::temp_directory_path() / "finance-flow-service-test";
    std::filesystem::create_directories(directory);
    {
        finance::UserRepository users(directory);
        REQUIRE(users.register_user("test-user", "test-password"));
        finance::FinanceService service("test-user", directory);
        finance::Transaction transaction;
        transaction.type = finance::TransactionType::income;
        transaction.amount_minor = 4550;
        transaction.category = "Salary|Bonus";
        transaction.note = std::string(400, '@') + "|note";
        transaction.date = "2026-01-01";
        service.add_transaction(transaction);
        CHECK(service.transactions().size() == 1);
        CHECK(service.balance_info().income_minor == 4550);
        std::vector<finance::Transaction> period;
        const auto report = service.report_for_period("2026", 1, period);
        CHECK(report.income_minor == 4550);
        CHECK(report.expense_minor == 0);
        CHECK(report.savings_minor == 4550);
        auto invalid_edit = transaction;
        invalid_edit.amount_minor = -1;
        CHECK_THROWS(service.edit_transaction(service.transactions()[0].id, invalid_edit));
    }
    {
        finance::FinanceService reloaded("test-user", directory);
        REQUIRE(reloaded.transactions().size() == 1);
        CHECK(reloaded.transactions()[0].amount_minor == 4550);
        CHECK(reloaded.transactions()[0].category == "Salary|Bonus");
        CHECK(reloaded.transactions()[0].note.size() == 405);
    }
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
    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);
    {
        finance::UserRepository users(directory);
        REQUIRE(users.register_user("budget-user", "test-password"));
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
        CHECK(service.delete_budget("FOOD"));
        CHECK(service.budget_status().empty());
    }
    std::filesystem::remove_all(directory);
}

TEST_CASE("CSV export quotes cells and protects spreadsheet formulas") {
    const auto directory = std::filesystem::temp_directory_path() / "finance-flow-csv-test";
    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);
    {
        finance::UserRepository users(directory);
        REQUIRE(users.register_user("csv-user", "test-password"));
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
    }
    std::filesystem::remove_all(directory);
}

TEST_CASE("similar usernames use separate database accounts") {
    const auto directory = std::filesystem::temp_directory_path() / "finance-flow-isolation-test";
    std::filesystem::create_directories(directory);
    {
        finance::UserRepository users(directory);
        REQUIRE(users.register_user("a.b", "test-password"));
        REQUIRE(users.register_user("a_b", "test-password"));
        finance::FinanceService dotted("a.b", directory);
        finance::FinanceService underscored("a_b", directory);
        finance::Transaction tx;
        tx.amount_minor = 100;
        tx.category = "Test";
        tx.date = "2024-01-01";
        dotted.add_transaction(tx);
        CHECK(underscored.transactions().empty());
    }
    std::filesystem::remove_all(directory);
}

TEST_CASE("legacy importer hashes short passwords and is idempotent") {
    const auto root = std::filesystem::temp_directory_path() / "finance-flow-import-test";
    const auto source = root / "legacy";
    const auto database = root / "database";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(source);
    {
        std::ofstream users(source / "users.txt");
        users << "legacy-user|pw\n";
        std::ofstream transactions(source / "finance_db_legacy-user.txt");
        transactions << "id-1|Income|1.23457e+06|Salary|legacy note|2024-02-29\n";
        transactions << "id-2|Expense|9.999|Food|rounded|2024-01-01\n";
        transactions << "bad|Expense|n/a|Food|broken|2024-01-01\n";
        std::ofstream budgets(source / "budget_db_legacy-user.txt");
        budgets << "Food|500.00\n";
    }
    finance::LegacyImporter importer(database);
    const auto report = importer.import_account(source, "legacy-user");
    REQUIRE(report.imported);
    CHECK(report.transactions_imported == 2);
    CHECK(report.malformed_lines == 1);
    CHECK(report.scientific_amounts_seen);
    {
        finance::UserRepository users(database);
        CHECK(users.authenticate("legacy-user", "pw"));
        finance::FinanceService service("legacy-user", database);
        REQUIRE(service.transactions().size() == 2);
        CHECK(service.transactions()[0].amount_minor == 123457000);
        CHECK(service.transactions()[1].amount_minor == 1000);
    }
    CHECK_FALSE(importer.import_account(source, "legacy-user").imported);
    std::filesystem::remove_all(root);
}
