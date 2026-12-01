#include "ApplicationManager.h"
#include "Line.h"

#include <vector> 
#include <memory>
#include <algorithm>
#include <cctype>
#include <conio.h>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <chrono>
#include <random>

namespace {
    //Задаёт минимальную и максимальную допустимую частоту появлений линий в секунду
    constexpr int MIN_FREQUENCY = 1;
    constexpr int MAX_FREQUENCY = 30;
    // Задает минимальную и максимальную допустимую скорость линии (символов в секунду)
    constexpr int MIN_SPEED = 1;
    constexpr int MAX_SPEED = 30;
    // Задает минимальную и максимальную допустимую длину линии (в символах)
    constexpr int MIN_LENGTH = 1;
    constexpr int MAX_LENGTH = 30;
}

bool ApplicationManager::parseNumber(const std::string& text, int& result) {
    std::stringstream stream(text);
    char extra;

    if (!(stream >> result)) {
        return false;
    }

    if (stream >> extra) {
        return false;
    }

    return true;
}

int ApplicationManager::readNumber(
    const std::string& prompt, int minValue, int maxValue
) {
    while (true) {
        std::cout << prompt;

        std::string input;
        std::getline(std::cin, input);

        int value;
        if (parseNumber(input, value) &&
            value >= minValue && value <= maxValue) {
            return value;
        }

        std::cout << "Ошибка! Введите целое число от "
                  << minValue << " до " << maxValue << ".\n";
    }
}

bool ApplicationManager::readEpilepsyMode() {
    while (true) {
        std::cout << "Режим эпилепсии (Y/N): ";

        std::string input;
        std::getline(std::cin, input);

        if (input.size() == 1) {
            char answer = static_cast<char>(
                std::toupper(static_cast<unsigned char>(input[0]))
            );

            if (answer == 'Y') return true;
            if (answer == 'N') return false;
        }

        std::cout << "Ошибка! Введите Y или N.\n";
    }
}

void ApplicationManager::interactiveInput() {
    std::cout << "=== Матрица ===\n";

    frequency = readNumber(
        "Частота появления линий (1-30 линий/сек): ", 
        MIN_FREQUENCY, MAX_FREQUENCY
    );

    speed = readNumber(
        "Скорость (1-30 символов/сек): ",
        MIN_SPEED, MAX_SPEED
    );

    length = readNumber(
        "Длина линии (1-30 символов): ",
        MIN_LENGTH, MAX_LENGTH
    );

    epilepsyMode = readEpilepsyMode();
}

bool ApplicationManager::parseArguments(int argc, char* argv[]) {
    if (argc == 1) {
        interactiveInput();
        return true;
    }

    if (argc == 2) {
        std::string arg = argv[1];
        if (arg == "--help" || arg == "/?") {
            printHelp();
            return false;
        }
    }

    if (argc != 5) {
        std::cerr << "Ошибка: неверное число аргументов.\n";
        printHelp();
        return false;
    }
    if (!parseNumber(argv[1], frequency) ||
    frequency < MIN_FREQUENCY || frequency > MAX_FREQUENCY) {
    std::cerr << "Ошибка: частота должна быть от 1 до 30.\n";
    return false;
    }

    if (!parseNumber(argv[2], speed) ||
        speed < MIN_SPEED || speed > MAX_SPEED) {
        std::cerr << "Ошибка: скорость должна быть от 1 до 30.\n";
        return false;
    }

    if (!parseNumber(argv[3], length) ||
        length < MIN_LENGTH || length > MAX_LENGTH) {
        std::cerr << "Ошибка: длина должна быть от 1 до 30.\n";
        return false;
    }

    std::string mode = argv[4];
    if (mode.size() != 1) {
        std::cerr << "Ошибка: режим должен быть Y или N.\n";
        return false;
    }

    char answer = static_cast<char>(
        std::toupper(static_cast<unsigned char>(mode[0]))
    );

    if (answer != 'Y' && answer != 'N') {
        std::cerr << "Ошибка: режим должен быть Y или N.\n";
        return false;
    }

    epilepsyMode = (answer == 'Y');
    return true;
}

void ApplicationManager::printHelp() {
    std::cout
        << "Использование:\n"
        << "  matrix.exe\n"
        << "  matrix.exe <частота> <скорость> <длина> <Y/N>\n"
        << "  matrix.exe --help\n"
        << "  matrix.exe /?\n\n"
        <<"Частота: от 1 до 30 линий в секунду.\n"
        << "Скорость: от 1 до 30 символов в секунду.\n"
        << "Длина: от 1 до 30 символов.\n"
        << "Y — включить режим эпилепсии, N — выключить.\n"
        << "Во время анимации нажмите Esc для выхода.\n";
}


int ApplicationManager::run(int argc, char* argv[]) {
    if (!parseArguments(argc, argv)) {
        if (argc == 2 &&
            (std::string(argv[1]) == "--help" ||
             std::string(argv[1]) == "/?")) {
            return 0;
        }

        return 1;
    }

    console.clearScreen();
    console.hideCursor();

    // Контейнер для хранения всех активных линий.
    std::vector<std::unique_ptr<Line>> lines;

    // Распределение для выбора случайной горизонтальной позиции.
    std::uniform_int_distribution<int> xDistribution(
        0, std::max(0, console.getWidth() - 1)
    );

    // Распределение для выбора времени появления линии.
    std::uniform_int_distribution<int> timeDistribution(0, 1000);

    // Список случайных моментов появления линий в пределах секунды.
    std::vector<std::chrono::milliseconds> spawnTimes;

    // Индекс следующего момента появления линии.
    int nextSpawnIndex = 0;

    // Начало текущего секундного интервала.
    auto windowStart = std::chrono::steady_clock::now();

    // Создает новое расписание появления линий.
    auto generateSchedule = [&]() {
        spawnTimes.clear();

        for (int i = 0; i < frequency; ++i) {
            spawnTimes.emplace_back(timeDistribution(generator));
        }

        // Сортируем моменты появления по возрастанию.
        std::sort(spawnTimes.begin(), spawnTimes.end());

        nextSpawnIndex = 0;
    };

    // Создаем первое расписание.
    generateSchedule();

    // Главный цикл приложения.
    while (true) {
        // Проверяем нажатие клавиши Esc.
        if (_kbhit()) {
            int key = _getch();

            if (key == 27) {
                break;
            }
        }

        auto currentTime = std::chrono::steady_clock::now();

        // Проверяем, пора ли создавать новые линии.
        while (true) {
            if (nextSpawnIndex < frequency) {
                auto spawnTime =
                    windowStart + spawnTimes[nextSpawnIndex];

                // Если время появления еще не наступило, выходим из цикла.
                if (currentTime < spawnTime) {
                    break;
                }

                // Выбираем случайную позицию по горизонтали.
                int x = xDistribution(generator);

                // Создаем новую линию.
                lines.push_back(
                    std::make_unique<Line>(
                        x, length, speed, epilepsyMode, generator
                    )
                );

                ++nextSpawnIndex;
            }
            else {
                // Проверяем, закончился ли текущий секундный интервал.
                auto nextWindow = windowStart +
                    std::chrono::seconds(1);

                if (currentTime < nextWindow) {
                    break;
                }

                // Переходим к следующему секундному интервалу.
                windowStart = nextWindow;

                // Создаем новое расписание.
                generateSchedule();
            }
        }

        // Обновляем все активные линии.
        for (auto it = lines.begin(); it != lines.end();) {
            if (!(*it)->update(console, currentTime)) {
                // Удаляем линию, которая завершила движение.
                it = lines.erase(it);
            }
            else {
                ++it;
            }
        }

        // Небольшая пауза, чтобы не загружать процессор.
        std::this_thread::sleep_for(
            std::chrono::milliseconds(1)
        );
    }

    // Восстанавливаем исходное состояние консоли.
    console.setColor(7);
    console.showCursor();
    console.clearScreen();

    std::cout << "Программа завершена.\n";

    return 0;
}
