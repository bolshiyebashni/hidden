#pragma once

#include <filesystem>
#include <stdexcept>
#include <vector>

#include "day_planner/task.hpp"

namespace dayplanner {

class StorageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class FileStorage {
public:
    explicit FileStorage(std::filesystem::path path);

    std::vector<Task> load() const;
    void save(const std::vector<Task>& tasks) const;
    const std::filesystem::path& path() const;

private:
    std::filesystem::path path_;
};

} // namespace dayplanner
