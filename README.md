<div align="center">

<img src="docs/images/financeflow-hero.svg" alt="FinanceFlow: your money, organized" width="100%">

<br>

[![CI](https://github.com/Kaesarz-Hawk/FinanceFlow-CPP/actions/workflows/ci.yml/badge.svg)](https://github.com/Kaesarz-Hawk/FinanceFlow-CPP/actions/workflows/ci.yml)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?logo=cmake&logoColor=white)](https://cmake.org/)
[![FLTK](https://img.shields.io/badge/UI-FLTK-4B6EAF)](https://www.fltk.org/)
[![SQLite](https://img.shields.io/badge/storage-SQLite-003B57?logo=sqlite&logoColor=white)](https://www.sqlite.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-2ea44f.svg)](LICENSE)

**A focused desktop finance tracker for income, expenses, budgets, and reports.**

[Features](#features) · [Build](#build) · [Data and security](#data-and-security) · [Legacy import](#importing-legacy-data) · [Contributing](#contributing)

</div>

> **Illustrations, not screenshots:** the hero art and dashboard preview below are hand-authored SVG concepts using sample values. They are not captures of the running application. Real screenshots are not included yet.

## At a glance

FinanceFlow is a local desktop personal finance manager built with C++17 and FLTK. It stores accounts and finance records in a SQLite database, keeps transaction amounts as integer cents, and separates its headless core/data code from the GUI.

<p align="center">
  <img src="docs/images/dashboard-mockup.svg" alt="Illustrative concept of the FinanceFlow dashboard; not an application screenshot" width="92%">
</p>

### What you can do

- Create an account, sign in, and import an account from the legacy text-file format.
- Add, edit, delete, and filter income and expense transactions.
- Review dashboard totals, a cash-flow donut chart, and simple rule-based insights.
- Set category budgets and inspect spending for a selected month.
- Review income, expense, and savings totals by year and month.
- Export transactions as CSV with quoting, formula-cell protection, and a file picker.

FinanceFlow is not an AI product, financial adviser, cloud service, or online account system. Dashboard insights are simple rules, not AI-generated recommendations.

## Architecture

The FLTK interface depends on a headless finance/data library. SQLite access and password hashing are kept out of the UI layer.

<p align="center">
  <img src="docs/images/architecture.svg" alt="FinanceFlow architecture: FLTK UI, finance core, data layer, SQLite, libsodium, and headless tests" width="92%">
</p>

## Technology

| Area | Technology |
| --- | --- |
| Language | C++17 |
| Desktop UI | FLTK |
| Build | CMake 3.16+ |
| Persistence | SQLite with user-scoped queries and foreign keys |
| Password hashing | libsodium `crypto_pwhash_str` / `crypto_pwhash_str_verify` |
| Tests | doctest 2.4.11 |
| CI | Ubuntu with AddressSanitizer/UBSan; Windows with MSYS2 UCRT64 |

The finance core and data library has no FLTK dependency, so its tests run headlessly.

## Build

### Ubuntu

Install build dependencies, configure, and build:

```sh
sudo apt-get update
sudo apt-get install -y cmake g++ ninja-build libfltk1.3-dev libsqlite3-dev libsodium-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/finance_app
```

### Windows — MSYS2 UCRT64

Run these commands from the **MSYS2 UCRT64** terminal:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-fltk mingw-w64-ucrt-x86_64-sqlite3 mingw-w64-ucrt-x86_64-libsodium
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/finance_app.exe
```

The Windows UCRT64 configure/build and the README-style clean build/test commands have been run in the project environment. Ubuntu commands are documented but have not been run here; the interactive GUI has not been manually tested.

### Run the tests

CMake fetches the pinned doctest 2.4.11 dependency during configuration:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests use synthetic accounts and temporary fixtures. The Linux CI job enables AddressSanitizer and UndefinedBehaviorSanitizer; Windows CI builds and runs the same test target.

## Using the application

1. Start FinanceFlow and register an account. New passwords must be at least eight characters and must be confirmed.
2. Add a transaction with a type, positive amount, category, and real `YYYY-MM-DD` date.
3. Use **Transactions** to filter, edit, delete, or export records.
4. Use **Budgeting** to set category limits and select the month to review.
5. Use **Monthly Reports** to select a year and month (or all months in that year).
6. Use **Import Legacy Data** on the login window to migrate an older account when needed.

Amounts are entered and stored to two decimal places. Categories are trimmed and matched case-insensitively for budget calculations.

## Data and security

FinanceFlow keeps its SQLite database in the platform's user data directory:

- **Windows:** `%APPDATA%\FinanceFlow\financeflow.sqlite3`
- **Linux:** `$XDG_DATA_HOME/FinanceFlow/financeflow.sqlite3`, or `~/.local/share/FinanceFlow/financeflow.sqlite3` if `XDG_DATA_HOME` is unset.

Passwords are stored as libsodium password hashes, not plaintext. **The SQLite database itself is not encrypted. Anyone with access to the computer and database file can read its financial records.** Protect the device, database file, and backups accordingly.

CSV export quotes fields according to RFC 4180 and prefixes cells beginning with `=`, `+`, `-`, or `@` to reduce spreadsheet formula injection risk. CSV export is not encryption; exported files should be handled as sensitive data.

## Importing legacy data

Choose **Import Legacy Data** on the login screen, enter the legacy username, and select the directory containing the old:

- `users.txt`
- `finance_db_<username>.txt`
- `budget_db_<username>.txt`

Import is per account and idempotent; the source files are left untouched. Legacy passwords are hashed on import, including passwords shorter than the minimum for newly registered accounts. Malformed rows are skipped and included in the report. Scientific-notation amounts are accepted, but legacy stream formatting may already have discarded precision; the importer warns when it encounters scientific notation and cannot restore lost digits.

Legacy usernames that map to the same old sanitized file name share the same records. FinanceFlow warns about this and asks which selected account should receive them. Make a private backup of the source files before importing.

## Repository layout

```text
include/finance/       Public models and core/data/UI interfaces
src/core/              Money, dates, validation, and finance service
src/data/              SQLite database, user repository, paths, legacy importer
src/ui/                FLTK windows, chart, theme, and tabs
tests/                 Headless doctest regression tests
docs/images/           SVG hero, illustrative mockup, and architecture diagram
.github/workflows/     Linux/Windows CI and tag-based release workflow
CMakeLists.txt         Build targets and pinned test dependency
```

## Releases

Pushing a tag matching `v*` triggers the release workflow. It builds Linux and Windows packages and bundles the runtime DLL dependencies for Windows. The workflow is configured in [`.github/workflows/release.yml`](.github/workflows/release.yml); it has not been run from this workspace.

## Roadmap

- Change password.
- Category suggestions while retaining free-form categories.
- Transaction text/date-range search and sorting by date or amount.
- Per-account currency symbol configuration.
- Chart percentage legend and expense-by-category chart.
- CSV import preview and per-row error report.
- More responsive resizing and HiDPI layout behavior.
- Visual budget states near and over the limit.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for build, test, and formatting instructions. Bug reports and focused pull requests are welcome; use synthetic data and never commit databases, exports, credentials, or generated binaries.

### License

FinanceFlow is intended to use the MIT License. The copyright holder in [`LICENSE`](LICENSE) is still the `<YOUR NAME>` placeholder and must be confirmed before publication.
