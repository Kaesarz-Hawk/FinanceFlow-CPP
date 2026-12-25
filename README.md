<div align="center">

<img src="docs/images/hero-banner.jpg" alt="FinanceFlow — Personal Finance, Redefined." width="100%">

<br><br>

[![CI](https://github.com/Kaesarz-Hawk/FinanceFlow-CPP/actions/workflows/ci.yml/badge.svg)](https://github.com/Kaesarz-Hawk/FinanceFlow-CPP/actions/workflows/ci.yml)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?style=for-the-badge&logo=cmake&logoColor=white)](https://cmake.org/)
[![FLTK](https://img.shields.io/badge/UI-FLTK-4B6EAF?style=for-the-badge)](https://www.fltk.org/)
[![SQLite](https://img.shields.io/badge/SQLite-3-003B57?style=for-the-badge&logo=sqlite&logoColor=white)](https://www.sqlite.org/)
[![libsodium](https://img.shields.io/badge/Auth-libsodium-2EA44F?style=for-the-badge)](https://doc.libsodium.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-F59E0B?style=for-the-badge)](LICENSE)

<h3><strong>A fast, private, native C++17 desktop personal finance manager.</strong></h3>

Track income, expenses, budgets, and monthly reports with exact integer-cent arithmetic, SQLite persistence, and Argon2 password hashing via libsodium — completely offline, zero telemetry, zero cloud lock-in.

[Features](#-key-features) • [Screenshots](#-live-application-screenshots) • [Architecture](#-architecture) • [Quick Start](#-quick-start) • [Security](#-data--security) • [Contributing](#-contributing)

</div>

---

<p align="center">
  <img src="docs/images/workstation-showcase.jpg" alt="FinanceFlow Workstation Concept Showcase" width="96%">
  <br>
  <sub><em>Design concept showcase (AI-generated visual). See the <a href="#-live-application-screenshots">live application screenshots</a> below for exact captures of the running FLTK app.</em></sub>
</p>

## ✨ Why FinanceFlow?

Most personal finance tools force you into subscriptions, cloud accounts, or bloated Electron runtimes. **FinanceFlow** is built the native way:

- ⚡ **Lightweight & Instant** — Compiled C++17 binary with FLTK UI; launches in milliseconds with minimal RAM.
- 🧮 **Zero Rounding Drift** — All monetary values are stored and calculated in **exact 64-bit integer cents** (`minor_units`), never floating-point.
- 🔒 **Security-First Local Auth** — Passwords are hashed with **libsodium** (`crypto_pwhash_str` / `crypto_pwhash_str_verify`) and every query is strictly user-scoped with foreign-key enforcement.
- 🧪 **Clean, Testable Architecture** — The entire core domain and SQLite persistence layer compile as a headless library (`finance_core`) with **zero UI dependencies**, verified by `doctest` unit tests.

---

## 📸 Live Application Screenshots

Real captures from the running **FinanceFlow** desktop app built with MSYS2 UCRT64 (Windows):

<table>
  <tr>
    <td align="center" width="38%">
      <img src="docs/images/app-login.png" alt="FinanceFlow Login Window" width="100%">
      <br><sub><b>Login & Registration</b><br>libsodium auth + legacy import</sub>
    </td>
    <td align="center" width="62%">
      <img src="docs/images/app-dashboard.png" alt="FinanceFlow Dashboard" width="100%">
      <br><sub><b>Dashboard</b><br>Cash flow donut chart, live KPIs & rule-based insights</sub>
    </td>
  </tr>
</table>

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/images/app-transactions.png" alt="FinanceFlow Transactions Tab" width="100%">
      <br><sub><b>Transactions & CSV Export</b><br>Filter by type, edit, delete & safe RFC 4180 export</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/images/app-budgets.png" alt="FinanceFlow Budgeting Tab" width="100%">
      <br><sub><b>Category Budgeting</b><br>Case-insensitive limits with monthly spent & remaining</sub>
    </td>
  </tr>
  <tr>
    <td colspan="2" align="center">
      <img src="docs/images/app-reports.png" alt="FinanceFlow Monthly Reports Tab" width="76%">
      <br><sub><b>Monthly & Yearly Reports</b><br>Filter income, expense, and net savings across any period</sub>
    </td>
  </tr>
</table>

---

## 🚀 Key Features

| Module | Capabilities |
| :--- | :--- |
| **Authentication & Accounts** | Multi-account registration (min 8-character password with confirmation), login, logout, and per-user data isolation. |
| **Dashboard** | Live Income, Expense, and Balance KPI cards, custom-rendered FLTK **Cash Flow donut chart**, and smart rule-based savings/over-budget insights. |
| **Transaction Management** | Add, edit, delete, and filter Income/Expense records with real `YYYY-MM-DD` calendar validation (including leap years). |
| **Category Budgeting** | Set and delete spending limits per category; tracks monthly spend and remaining balance using case-insensitive matching. |
| **Monthly Reports** | Query transactions and totals (Income, Expense, Savings) by year and specific month or full year. |
| **Safe CSV Export** | RFC 4180 compliant quoting plus spreadsheet formula-injection protection (prefixes cells starting with `=`, `+`, `-`, `@`). |
| **Legacy Data Importer** | Idempotent migration from older text-file databases (`users.txt`, `finance_db_*.txt`, `budget_db_*.txt`) with collision warnings and scientific-notation alerts. |

---

## 🏗 Architecture

The presentation layer (`src/ui/`) depends cleanly on the headless domain and data library (`finance_core`). SQLite queries, schema management, and password hashing never leak into UI code.

<p align="center">
  <img src="docs/images/architecture.svg" alt="FinanceFlow Architecture Diagram" width="96%">
</p>

### Repository Layout

```text
FinanceFlow-CPP/
├── .github/workflows/       # Linux (ASan/UBSan) & Windows CI + tag-based releases
├── docs/
│   └── images/              # Hero banner, showcase visual, architecture SVG & live screenshots
├── include/finance/         # Public headers (models, services, repositories, UI widgets)
├── src/
│   ├── core/                # Money arithmetic, date validation, finance service
│   ├── data/                # SQLite schema/database, user repo, paths, legacy importer
│   ├── ui/                  # FLTK windows, donut chart widget, dark theme, tabs
│   └── main.cpp             # Application entry point & login/logout session loop
├── tests/
│   └── finance_tests.cpp    # Headless doctest regression & isolation test suite
├── CMakeLists.txt           # CMake 3.16+ build & pinned doctest 2.4.11 dependency
├── CONTRIBUTING.md          # Contribution & formatting guidelines
└── LICENSE                  # MIT License
```

---

## 🛠 Tech Stack

| Layer | Technology |
| :--- | :--- |
| **Language** | C++17 (`-Wall -Wextra -Wpedantic` / `/W4`) |
| **GUI Framework** | FLTK 1.3+ (custom dark theme & `ChartWidget`) |
| **Database** | SQLite 3 (prepared statements, foreign keys, transactions) |
| **Cryptography** | libsodium (`crypto_pwhash_str` / `crypto_pwhash_str_verify`) |
| **Build System** | CMake 3.16+ & Ninja |
| **Testing** | doctest 2.4.11 (fetched automatically via CMake `FetchContent`) |
| **CI/CD** | GitHub Actions — Ubuntu (ASan + UBSan) & Windows (MSYS2 UCRT64) |

---

## ⚡ Quick Start

### 🪟 Windows (MSYS2 UCRT64)

Open the **MSYS2 UCRT64** terminal and run:

```sh
pacman -S --needed \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-fltk \
  mingw-w64-ucrt-x86_64-sqlite3 \
  mingw-w64-ucrt-x86_64-libsodium

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/finance_app.exe
```

### 🐧 Ubuntu / Debian

```sh
sudo apt-get update
sudo apt-get install -y \
  cmake g++ ninja-build \
  libfltk1.3-dev libsqlite3-dev libsodium-dev

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/finance_app
```

### 🧪 Running the Tests

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

---

## 🔒 Data & Security

FinanceFlow stores its SQLite database locally in your OS user-data directory:

- **Windows:** `%APPDATA%\FinanceFlow\financeflow.sqlite3`
- **Linux:** `$XDG_DATA_HOME/FinanceFlow/financeflow.sqlite3` (falls back to `~/.local/share/FinanceFlow/financeflow.sqlite3`)

> **Important Security Notes**
> - Passwords are **never stored in plaintext** — they are hashed using libsodium's interactive `crypto_pwhash_str`.
> - The SQLite database file itself is **not encrypted at rest**. Protect your device, user account, and backups accordingly.
> - Exported CSV files are plaintext; treat them as sensitive financial records.

---

## 📥 Importing Legacy Data

On the login screen, enter the legacy account name and click **Import Legacy Data**, then select the folder containing:

- `users.txt`
- `finance_db_<username>.txt`
- `budget_db_<username>.txt`

The importer is **idempotent**, leaves source files untouched, hashes legacy passwords on import, skips malformed lines with a summary report, and warns if usernames collide under the legacy filename scheme or contain scientific-notation amounts.

---

## 🗺 Roadmap

- [ ] Change password from inside the app
- [ ] Category autocomplete suggestions while keeping free-form entry
- [ ] Full-text search, date-range filtering, and column sorting
- [ ] Per-account currency symbol selection
- [ ] Chart percentage legends & expense-by-category breakdown chart
- [ ] Visual budget progress bars (near-limit / over-limit indicators)
- [ ] CSV import preview with per-row validation feedback

---

## 🤝 Contributing

Contributions, bug reports, and pull requests are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting a PR. Always use synthetic data in tests and screenshots — never commit databases, exports, credentials, or compiled binaries.

### License

Distributed under the **MIT License**. See [`LICENSE`](LICENSE) for details.

---

<div align="center">
  <sub>Built with ❤️ in C++17 & FLTK • <a href="https://github.com/Kaesarz-Hawk/FinanceFlow-CPP">Star this repo on GitHub</a></sub>
</div>
