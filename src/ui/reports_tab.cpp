#include "finance/main_window.hpp"
#include "finance/theme.hpp"
#include "finance/money.hpp"
#include "finance/validation.hpp"

#include <FL/Fl_Button.H>

#include <cstdio>
#include <vector>

namespace finance {

ReportsTab::ReportsTab(int x, int y, int w, int h, FinanceService& service)
    : Fl_Group(x, y, w, h, "Monthly Reports"), service_(service) {
    color(theme::background());
    begin();
    year_ = new Fl_Choice(40, 65, 100, 30);
    month_ = new Fl_Choice(160, 65, 120, 30);
    month_->add("All");
    const char* months[] = {"01 - Jan", "02 - Feb", "03 - Mar", "04 - Apr", "05 - May", "06 - Jun",
                            "07 - Jul", "08 - Aug", "09 - Sep", "10 - Oct", "11 - Nov", "12 - Dec"};
    for (const char* month : months) {
        month_->add(month);
    }
    month_->value(0);
    auto* analyze = new Fl_Button(300, 65, 120, 30, "Analyze");
    theme::style_button(analyze, theme::primary());
    analyze->callback([](Fl_Widget*, void* data) { static_cast<ReportsTab*>(data)->refresh(); },
                      this);
    totals_ = new Fl_Box(20, 120, 760, 60, "");
    totals_->labelcolor(theme::text());
    browser_ = new Fl_Hold_Browser(20, 200, 760, 330);
    browser_->box(FL_FLAT_BOX);
    browser_->color(theme::card());
    browser_->textcolor(theme::text());
    browser_->textfont(FL_COURIER);
    end();
    refresh();
}

void ReportsTab::refresh() {
    const std::string selected_year = year_->text() == nullptr ? "" : year_->text();
    year_->clear();
    for (const auto& year : service_.available_years()) {
        year_->add(year.c_str());
    }
    int selected = 0;
    for (int index = 0; index < year_->size(); ++index) {
        const char* item = year_->text(index);
        if (item != nullptr && selected_year == item) {
            selected = index;
            break;
        }
    }
    if (year_->size() > 0) {
        year_->value(selected);
    }
    browser_->clear();
    if (year_->text() == nullptr) {
        return;
    }
    std::vector<Transaction> period;
    const ReportStats stats = service_.report_for_period(year_->text(), month_->value(), period);
    char totals[256];
    std::snprintf(totals, sizeof(totals), "Income: $%s    Expense: $%s    Savings: $%s",
                  format_money(stats.income_minor).c_str(),
                  format_money(stats.expense_minor).c_str(),
                  format_money(stats.savings_minor).c_str());
    totals_->copy_label(totals);
    for (const auto& tx : period) {
        const std::string line = tx.date + " | " + transaction_type_name(tx.type) + " | $" +
                                 format_money(tx.amount_minor) + " | " + tx.category;
        browser_->add(escape_browser_text(line).c_str());
    }
    if (period.empty()) {
        browser_->add("No records found.");
    }
}

}  // namespace finance
