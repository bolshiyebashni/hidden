#include "day_planner/reminders.hpp"

#include <algorithm>

namespace dayplanner {

std::vector<Task> reminders_for_day(
    const std::vector<Task>& tasks,
    const std::string& day) {
    validate_date(day);
    std::vector<Task> result;
    for (const auto& task : tasks) {
        if (task.date == day && !task.reminder.empty() && !task.completed) {
            result.push_back(task);
        }
    }
    std::sort(result.begin(), result.end(), [](const Task& left, const Task& right) {
        const bool left_without_time = left.time.empty();
        const bool right_without_time = right.time.empty();
        if (left_without_time != right_without_time) {
            return !left_without_time;
        }
        if (left.time != right.time) {
            return left.time < right.time;
        }
        return left.title < right.title;
    });
    return result;
}

} // namespace dayplanner
