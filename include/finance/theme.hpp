#pragma once

#include <FL/Enumerations.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Input.H>

namespace finance::theme {
Fl_Color background();
Fl_Color card();
Fl_Color input();
Fl_Color primary();
Fl_Color success();
Fl_Color danger();
Fl_Color text();
Fl_Color subtext();
void style_button(Fl_Button* button, Fl_Color color);
void style_input(Fl_Input* input_widget);
}  // namespace finance::theme
