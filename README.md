# FinanceFlow

### A simple desktop app for tracking income, expenses, and budgets.

[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus)](https://isocpp.org/)
[![FLTK](https://img.shields.io/badge/GUI-FLTK-4B6EAF?style=flat-square)](https://www.fltk.org/)
[![Windows and Linux](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-2ea44f?style=flat-square)](#quick-start)
[![MIT License](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![GitHub stars](https://img.shields.io/github/stars/Kaesarz-Hawk/FinanceFlow-CPP?style=flat-square)](https://github.com/Kaesarz-Hawk/FinanceFlow-CPP/stargazers)

FinanceFlow is a lightweight C++17 desktop finance tracker with a dark FLTK interface. Record transactions, set category budgets, review monthly totals, and export your ledger to CSV—all from a local desktop app.

> **Privacy and security:** FinanceFlow stores account passwords and financial records as plain text in local files. It does not encrypt them. Use sample data only; do not enter real passwords or sensitive financial information.

## Features

- **Transaction ledger:** Add, edit, delete, and filter income and expense records.
- **Budget tracking:** Set category limits and see spending against each limit.
- **Dashboard:** Review income, expenses, balance, and a cash-flow chart.
- **Monthly reports:** Filter records by year and month and compare income, expenses, and savings.
- **CSV export:** Export transactions for use in a spreadsheet.
- **Local-first storage:** No account service, cloud sync, or network connection is required.
- **Rule-based tips:** The dashboard shows simple savings and over-budget prompts; these are not AI-generated or financial advice.

## Quick start

### Windows (MSYS2 UCRT64)

Install the UCRT64 C++ compiler and FLTK package from the MSYS2 UCRT64 terminal:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-fltk
```

From the repository root, build and run the app:

```bash
mkdir -p build data
g++ -std=c++17 "FinnaceManager Aplication/main/FinaceManager.cpp" -o build/FinanceManager.exe $(fltk-config --cxxflags --ldflags)
cd data
../build/FinanceManager.exe
```

### Linux (Debian/Ubuntu)

Install the compiler and FLTK development files:

```bash
sudo apt-get update
sudo apt-get install g++ libfltk1.3-dev
```

Build and run from the repository root:

```bash
mkdir -p build data
g++ -std=c++17 "FinnaceManager Aplication/main/FinaceManager.cpp" -o build/FinanceManager $(fltk-config --cxxflags --ldflags)
cd data
../build/FinanceManager
```

The app opens a login window. Register a local account, sign in, then use the **New Transaction**, **Transactions**, **Budgeting**, and **Monthly Reports** tabs. Export a CSV from the Transactions tab.

## Data files

The app reads and writes files in its **current working directory**:

- `users.txt` — local account names and plain-text passwords
- `finance_db_<user>.txt` — transactions
- `budget_db_<user>.txt` — category budgets
- `finance_export_<user>.csv` — exported transactions

The build commands above run the app from an ignored `data/` directory so generated records stay out of the source tree. Keep backups in a private location and never commit real account or finance data.

## Contributing

Issues and pull requests are welcome. For a change, open an issue if it affects app behavior, create a focused branch, build the application with the steps above, and describe the change and how you verified it in your pull request. Please use sample data when testing.

## License

Distributed under the [MIT License](LICENSE).
