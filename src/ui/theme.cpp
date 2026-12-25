#include "finance/theme.hpp"

#include <FL/Fl_Button.H>
#include <FL/Fl_Input.H>

namespace finance::theme {

Fl_Color background() {
    return fl_rgb_color(30, 33, 40);
}
Fl_Color card() {
    return fl_rgb_color(45, 48, 58);
}
Fl_Color input() {
    return fl_rgb_color(60, 63, 75);
}
Fl_Color primary() {
    return fl_rgb_color(64, 158, 255);
}
Fl_Color success() {
    return fl_rgb_color(100, 210, 140);
}
Fl_Color danger() {
    return fl_rgb_color(255, 100, 100);
}
Fl_Color text() {
    return fl_rgb_color(240, 240, 245);
}
Fl_Color subtext() {
    return fl_rgb_color(160, 165, 180);
}

void style_button(Fl_Button* button, Fl_Color color) {
    button->color(color);
    button->labelcolor(FL_WHITE);
    button->box(FL_RFLAT_BOX);
    button->labelfont(FL_HELVETICA_BOLD);
    button->clear_visible_focus();
}

void style_input(Fl_Input* input_widget) {
    input_widget->box(FL_FLAT_BOX);
    input_widget->color(input());
    input_widget->textcolor(text());
    input_widget->selection_color(primary());
    input_widget->labelcolor(subtext());
}

}  // namespace finance::theme
