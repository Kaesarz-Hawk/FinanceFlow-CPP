#include "finance/main_window.hpp"
#include "finance/theme.hpp"
#include "finance/dates.hpp"
#include "finance/money.hpp"
#include "finance/validation.hpp"

#include <FL/Fl_Button.H>
#include <FL/Fl_Float_Input.H>
#include <FL/fl_ask.H>
#include <FL/fl_file_chooser.H>

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace finance {
namespace {

Transaction read_form(Fl_Choice* type, Fl_Input* amount, Fl_Input* category, Fl_Input* note,
                      Fl_Input* date) {
    Transaction result;
    result.type = parse_transaction_type(type->text() == nullptr ? "Expense" : type->text());
    result.amount_minor = parse_money(amount->value());
    result.category = trim(category->value());
    result.note = trim(note->value());
    result.date = trim(date->value());
    return result;
}

}  // namespace

AddTransactionTab::AddTransactionTab(int x, int y, int w, int h, FinanceService& service,
                                     std::function<void()> changed)
    : Fl_Group(x, y, w, h, "New Transaction"), service_(service), changed_(std::move(changed)) {
    color(theme::background());
    begin();
    auto* card = new Fl_Group(200, 60, 400, 450);
    card->box(FL_RFLAT_BOX);
    card->color(theme::card());
    card->begin();
    auto* heading = new Fl_Box(200, 70, 400, 40, "Add Record");
    heading->labelfont(FL_HELVETICA_BOLD);
    heading->labelsize(18);
    heading->labelcolor(theme::text());
    type_ = new Fl_Choice(250, 130, 300, 30, "Type");
    type_->add("Income");
    type_->add("Expense");
    type_->value(0);
    amount_ = new Fl_Float_Input(250, 190, 300, 30, "Amount ($)");
    category_ = new Fl_Input(250, 250, 300, 30, "Category");
    note_ = new Fl_Input(250, 310, 300, 30, "Note");
    date_ = new Fl_Input(250, 370, 300, 30, "Date (YYYY-MM-DD)");
    amount_->align(FL_ALIGN_TOP_LEFT);
    category_->align(FL_ALIGN_TOP_LEFT);
    note_->align(FL_ALIGN_TOP_LEFT);
    date_->align(FL_ALIGN_TOP_LEFT);
    theme::style_input(amount_);
    theme::style_input(category_);
    theme::style_input(note_);
    theme::style_input(date_);
    date_->value(current_date().c_str());
    save_ = new Fl_Button(250, 430, 300, 40, "Save Record");
    theme::style_button(save_, theme::primary());
    save_->callback(
        [](Fl_Widget*, void* data) {
            auto* self = static_cast<AddTransactionTab*>(data);
            try {
                self->service_.add_transaction(read_form(
                    self->type_, self->amount_, self->category_, self->note_, self->date_));
                self->amount_->value("");
                self->category_->value("");
                self->note_->value("");
                self->date_->value(current_date().c_str());
                self->changed_();
                fl_message("%s", "Transaction saved.");
            } catch (const std::exception& error) {
                fl_alert("%s", error.what());
            }
        },
        this);
    amount_->when(FL_WHEN_ENTER_KEY_ALWAYS);
    amount_->callback(
        [](Fl_Widget*, void* data) { static_cast<AddTransactionTab*>(data)->save_->do_callback(); },
        this);
    card->end();
    end();
}

TransactionHistoryTab::TransactionHistoryTab(int x, int y, int w, int h, FinanceService& service,
                                             std::function<void()> changed)
    : Fl_Group(x, y, w, h, "Transactions"), service_(service), changed_(std::move(changed)) {
    color(theme::background());
    begin();
    filter_ = new Fl_Choice(20, 50, 150, 30);
    filter_->add("All");
    filter_->add("Income");
    filter_->add("Expense");
    filter_->value(0);
    filter_->callback(
        [](Fl_Widget*, void* data) { static_cast<TransactionHistoryTab*>(data)->refresh(); }, this);
    auto* export_button = new Fl_Button(630, 50, 150, 30, "Export CSV");
    theme::style_button(export_button, theme::success());
    export_button->callback(
        [](Fl_Widget*, void* data) {
            auto* self = static_cast<TransactionHistoryTab*>(data);
            const char* path = fl_file_chooser("Export CSV", "*.csv", "finance_export.csv");
            if (path == nullptr) {
                return;
            }
            try {
                self->service_.export_csv(path);
                fl_message("%s", "CSV exported.");
            } catch (const std::exception& error) {
                fl_alert("%s", error.what());
            }
        },
        this);
    browser_ = new Fl_Hold_Browser(20, 90, 760, 400);
    browser_->box(FL_FLAT_BOX);
    browser_->color(theme::card());
    browser_->textfont(FL_COURIER);
    browser_->textsize(13);
    browser_->textcolor(theme::text());
    auto* edit = new Fl_Button(20, 500, 120, 30, "Edit Selected");
    theme::style_button(edit, fl_rgb_color(243, 156, 18));
    edit->callback(
        [](Fl_Widget*, void* data) {
            auto* self = static_cast<TransactionHistoryTab*>(data);
            const int row = self->browser_->value() - 1;
            if (row < 0 || static_cast<std::size_t>(row) >= self->ids_.size()) {
                return;
            }
            const auto& records = self->service_.transactions();
            const auto found =
                std::find_if(records.begin(), records.end(), [&](const Transaction& tx) {
                    return tx.id == self->ids_[static_cast<std::size_t>(row)];
                });
            if (found == records.end()) {
                return;
            }
            const int type = fl_choice("Transaction type", "Income", "Expense", nullptr);
            if (type < 0) {
                return;
            }
            const char* amount = fl_input("Amount", format_money(found->amount_minor).c_str());
            if (amount == nullptr) {
                return;
            }
            const char* category = fl_input("Category", found->category.c_str());
            if (category == nullptr) {
                return;
            }
            const char* note = fl_input("Note", found->note.c_str());
            if (note == nullptr) {
                return;
            }
            const char* date = fl_input("Date (YYYY-MM-DD)", found->date.c_str());
            if (date == nullptr) {
                return;
            }
            Transaction edited = *found;
            try {
                edited.type = type == 0 ? TransactionType::income : TransactionType::expense;
                edited.amount_minor = parse_money(amount);
                edited.category = category;
                edited.note = note;
                edited.date = date;
                self->service_.edit_transaction(edited.id, edited);
                self->refresh();
                self->changed_();
            } catch (const std::exception& error) {
                fl_alert("%s", error.what());
            }
        },
        this);
    auto* remove = new Fl_Button(150, 500, 120, 30, "Delete Selected");
    theme::style_button(remove, theme::danger());
    remove->callback(
        [](Fl_Widget*, void* data) {
            auto* self = static_cast<TransactionHistoryTab*>(data);
            const int row = self->browser_->value() - 1;
            if (row < 0 || static_cast<std::size_t>(row) >= self->ids_.size()) {
                return;
            }
            if (fl_choice("%s", "No", "Yes", nullptr,
                          "Are you sure you want to delete this record?") == 1) {
                try {
                    self->service_.delete_transaction(self->ids_[static_cast<std::size_t>(row)]);
                    self->refresh();
                    self->changed_();
                } catch (const std::exception& error) {
                    fl_alert("%s", error.what());
                }
            }
        },
        this);
    end();
    refresh();
}

void TransactionHistoryTab::refresh() {
    browser_->clear();
    ids_.clear();
    for (const auto& tx :
         service_.filtered_transactions(filter_->text() == nullptr ? "All" : filter_->text())) {
        std::ostringstream line;
        line << tx.date << " | " << transaction_type_name(tx.type) << " | $"
             << format_money(tx.amount_minor) << " | " << tx.category << " | " << tx.note;
        const std::string display = escape_browser_text(line.str());
        browser_->add(display.c_str());
        ids_.push_back(tx.id);
    }
}

}  // namespace finance
