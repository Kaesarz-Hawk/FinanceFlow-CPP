#pragma once

#include <FL/Fl_Widget.H>

namespace finance {

class ChartWidget : public Fl_Widget {
   public:
    ChartWidget(int x, int y, int width, int height);
    void values(double income, double expense);

   private:
    double income_ = 0.0;
    double expense_ = 0.0;
    void draw() override;
};

}  // namespace finance
