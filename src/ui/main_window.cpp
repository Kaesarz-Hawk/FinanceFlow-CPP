#include "finance/main_window.hpp"
#include "finance/theme.hpp"

#include <FL/Fl_Tabs.H>

namespace finance {

MainWindow::MainWindow(const std::string& username, std::function<void()> logout)
    : Fl_Double_Window(800, 600, "FinanceFlow"), service_(username), logout_(std::move(logout)) {
    color(theme::background());
    auto* tabs = new Fl_Tabs(0, 0, 800, 600);
    tabs->color(theme::card());
    tabs->begin();
    dashboard_ = new DashboardTab(0, 30, 800, 570, service_);
    new AddTransactionTab(0, 30, 800, 570, service_, [this] { refresh_all(); });
    history_ = new TransactionHistoryTab(0, 30, 800, 570, service_, [this] { refresh_all(); });
    budgets_ = new BudgetTab(0, 30, 800, 570, service_, [this] { refresh_all(); });
    reports_ = new ReportsTab(0, 30, 800, 570, service_);
    tabs->end();
    auto* logout_button = new Fl_Button(680, 0, 110, 28, "Logout");
    theme::style_button(logout_button, theme::danger());
    logout_button->callback(
        [](Fl_Widget*, void* data) {
            auto* self = static_cast<MainWindow*>(data);
            self->hide();
            self->logout_();
        },
        this);
    resizable(tabs);
    end();
    refresh_all();
}

void MainWindow::refresh_all() {
    dashboard_->refresh();
    history_->refresh();
    budgets_->refresh();
    reports_->refresh();
}

}  // namespace finance
