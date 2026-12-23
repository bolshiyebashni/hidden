#include "day_planner/service.hpp"

#include <algorithm>
#include <utility>

namespace dayplanner {

TaskManager::TaskManager(FileStorage storage) : storage_(std::move(storage)) {}

Task TaskManager::add_task(
    const std::string& title,
    const std::string& day,
    const std::string& time_value,
    const std::string& description,
    const std::string& reminder) {
    Task task = make_task(title, day, time_value, description, reminder);
    std::vector<Task> tasks = storage_.load();
    tasks.push_back(std::move(task));
    storage_.save(tasks);
    return tasks.back();
}

std::vector<Task> TaskManager::get_tasks(
    const std::string& day,
    bool include_completed) const {
    if (!day.empty()) {
        validate_date(day);
    }
    std::vector<Task> result;
    for (const auto& task : storage_.load()) {
        if (!day.empty() && task.date != day) {
            continue;
        }
        if (!include_completed && task.completed) {
            continue;
        }
        result.push_back(task);
    }
    std::sort(result.begin(), result.end(), [](const Task& left, const Task& right) {
        if (left.date != right.date) {
            return left.date < right.date;
        }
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

Task TaskManager::complete_task(const std::string& task_id) {
    std::vector<Task> tasks = storage_.load();
    const auto found = std::find_if(tasks.begin(), tasks.end(), [&](const Task& task) {
        return task.id == task_id;
    });
    if (found == tasks.end()) {
        throw NotFoundError("Задача с идентификатором '" + task_id + "' не найдена.");
    }
    found->completed = true;
    storage_.save(tasks);
    return *found;
}

Task TaskManager::delete_task(const std::string& task_id) {
    std::vector<Task> tasks = storage_.load();
    const auto found = std::find_if(tasks.begin(), tasks.end(), [&](const Task& task) {
        return task.id == task_id;
    });
    if (found == tasks.end()) {
        throw NotFoundError("Задача с идентификатором '" + task_id + "' не найдена.");
    }
    const Task removed = *found;
    tasks.erase(found);
    storage_.save(tasks);
    return removed;
}

} // namespace dayplanner
