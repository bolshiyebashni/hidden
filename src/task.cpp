#include "day_planner/task.hpp"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <regex>
#include <random>
#include <sstream>

namespace dayplanner {
namespace {

std::string trim(const std::string& value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    }).base();
    if (first >= last) {
        return {};
    }
    return std::string(first, last);
}

bool is_leap_year(int year) {
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

bool valid_date(const std::string& value) {
    static const std::regex pattern(R"(\d{4}-\d{2}-\d{2})");
    if (!std::regex_match(value, pattern)) {
        return false;
    }
    const int year = std::stoi(value.substr(0, 4));
    const int month = std::stoi(value.substr(5, 2));
    const int day = std::stoi(value.substr(8, 2));
    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }
    int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year)) {
        days_in_month[1] = 29;
    }
    return day <= days_in_month[month - 1];
}

bool valid_time(const std::string& value) {
    static const std::regex pattern(R"(([01][0-9]|2[0-3]):[0-5][0-9])");
    return std::regex_match(value, pattern);
}

void validate_single_line(const std::string& value, const std::string& field_name) {
    if (value.find('\n') != std::string::npos || value.find('\r') != std::string::npos) {
        throw ValidationError(field_name + " не должен содержать символы перевода строки.");
    }
}

} // namespace

std::string current_date() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[11]{};
    if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local) == 0) {
        throw ValidationError("Не удалось определить текущую дату.");
    }
    return buffer;
}

std::string generate_id() {
    static std::mt19937 engine(std::random_device{}());
    std::uniform_int_distribution<int> distribution(0, 15);
    std::ostringstream result;
    result << std::hex;
    for (int i = 0; i < 8; ++i) {
        result << distribution(engine);
    }
    return result.str();
}

void validate_date(const std::string& value) {
    if (!valid_date(value)) {
        throw ValidationError("Дата должна быть корректной и иметь формат ГГГГ-ММ-ДД.");
    }
}

void validate_time(const std::string& value) {
    if (!value.empty() && !valid_time(value)) {
        throw ValidationError("Время должно иметь формат ЧЧ:ММ.");
    }
}

void validate_task(const Task& task) {
    if (trim(task.id).empty()) {
        throw ValidationError("Идентификатор задачи не может быть пустым.");
    }
    if (trim(task.title).empty()) {
        throw ValidationError("Название задачи не может быть пустым.");
    }
    validate_date(task.date);
    validate_time(task.time);
    validate_single_line(task.id, "Идентификатор");
    validate_single_line(task.title, "Название");
    validate_single_line(task.description, "Описание");
    validate_single_line(task.reminder, "Напоминание");
}

Task make_task(
    const std::string& title,
    const std::string& day,
    const std::string& time_value,
    const std::string& description,
    const std::string& reminder) {
    Task task{generate_id(), trim(title), day, time_value, description, reminder, false};
    validate_task(task);
    return task;
}

} // namespace dayplanner
