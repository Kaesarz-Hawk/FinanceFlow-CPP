#include "finance/finance_service.hpp"
#include "finance/user_repository.hpp"

#include <doctest/doctest.h>

#include <filesystem>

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
    transaction.amount = 45.50;
    transaction.category = "Salary";
    transaction.note = "Test";
    transaction.date = "2026-01-01";
    service.add_transaction(transaction);
    CHECK(service.transactions().size() == 1);
    CHECK(service.balance_info().income == doctest::Approx(45.50));
    std::filesystem::remove_all(directory);
}
