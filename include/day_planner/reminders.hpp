#pragma once

#include <string>
#include <vector>

#include "day_planner/task.hpp"

namespace dayplanner {

std::vector<Task> reminders_for_day(
    const std::vector<Task>& tasks,
    const std::string& day);

} // namespace dayplanner
