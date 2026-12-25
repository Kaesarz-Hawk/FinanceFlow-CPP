#include "finance/main_window.hpp"
#include "finance/theme.hpp"
#include "finance/money.hpp"
#include "finance/validation.hpp"
#include "finance/dates.hpp"

#include <FL/Fl_Button.H>
#include <FL/Fl_Float_Input.H>
#include <FL/fl_ask.H>

#include <cstdio>
#include <stdexcept>

namespace finance {

BudgetTab::BudgetTab(int x, int y, int w, int h, FinanceService& service,
                     std::function<void()> changed)
    : Fl_Group(x, y, w, h, "Budgeting"), service_(service), changed_(std::move(changed)) {
    color(theme::background());
    begin();
    category_ = new Fl_Input(40, 75, 200, 30, "Category Name");
    limit_ = new Fl_Float_Input(260, 75, 150, 30, "Limit ($)");
    category_->align(FL_ALIGN_TOP_LEFT);
    limit_->align(FL_ALIGN_TOP_LEFT);
    theme::style_input(category_);
    theme::style_input(limit_);
    period_ = new Fl_Choice(590, 75, 170, 30, "Month");
    period_->align(FL_ALIGN_TOP_LEFT);
    period_->labelcolor(theme::subtext());
    auto* set = new Fl_Button(430, 75, 120, 30, "Set Limit");
    theme::style_button(set, theme::primary());
    set->callback(
        [](Fl_Widget*, void* data) {
            auto* self = static_cast<BudgetTab*>(data);
            try {
                self->service_.set_budget(self->category_->value(),
                                          parse_money(self->limit_->value()));
                self->category_->value("");
                self->limit_->value("");
                self->refresh();
                self->changed_();
            } catch (const std::exception& error) {
                fl_alert("%s", error.what());
            }
        },
        this);
    period_->callback([](Fl_Widget*, void* data) { static_cast<BudgetTab*>(data)->refresh(); },
                      this);
    browser_ = new Fl_Hold_Browser(20, 150, 760, 380);
    browser_->box(FL_FLAT_BOX);
    browser_->color(theme::card());
    browser_->textcolor(theme::text());
    browser_->textfont(FL_COURIER);
    auto* remove = new Fl_Button(20, 540, 140, 30, "Delete Budget");
    theme::style_button(remove, theme::danger());
    remove->callback(
        [](Fl_Widget*, void* data) {
            auto* self = static_cast<BudgetTab*>(data);
            const int row = self->browser_->value() - 1;
            if (row < 0 || static_cast<std::size_t>(row) >= self->displayed_categories_.size()) {
                return;
            }
            if (fl_choice("Delete this budget?", "No", "Yes", nullptr) == 1) {
                try {
                    self->service_.delete_budget(
                        self->displayed_categories_[static_cast<std::size_t>(row)]);
                    self->refresh();
                    self->changed_();
                } catch (const std::exception& error) {
                    fl_alert("%s", error.what());
                }
            }
        },
        this);
    end();
    refresh();
}

void BudgetTab::refresh() {
    const std::string selected = period_->text() == nullptr ? current_month() : period_->text();
    period_->clear();
    for (const auto& year : service_.available_years()) {
        for (int month = 12; month > 0; --month) {
            const std::string value = year + "-" + (month < 10 ? "0" : "") + std::to_string(month);
            period_->add(value.c_str());
        }
    }
    int selected_index = 0;
    for (int index = 0; index < period_->size(); ++index) {
        const char* item = period_->text(index);
        if (item != nullptr && selected == item) {
            selected_index = index;
            break;
        }
    }
    if (period_->size() > 0) {
        period_->value(selected_index);
    }
    browser_->clear();
    displayed_categories_.clear();
    const std::string month = period_->text() == nullptr ? current_month() : period_->text();
    for (const auto& budget : service_.budget_status(month)) {
        const std::string line = budget.category + " | Limit: $" +
                                 format_money(budget.limit_minor) + " | Spent: $" +
                                 format_money(budget.spent_minor) + " | Left: $" +
                                 format_money(budget.limit_minor - budget.spent_minor);
        browser_->add(escape_browser_text(line).c_str());
        displayed_categories_.push_back(budget.category);
    }
}

}  // namespace finance
