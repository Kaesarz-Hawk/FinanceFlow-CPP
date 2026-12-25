#pragma once

#include "finance/finance_service.hpp"
#include "finance/user_repository.hpp"

#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Multiline_Output.H>

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <vector>

namespace finance {

class ChartWidget;

class LoginWindow : public Fl_Double_Window {
   public:
    LoginWindow();
    bool authenticated() const;
    const std::string& username() const;
    void reset();

   private:
    Fl_Input* username_input_ = nullptr;
    Fl_Input* password_input_ = nullptr;
    Fl_Input* confirmation_input_ = nullptr;
    std::string username_;
    bool authenticated_ = false;
    void login();
    void register_user();
    void import_legacy();
};

class DashboardTab : public Fl_Group {
   public:
    DashboardTab(int x, int y, int w, int h, FinanceService& service);
    void refresh();

   private:
    FinanceService& service_;
    Fl_Box* income_ = nullptr;
    Fl_Box* expense_ = nullptr;
    Fl_Box* balance_ = nullptr;
    Fl_Multiline_Output* insights_ = nullptr;
    ChartWidget* chart_ = nullptr;
};

class AddTransactionTab : public Fl_Group {
   public:
    AddTransactionTab(int x, int y, int w, int h, FinanceService& service,
                      std::function<void()> changed);

   private:
    FinanceService& service_;
    std::function<void()> changed_;
    Fl_Choice* type_ = nullptr;
    Fl_Input* amount_ = nullptr;
    Fl_Input* category_ = nullptr;
    Fl_Input* note_ = nullptr;
    Fl_Input* date_ = nullptr;
    Fl_Button* save_ = nullptr;
};

class TransactionHistoryTab : public Fl_Group {
   public:
    TransactionHistoryTab(int x, int y, int w, int h, FinanceService& service,
                          std::function<void()> changed);
    void refresh();

   private:
    FinanceService& service_;
    std::function<void()> changed_;
    Fl_Choice* filter_ = nullptr;
    Fl_Hold_Browser* browser_ = nullptr;
    std::vector<std::string> ids_;
};

class BudgetTab : public Fl_Group {
   public:
    BudgetTab(int x, int y, int w, int h, FinanceService& service, std::function<void()> changed);
    void refresh();

   private:
    FinanceService& service_;
    std::function<void()> changed_;
    Fl_Input* category_ = nullptr;
    Fl_Input* limit_ = nullptr;
    Fl_Choice* period_ = nullptr;
    Fl_Hold_Browser* browser_ = nullptr;
    std::vector<std::string> displayed_categories_;
};

class ReportsTab : public Fl_Group {
   public:
    ReportsTab(int x, int y, int w, int h, FinanceService& service);
    void refresh();

   private:
    FinanceService& service_;
    Fl_Choice* year_ = nullptr;
    Fl_Choice* month_ = nullptr;
    Fl_Box* totals_ = nullptr;
    Fl_Hold_Browser* browser_ = nullptr;
};

class MainWindow : public Fl_Double_Window {
   public:
    explicit MainWindow(const std::string& username, std::function<void()> logout);

   private:
    FinanceService service_;
    DashboardTab* dashboard_ = nullptr;
    TransactionHistoryTab* history_ = nullptr;
    BudgetTab* budgets_ = nullptr;
    ReportsTab* reports_ = nullptr;
    void refresh_all();
    std::function<void()> logout_;
};

}  // namespace finance
