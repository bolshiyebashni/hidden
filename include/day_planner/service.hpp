#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "day_planner/storage.hpp"
#include "day_planner/task.hpp"

namespace dayplanner {

class NotFoundError : public std::out_of_range {
public:
    using std::out_of_range::out_of_range;
};

class TaskManager {
public:
    explicit TaskManager(FileStorage storage);

    Task add_task(
        const std::string& title,
        const std::string& day,
        const std::string& time_value = "",
        const std::string& description = "",
        const std::string& reminder = "");
    std::vector<Task> get_tasks(
        const std::string& day = "",
        bool include_completed = true) const;
    Task complete_task(const std::string& task_id);
    Task delete_task(const std::string& task_id);

private:
    FileStorage storage_;
};

} // namespace dayplanner
