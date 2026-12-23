#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#include "day_planner/reminders.hpp"
#include "day_planner/service.hpp"
#include "day_planner/storage.hpp"
#include "day_planner/task.hpp"

namespace {

namespace fs = std::filesystem;

void print_usage(std::ostream& output) {
    output
        << "DayPlanner 1.0 — планировщик дел на день\n\n"
        << "Использование:\n"
        << "  day_planner [--storage файл] add \"название\" [--date ГГГГ-ММ-ДД] "
           "[--time ЧЧ:ММ] [--description текст] [--reminder текст]\n"
        << "  day_planner [--storage файл] list [--date ГГГГ-ММ-ДД | --all]\n"
        << "  day_planner [--storage файл] complete идентификатор\n"
        << "  day_planner [--storage файл] delete идентификатор\n"
        << "  day_planner [--storage файл] reminders [--date ГГГГ-ММ-ДД]\n\n"
        << "По умолчанию список и напоминания показываются на текущую дату.\n";
}

std::string read_value(int argc, char* argv[], int& index) {
    if (index + 1 >= argc) {
        throw std::invalid_argument("После параметра " + std::string(argv[index]) + " требуется значение.");
    }
    return argv[++index];
}

fs::path default_storage() {
    if (const char* configured = std::getenv("DAYPLANNER_STORAGE")) {
        return fs::path(configured);
    }
    return fs::path("data/tasks.txt");
}

void print_task(const dayplanner::Task& task) {
    std::cout << task.id << " | " << task.date << " | "
              << (task.time.empty() ? "время не указано" : task.time) << " | "
              << (task.completed ? "выполнена" : "не выполнена") << " | "
              << task.title;
    if (!task.description.empty()) {
        std::cout << " | описание: " << task.description;
    }
    if (!task.reminder.empty()) {
        std::cout << " | напоминание: " << task.reminder;
    }
    std::cout << '\n';
}

std::string read_task_id(int argc, char* argv[], int& index) {
    if (index >= argc) {
        throw std::invalid_argument("Укажите идентификатор задачи.");
    }
    const std::string id = argv[index++];
    if (index != argc) {
        throw std::invalid_argument("Лишние аргументы команды.");
    }
    return id;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        fs::path storage = default_storage();
        int index = 1;
        while (index < argc && std::string(argv[index]) == "--storage") {
            storage = fs::path(read_value(argc, argv, index));
            ++index;
        }
        if (index < argc && (std::string(argv[index]) == "--help" || std::string(argv[index]) == "-h")) {
            print_usage(std::cout);
            return 0;
        }
        if (index >= argc) {
            print_usage(std::cerr);
            return 2;
        }

        const std::string command = argv[index++];
        dayplanner::TaskManager manager{dayplanner::FileStorage(storage)};

        if (command == "add") {
            std::string title;
            std::string day = dayplanner::current_date();
            std::string time_value;
            std::string description;
            std::string reminder;
            for (; index < argc; ++index) {
                const std::string argument = argv[index];
                if (argument == "--date") {
                    day = read_value(argc, argv, index);
                } else if (argument == "--time") {
                    time_value = read_value(argc, argv, index);
                } else if (argument == "--description") {
                    description = read_value(argc, argv, index);
                } else if (argument == "--reminder") {
                    reminder = read_value(argc, argv, index);
                } else if (title.empty()) {
                    title = argument;
                } else {
                    throw std::invalid_argument("Неизвестный аргумент: " + argument);
                }
            }
            if (title.empty()) {
                throw std::invalid_argument("Укажите название задачи.");
            }
            const auto task = manager.add_task(title, day, time_value, description, reminder);
            std::cout << "Добавлена задача " << task.id << ": " << task.title << '\n';
            return 0;
        }

        if (command == "list") {
            bool all = false;
            std::string day;
            for (; index < argc; ++index) {
                const std::string argument = argv[index];
                if (argument == "--all") {
                    all = true;
                } else if (argument == "--date") {
                    day = read_value(argc, argv, index);
                } else {
                    throw std::invalid_argument("Неизвестный аргумент: " + argument);
                }
            }
            const std::string selected_day = all ? "" : (day.empty() ? dayplanner::current_date() : day);
            const auto tasks = manager.get_tasks(selected_day);
            if (tasks.empty()) {
                std::cout << "Задач не найдено.\n";
                return 0;
            }
            for (const auto& task : tasks) {
                print_task(task);
            }
            return 0;
        }

        if (command == "complete") {
            const auto task = manager.complete_task(read_task_id(argc, argv, index));
            std::cout << "Задача " << task.id << " отмечена выполненной.\n";
            return 0;
        }

        if (command == "delete") {
            const auto task = manager.delete_task(read_task_id(argc, argv, index));
            std::cout << "Задача " << task.id << " удалена.\n";
            return 0;
        }

        if (command == "reminders") {
            std::string day = dayplanner::current_date();
            for (; index < argc; ++index) {
                const std::string argument = argv[index];
                if (argument == "--date") {
                    day = read_value(argc, argv, index);
                } else {
                    throw std::invalid_argument("Неизвестный аргумент: " + argument);
                }
            }
            const auto tasks = manager.get_tasks(day, false);
            const auto reminders = dayplanner::reminders_for_day(tasks, day);
            if (reminders.empty()) {
                std::cout << "Напоминаний не найдено.\n";
                return 0;
            }
            for (const auto& task : reminders) {
                std::cout << (task.time.empty() ? "без времени" : task.time) << " | "
                          << task.title << " | " << task.reminder << '\n';
            }
            return 0;
        }

        throw std::invalid_argument("Неизвестная команда: " + command);
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
