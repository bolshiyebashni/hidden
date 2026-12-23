#pragma once

#include <stdexcept>
#include <string>

namespace dayplanner {

struct Task {
    std::string id;
    std::string title;
    std::string date; // ГГГГ-ММ-ДД
    std::string time; // ЧЧ:ММ или пустая строка
    std::string description;
    std::string reminder;
    bool completed = false;
};

class ValidationError : public std::invalid_argument {
public:
    using std::invalid_argument::invalid_argument;
};

std::string current_date();
std::string generate_id();
void validate_date(const std::string& value);
void validate_time(const std::string& value);
void validate_task(const Task& task);
Task make_task(
    const std::string& title,
    const std::string& day,
    const std::string& time_value = "",
    const std::string& description = "",
    const std::string& reminder = "");

} // namespace dayplanner
