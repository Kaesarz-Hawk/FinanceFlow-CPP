#include "finance/main_window.hpp"

#include <FL/Fl.H>
#include <FL/fl_ask.H>

#include <exception>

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
        try {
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
        } catch (const std::exception& error) {
            fl_alert("Could not open FinanceFlow: %s", error.what());
            return 1;
        }
    }
}
