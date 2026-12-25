#include "finance/main_window.hpp"
#include "finance/theme.hpp"
#include "finance/paths.hpp"

#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <FL/fl_ask.H>

#include <filesystem>

namespace finance {
namespace {

std::filesystem::path user_file() {
    return user_data_directory() / "users.txt";
}

}

LoginWindow::LoginWindow() : Fl_Double_Window(400, 350, "FinanceFlow Login") {
    color(theme::background());
    auto* heading = new Fl_Box(0, 30, 400, 50, "Welcome Back");
    heading->labelfont(FL_HELVETICA_BOLD);
    heading->labelsize(24);
    heading->labelcolor(theme::text());
    auto* card = new Fl_Group(40, 100, 320, 220);
    card->box(FL_RFLAT_BOX);
    card->color(theme::card());
    card->begin();
    username_input_ = new Fl_Input(70, 140, 260, 35, "Username");
    theme::style_input(username_input_);
    username_input_->align(FL_ALIGN_TOP_LEFT);
    password_input_ = new Fl_Input(70, 210, 260, 35, "Password");
    theme::style_input(password_input_);
    password_input_->align(FL_ALIGN_TOP_LEFT);
    password_input_->type(FL_SECRET_INPUT);
    auto* login_button = new Fl_Button(70, 270, 120, 35, "Login");
    theme::style_button(login_button, theme::primary());
    login_button->callback([](Fl_Widget*, void* data) {
        static_cast<LoginWindow*>(data)->login();
    }, this);
    auto* register_button = new Fl_Button(210, 270, 120, 35, "Register");
    theme::style_button(register_button, theme::success());
    register_button->callback([](Fl_Widget*, void* data) {
        static_cast<LoginWindow*>(data)->register_user();
    }, this);
    card->end();
    end();
}

bool LoginWindow::authenticated() const { return authenticated_; }
const std::string& LoginWindow::username() const { return username_; }

void LoginWindow::login() {
    UserRepository repository(user_file());
    if (!repository.authenticate(username_input_->value(), password_input_->value())) {
        fl_alert("%s", "Invalid username or password.");
        return;
    }
    username_ = username_input_->value();
    authenticated_ = true;
    hide();
}

void LoginWindow::register_user() {
    const std::string username = username_input_->value();
    const std::string password = password_input_->value();
    if (username.empty() || password.empty()) {
        fl_alert("%s", "Username and password cannot be empty.");
        return;
    }
    if (!UserRepository(user_file()).register_user(username, password)) {
        fl_alert("%s", "Could not register this account. The username may already exist.");
    } else {
        fl_message("%s", "Registered. Please log in.");
    }
}

}
