#include "day_planner/storage.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <utility>

namespace dayplanner {
namespace {

namespace fs = std::filesystem;

StorageError line_error(std::size_t line_number, const std::string& message) {
    return StorageError("Ошибка в строке " + std::to_string(line_number) + ": " + message);
}

} // namespace

FileStorage::FileStorage(fs::path path) : path_(std::move(path)) {}

std::vector<Task> FileStorage::load() const {
    if (!fs::exists(path_)) {
        return {};
    }
    std::ifstream input(path_);
    if (!input) {
        throw StorageError("Не удалось открыть файл хранилища: " + path_.string());
    }

    std::vector<Task> tasks;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (line.empty()) {
            continue;
        }
        std::istringstream parser(line);
        Task task;
        int completed = 0;
        if (!(parser >> std::quoted(task.id)
                    >> std::quoted(task.title)
                    >> std::quoted(task.date)
                    >> std::quoted(task.time)
                    >> std::quoted(task.description)
                    >> std::quoted(task.reminder)
                    >> completed)) {
            throw line_error(line_number, "неверный формат записи задачи.");
        }
        char extra = 0;
        if (parser >> extra) {
            throw line_error(line_number, "лишние данные после записи задачи.");
        }
        if (completed < 0 || completed > 1) {
            throw line_error(line_number, "поле completed должно быть 0 или 1.");
        }
        task.completed = completed == 1;
        try {
            validate_task(task);
        } catch (const ValidationError& error) {
            throw line_error(line_number, error.what());
        }
        tasks.push_back(std::move(task));
    }
    if (input.bad()) {
        throw StorageError("Ошибка чтения файла хранилища: " + path_.string());
    }
    return tasks;
}

void FileStorage::save(const std::vector<Task>& tasks) const {
    for (const auto& task : tasks) {
        validate_task(task);
    }

    const fs::path parent = path_.parent_path();
    const fs::path temporary = path_.string() + ".tmp";
    std::error_code error;
    if (!parent.empty()) {
        fs::create_directories(parent, error);
        if (error) {
            throw StorageError("Не удалось создать каталог хранилища: " + error.message());
        }
    }

    std::ofstream output(temporary, std::ios::trunc);
    if (!output) {
        throw StorageError("Не удалось открыть временный файл: " + temporary.string());
    }
    for (const auto& task : tasks) {
        output << std::quoted(task.id) << ' '
               << std::quoted(task.title) << ' '
               << std::quoted(task.date) << ' '
               << std::quoted(task.time) << ' '
               << std::quoted(task.description) << ' '
               << std::quoted(task.reminder) << ' '
               << (task.completed ? 1 : 0) << '\n';
    }
    output.close();
    if (!output) {
        throw StorageError("Не удалось записать файл хранилища: " + temporary.string());
    }

    fs::rename(temporary, path_, error);
    if (error) {
        // На некоторых платформах rename не перезаписывает существующий файл.
        error.clear();
        fs::remove(path_, error);
        error.clear();
        fs::rename(temporary, path_, error);
    }
    if (error) {
        fs::remove(temporary);
        throw StorageError("Не удалось заменить файл хранилища: " + error.message());
    }
}

const fs::path& FileStorage::path() const {
    return path_;
}

} // namespace dayplanner
