#pragma once

#include <string>

namespace finance {
std::string trim(const std::string& value);
std::string category_key(const std::string& value);
std::string escape_browser_text(const std::string& value);
}  // namespace finance
