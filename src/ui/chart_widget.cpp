#include "finance/chart_widget.hpp"
#include "finance/theme.hpp"

#include <FL/fl_draw.H>

namespace finance {

ChartWidget::ChartWidget(int x, int y, int width, int height) : Fl_Widget(x, y, width, height) {}

void ChartWidget::values(double income, double expense) {
    income_ = income;
    expense_ = expense;
    redraw();
}

void ChartWidget::draw() {
    fl_color(theme::card());
    fl_rectf(x(), y(), w(), h());
    const double total = income_ + expense_;
    if (total <= 0.0) {
        fl_color(theme::subtext());
        fl_draw("No Data", x(), y() + h() / 2, w(), 20, FL_ALIGN_CENTER);
        return;
    }
    const int diameter = (w() < h() ? w() : h()) - 24;
    const int center_x = x() + w() / 2;
    const int center_y = y() + h() / 2;
    const int radius = diameter / 2;
    const double income_end = income_ / total * 360.0;
    fl_color(theme::success());
    fl_pie(center_x - radius, center_y - radius, diameter, diameter, 0.0, income_end);
    fl_color(theme::danger());
    fl_pie(center_x - radius, center_y - radius, diameter, diameter, income_end, 360.0);
    fl_color(theme::card());
    fl_pie(center_x - radius / 2, center_y - radius / 2, radius, radius, 0.0, 360.0);
}

}  // namespace finance
