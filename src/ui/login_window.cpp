#include "finance/main_window.hpp"
#include "finance/theme.hpp"
#include "finance/paths.hpp"
#include "finance/legacy_importer.hpp"
#include "finance/validation.hpp"

#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/fl_ask.H>

#include <filesystem>
#include <exception>

namespace finance {
namespace {

std::filesystem::path user_file() {
    return user_data_directory();
}

}  // namespace

LoginWindow::LoginWindow() : Fl_Double_Window(400, 470, "FinanceFlow Login") {
    color(theme::background());
    auto* heading = new Fl_Box(0, 30, 400, 50, "Welcome Back");
    heading->labelfont(FL_HELVETICA_BOLD);
    heading->labelsize(24);
    heading->labelcolor(theme::text());
    auto* card = new Fl_Group(40, 100, 320, 330);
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
    password_input_->when(FL_WHEN_ENTER_KEY_ALWAYS);
    password_input_->callback(
        [](Fl_Widget*, void* data) { static_cast<LoginWindow*>(data)->login(); }, this);
    confirmation_input_ = new Fl_Input(70, 270, 260, 35, "Confirm password (register)");
    theme::style_input(confirmation_input_);
    confirmation_input_->align(FL_ALIGN_TOP_LEFT);
    confirmation_input_->type(FL_SECRET_INPUT);
    auto* login_button = new Fl_Button(70, 330, 120, 35, "Login");
    theme::style_button(login_button, theme::primary());
    login_button->callback([](Fl_Widget*, void* data) { static_cast<LoginWindow*>(data)->login(); },
                           this);
    auto* register_button = new Fl_Button(210, 330, 120, 35, "Register");
    theme::style_button(register_button, theme::success());
    register_button->callback(
        [](Fl_Widget*, void* data) { static_cast<LoginWindow*>(data)->register_user(); }, this);
    auto* import_button = new Fl_Button(70, 380, 260, 35, "Import Legacy Data");
    theme::style_button(import_button, theme::subtext());
    import_button->callback(
        [](Fl_Widget*, void* data) { static_cast<LoginWindow*>(data)->import_legacy(); }, this);
    card->end();
    end();
}

void LoginWindow::import_legacy() {
    if (username_input_->value()[0] == '\0') {
        fl_alert("%s", "Enter the legacy account name before importing.");
        return;
    }
    const char* directory =
        fl_dir_chooser("Choose the folder containing legacy text files", nullptr, 0);
    if (directory == nullptr) {
        return;
    }
    try {
        LegacyImporter importer;
        auto report = importer.import_account(directory, username_input_->value());
        if (report.shared_file &&
            fl_choice("%s", "Cancel", "Import for this account", nullptr,
                      "These usernames share a legacy data filename. Import the shared records "
                      "for the currently entered account?") == 1) {
            report = importer.import_account(directory, username_input_->value(), true);
        }
        std::string message = report.imported
                                  ? "Import completed. Transactions: " +
                                        std::to_string(report.transactions_imported) +
                                        ", budgets: " + std::to_string(report.budgets_imported) +
                                        ", skipped lines: " + std::to_string(report.malformed_lines)
                                  : "Import was not completed.";
        for (const auto& warning : report.warnings) {
            message += "\n" + warning;
        }
        fl_message("%s", message.c_str());
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
    }
}

bool LoginWindow::authenticated() const {
    return authenticated_;
}
const std::string& LoginWindow::username() const {
    return username_;
}
void LoginWindow::reset() {
    authenticated_ = false;
    username_.clear();
    username_input_->value("");
    password_input_->value("");
    confirmation_input_->value("");
}

void LoginWindow::login() {
    try {
        UserRepository repository(user_file());
        if (!repository.authenticate(username_input_->value(), password_input_->value())) {
            fl_alert("%s", "Invalid username or password.");
            return;
        }
        username_ = username_input_->value();
        authenticated_ = true;
        hide();
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
    }
}

void LoginWindow::register_user() {
    const std::string username = username_input_->value();
    const std::string password = password_input_->value();
    if (username.empty()) {
        fl_alert("%s", "Username cannot be empty.");
        return;
    }
    if (utf8_character_count(password) < 8) {
        fl_alert("%s", "New passwords must contain at least 8 characters.");
        return;
    }
    if (password != confirmation_input_->value()) {
        fl_alert("%s", "Password confirmation does not match.");
        return;
    }
    try {
        if (!UserRepository(user_file()).register_user(username, password)) {
            fl_alert("%s", "That username already exists.");
        } else {
            fl_message("%s", "Registered. Please log in.");
        }
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
    }
}

}  // namespace finance
