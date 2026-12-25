cmake_minimum_required(VERSION 3.16)
project(FinanceFlow VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(FLTK REQUIRED)

add_library(finance_core
    src/core/dates.cpp
    src/core/finance_service.cpp
    src/core/money.cpp
    src/core/validation.cpp
    src/data/paths.cpp
    src/data/user_repository.cpp
)
target_include_directories(finance_core PUBLIC include)

add_executable(finance_app
    src/main.cpp
    src/ui/theme.cpp
    src/ui/chart_widget.cpp
    src/ui/login_window.cpp
    src/ui/dashboard_tab.cpp
    src/ui/transactions_tab.cpp
    src/ui/budgets_tab.cpp
    src/ui/reports_tab.cpp
    src/ui/main_window.cpp
)
target_include_directories(finance_app PRIVATE include ${FLTK_INCLUDE_DIR})
target_link_libraries(finance_app PRIVATE finance_core ${FLTK_LIBRARIES})

if(MSVC)
    target_compile_options(finance_core PRIVATE /W4)
    target_compile_options(finance_app PRIVATE /W4)
else()
    target_compile_options(finance_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(finance_app PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.4.11
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(doctest)

    add_executable(finance_tests tests/finance_tests.cpp)
    target_link_libraries(finance_tests PRIVATE finance_core doctest::doctest_with_main)
    if(MSVC)
        target_compile_options(finance_tests PRIVATE /W4)
    else()
        target_compile_options(finance_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME finance_tests COMMAND finance_tests)
endif()
