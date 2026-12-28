#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif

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

int program_main(int argc, char* argv[]) {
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

#if defined(_WIN32)
namespace {

std::string wide_to_utf8(const wchar_t* value) {
    const int size = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) {
        return {};
    }
    std::vector<char> buffer(static_cast<std::size_t>(size));
    const int written = WideCharToMultiByte(
        CP_UTF8, 0, value, -1, buffer.data(), size, nullptr, nullptr);
    if (written <= 1) {
        return {};
    }
    return std::string(buffer.data(), static_cast<std::size_t>(written - 1));
}

} // namespace
#endif

int main(int argc, char* argv[]) {
#if defined(_WIN32)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    int wide_argc = 0;
    wchar_t** wide_argv = CommandLineToArgvW(GetCommandLineW(), &wide_argc);
    if (wide_argv == nullptr) {
        return program_main(argc, argv);
    }

    std::vector<std::string> arguments;
    arguments.reserve(static_cast<std::size_t>(wide_argc));
    for (int i = 0; i < wide_argc; ++i) {
        arguments.push_back(wide_to_utf8(wide_argv[i]));
    }
    LocalFree(wide_argv);

    std::vector<char*> argument_pointers;
    argument_pointers.reserve(arguments.size());
    for (auto& argument : arguments) {
        argument_pointers.push_back(argument.data());
    }
    return program_main(static_cast<int>(argument_pointers.size()), argument_pointers.data());
#else
    return program_main(argc, argv);
#endif
}
