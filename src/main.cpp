#include "finance/main_window.hpp"

#include <FL/Fl.H>
#include <FL/fl_ask.H>

int main() {
    Fl::scheme("gtk+");
    finance::LoginWindow login;
    while (true) {
        login.show();
        while (login.shown()) {
            Fl::wait();
        }
        if (!login.authenticated()) {
            return 0;
        }
        bool logged_out = false;
        finance::MainWindow window(login.username(), [&] {
            logged_out = true;
            login.reset();
            login.show();
        });
        window.show();
        while (window.shown() && !logged_out) {
            Fl::wait();
        }
        if (!logged_out) {
            return 0;
        }
    }
}
