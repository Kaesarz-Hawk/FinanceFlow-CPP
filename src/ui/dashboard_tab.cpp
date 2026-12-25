#include "finance/main_window.hpp"
#include "finance/chart_widget.hpp"
#include "finance/theme.hpp"
#include "finance/money.hpp"

#include <cstdio>
#include <sstream>

namespace finance {

DashboardTab::DashboardTab(int x, int y, int w, int h, FinanceService& service)
    : Fl_Group(x, y, w, h, "Dashboard"), service_(service) {
    color(theme::background());
    begin();
    auto* chart_card = new Fl_Group(20, 50, 240, 260);
    chart_card->box(FL_RFLAT_BOX);
    chart_card->color(theme::card());
    chart_card->begin();
    auto* title = new Fl_Box(20, 60, 240, 30, "Cash Flow");
    title->labelcolor(theme::text());
    title->labelfont(FL_HELVETICA_BOLD);
    chart_ = new ChartWidget(40, 95, 200, 200);
    chart_card->end();

    const auto stat = [&](int y, const char* caption, Fl_Color color_value, Fl_Box*& value) {
        auto* group = new Fl_Group(280, y, 240, 80);
        group->box(FL_RFLAT_BOX);
        group->color(theme::card());
        group->begin();
        auto* label = new Fl_Box(290, y + 5, 220, 20, caption);
        label->labelcolor(theme::subtext());
        label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        value = new Fl_Box(290, y + 25, 220, 35, "$0.00");
        value->labelfont(FL_HELVETICA_BOLD);
        value->labelsize(20);
        value->labelcolor(color_value);
        value->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        group->end();
    };
    stat(50, "TOTAL INCOME", theme::success(), income_);
    stat(140, "TOTAL EXPENSE", theme::danger(), expense_);
    stat(230, "CURRENT BALANCE", theme::primary(), balance_);

    auto* insights_card = new Fl_Group(540, 50, 240, 260);
    insights_card->box(FL_RFLAT_BOX);
    insights_card->color(theme::card());
    insights_card->begin();
    auto* insights_title = new Fl_Box(540, 60, 240, 30, "Insights");
    insights_title->labelfont(FL_HELVETICA_BOLD);
    insights_title->labelcolor(theme::text());
    insights_ = new Fl_Multiline_Output(550, 90, 220, 210);
    insights_->box(FL_NO_BOX);
    insights_->color(theme::card());
    insights_->textcolor(theme::subtext());
    insights_->wrap(1);
    insights_card->end();
    end();
}

void DashboardTab::refresh() {
    const ReportStats stats = service_.balance_info();
    char text[64];
    std::snprintf(text, sizeof(text), "$%s", format_money(stats.income_minor).c_str());
    income_->copy_label(text);
    std::snprintf(text, sizeof(text), "$%s", format_money(stats.expense_minor).c_str());
    expense_->copy_label(text);
    std::snprintf(text, sizeof(text), "$%s", format_money(stats.savings_minor).c_str());
    balance_->copy_label(text);
    chart_->values(static_cast<double>(stats.income_minor),
                   static_cast<double>(stats.expense_minor));
    std::ostringstream suggestions;
    if (stats.savings_minor < 0) {
        suggestions << "Warning: You are spending more than you earn.\n";
    } else if (stats.income_minor > 0 && stats.savings_minor < stats.income_minor / 5) {
        suggestions << "Tip: Try to save at least 20% of your income.\n";
    } else {
        suggestions << "Great job! Your savings rate is healthy.\n";
    }
    for (const auto& budget : service_.budget_status()) {
        if (budget.spent_minor > budget.limit_minor) {
            suggestions << "! Over budget in " << budget.category << '\n';
        }
    }
    insights_->value(suggestions.str().c_str());
}

}  // namespace finance
