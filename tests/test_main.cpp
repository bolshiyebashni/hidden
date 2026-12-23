#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

#include "day_planner/reminders.hpp"
#include "day_planner/service.hpp"
#include "day_planner/storage.hpp"
#include "day_planner/task.hpp"

namespace {

namespace fs = std::filesystem;

int failures = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

template <typename Exception, typename Function>
void expect_throws(Function function, const std::string& message) {
    try {
        function();
        expect(false, message + " — исключение не было брошено");
    } catch (const Exception&) {
        // Ожидаемое исключение.
    } catch (...) {
        expect(false, message + " — брошено неожидаемое исключение");
    }
}

class TempDirectory {
public:
    TempDirectory() {
        static int counter = 0;
        const auto stamp = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path()
            / ("day_planner_tests_" + std::to_string(++counter) + "_" + std::to_string(stamp));
        fs::create_directories(path_);
    }

    ~TempDirectory() {
        std::error_code error;
        fs::remove_all(path_, error);
    }

    const fs::path& path() const {
        return path_;
    }

private:
    fs::path path_;
};

void test_add_and_persistence() {
    TempDirectory temp;
    dayplanner::TaskManager manager{dayplanner::FileStorage(temp.path() / "tasks.txt")};
    const auto task = manager.add_task(
        "Повторить \"C++\"", "2026-12-24", "09:30", "Описание с пробелами", "Взять конспект");

    expect(!task.id.empty(), "идентификатор создан");
    expect(task.title == "Повторить \"C++\"", "название сохранено");
    const auto loaded = manager.get_tasks();
    expect(loaded.size() == 1, "задача загружена из файла");
    if (loaded.size() == 1) {
        expect(loaded[0].title == task.title, "кавычки и пробелы сохраняются");
        expect(loaded[0].date == "2026-12-24", "дата сохраняется");
        expect(loaded[0].time == "09:30", "время сохраняется");
        expect(loaded[0].reminder == "Взять конспект", "напоминание сохраняется");
    }
}

void test_filter_and_completion() {
    TempDirectory temp;
    dayplanner::TaskManager manager{dayplanner::FileStorage(temp.path() / "tasks.txt")};
    const auto first = manager.add_task("Первая", "2026-12-24", "10:00");
    const auto second = manager.add_task("Вторая", "2026-12-25", "11:00");
    manager.complete_task(first.id);

    const auto day_tasks = manager.get_tasks("2026-12-24");
    expect(day_tasks.size() == 1, "фильтр по дате возвращает одну задачу");
    if (day_tasks.size() == 1) {
        expect(day_tasks[0].completed, "задача отмечена выполненной");
    }
    const auto incomplete = manager.get_tasks("", false);
    expect(incomplete.size() == 1, "фильтр исключает выполненные задачи");
    if (incomplete.size() == 1) {
        expect(incomplete[0].id == second.id, "осталась невыполненная задача");
    }
}

void test_complete_and_delete() {
    TempDirectory temp;
    dayplanner::TaskManager manager{dayplanner::FileStorage(temp.path() / "tasks.txt")};
    const auto task = manager.add_task("Задача", "2026-12-24");
    const auto completed = manager.complete_task(task.id);
    expect(completed.completed, "complete_task возвращает выполненную задачу");
    const auto removed = manager.delete_task(task.id);
    expect(removed.id == task.id, "delete_task возвращает удалённую задачу");
    expect(manager.get_tasks().empty(), "после удаления задач нет");
    expect_throws<dayplanner::NotFoundError>(
        [&] { manager.complete_task(task.id); },
        "повторное выполнение несуществующей задачи");
}

void test_invalid_input_does_not_change_storage() {
    TempDirectory temp;
    dayplanner::TaskManager manager{dayplanner::FileStorage(temp.path() / "tasks.txt")};
    expect_throws<dayplanner::ValidationError>(
        [&] { manager.add_task("", "2026-12-24"); }, "пустое название");
    expect_throws<dayplanner::ValidationError>(
        [&] { manager.add_task("Тест", "2026-02-30"); }, "несуществующая дата");
    expect_throws<dayplanner::ValidationError>(
        [&] { manager.add_task("Тест", "2026-12-24", "25:00"); }, "неверное время");
    expect(manager.get_tasks().empty(), "ошибки не изменили хранилище");
}

void test_reminders() {
    TempDirectory temp;
    dayplanner::TaskManager manager{dayplanner::FileStorage(temp.path() / "tasks.txt")};
    const auto with_reminder = manager.add_task(
        "Сделать отчёт", "2026-12-24", "12:00", "", "Отправить преподавателю");
    manager.add_task("Без напоминания", "2026-12-24", "13:00");
    const auto completed = manager.add_task(
        "Уже сделано", "2026-12-24", "14:00", "", "Напоминание");
    manager.add_task("Другой день", "2026-12-25", "12:00", "", "Напоминание");
    manager.complete_task(completed.id);

    const auto tasks = manager.get_tasks("2026-12-24", false);
    const auto reminders = dayplanner::reminders_for_day(tasks, "2026-12-24");
    expect(reminders.size() == 1, "возвращается только активное напоминание");
    if (reminders.size() == 1) {
        expect(reminders[0].id == with_reminder.id, "напоминание относится к правильной задаче");
    }
}

void test_malformed_storage() {
    TempDirectory temp;
    const auto path = temp.path() / "tasks.txt";
    {
        std::ofstream output(path);
        output << "not a valid task\n";
    }
    dayplanner::TaskManager manager{dayplanner::FileStorage(path)};
    expect_throws<dayplanner::StorageError>(
        [&] { manager.get_tasks(); }, "повреждённое хранилище");
}

} // namespace

int main() {
    test_add_and_persistence();
    test_filter_and_completion();
    test_complete_and_delete();
    test_invalid_input_does_not_change_storage();
    test_reminders();
    test_malformed_storage();

    if (failures == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cerr << failures << " test assertion(s) failed\n";
    return 1;
}
