#include "finance/main_window.hpp"
#include "finance/theme.hpp"

#include <FL/Fl_Button.H>
#include <FL/Fl_Float_Input.H>
#include <FL/fl_ask.H>

#include <cstdio>
#include <stdexcept>

namespace finance {

BudgetTab::BudgetTab(int x, int y, int w, int h, FinanceService& service,
                     std::function<void()> changed)
    : Fl_Group(x, y, w, h, "Budgeting"), service_(service),
      changed_(std::move(changed)) {
    color(theme::background());
    begin();
    category_ = new Fl_Input(40, 75, 200, 30, "Category Name");
    limit_ = new Fl_Float_Input(260, 75, 150, 30, "Limit ($)");
    category_->align(FL_ALIGN_TOP_LEFT);
    limit_->align(FL_ALIGN_TOP_LEFT);
    theme::style_input(category_);
    theme::style_input(limit_);
    auto* set = new Fl_Button(430, 75, 120, 30, "Set Limit");
    theme::style_button(set, theme::primary());
    set->callback([](Fl_Widget*, void* data) {
        auto* self = static_cast<BudgetTab*>(data);
        try {
            self->service_.set_budget(self->category_->value(), std::stod(self->limit_->value()));
            self->category_->value("");
            self->limit_->value("");
            self->refresh();
            self->changed_();
        } catch (const std::exception& error) {
            fl_alert("%s", error.what());
        }
    }, this);
    browser_ = new Fl_Hold_Browser(20, 150, 760, 380);
    browser_->box(FL_FLAT_BOX);
    browser_->color(theme::card());
    browser_->textcolor(theme::text());
    browser_->textfont(FL_COURIER);
    end();
    refresh();
}

void BudgetTab::refresh() {
    browser_->clear();
    for (const auto& budget : service_.budget_status()) {
        char line[256];
        std::snprintf(line, sizeof(line), "%-15s | Limit: $%-8.2f | Spent: $%-8.2f | Left: $%.2f",
                      budget.category.c_str(), budget.limit, budget.spent,
                      budget.limit - budget.spent);
        browser_->add(line);
    }
}

}
