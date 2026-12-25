#include "finance/main_window.hpp"

#include <FL/Fl.H>
#include <FL/fl_ask.H>

int main() {
    Fl::scheme("gtk+");
    finance::LoginWindow login;
    login.show();
    while (login.shown()) {
        Fl::wait();
    }
    if (!login.authenticated()) {
        return 0;
    }
    finance::MainWindow window(login.username());
    window.show();
    return Fl::run();
}
