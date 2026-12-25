# Changelog

## Unreleased

- Split the FLTK interface from the headless finance and data library.
- Added a CMake build, doctest unit tests, and Linux/Windows GitHub Actions workflows.
- Stored money as integer minor units and added strict amount/date validation.
- Added monthly budget calculations, safer CSV export, and user-selected export paths.
- Replaced legacy runtime text storage with SQLite and libsodium password hashing.
- Added a one-time legacy text-file importer that leaves source files unchanged.
- Added logout, Enter-key submission, and budget deletion.
- Documented build prerequisites, data locations, security limitations, and migration.
