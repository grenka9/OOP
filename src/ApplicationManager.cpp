#include "ApplicationManager.h"
#include "Figure.h"
#include "Line.h"
#include "ScreenBuffer.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <conio.h>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>
#include "ArrayList.h"

namespace {
    // Допустимые диапазоны пользовательских параметров.
    constexpr int MIN_FREQUENCY = 1;
    constexpr int MAX_FREQUENCY = 30;
    constexpr int MIN_SPEED = 1;
    constexpr int MAX_SPEED = 30;
    constexpr int MIN_LENGTH = 1;
    constexpr int MAX_LENGTH = 30;
    constexpr int MIN_PROBABILITY = 1;
    constexpr int MAX_PROBABILITY = 1000;
    constexpr int MIN_RADIUS = 1;
    constexpr int MAX_RADIUS = 10;
}

bool ApplicationManager::parseNumber(const std::string& text, int& result) {
    std::stringstream stream(text);
    char extra;
    return (stream >> result) && !(stream >> extra);
}

int ApplicationManager::readNumber(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::cout << prompt;
        std::string input;
        if (!std::getline(std::cin, input)) {
            throw std::runtime_error("Ввод прерван.");
        }
        int value;
        if (parseNumber(input, value) && value >= minValue && value <= maxValue) {
            return value;
        }
        std::cout << "Ошибка! Введите целое число от " << minValue
                  << " до " << maxValue << ".\n";
    }
}

bool ApplicationManager::readEpilepsyMode() {
    while (true) {
        std::cout << "Режим эпилепсии (Y/N): ";
        std::string input;
        if (!std::getline(std::cin, input)) {
            throw std::runtime_error("Ввод прерван.");
        }
        if (input.size() == 1) {
            const char answer = static_cast<char>(std::toupper(static_cast<unsigned char>(input[0])));
            if (answer == 'Y') return true;
            if (answer == 'N') return false;
        }
        std::cout << "Ошибка! Введите Y или N.\n";
    }
}

void ApplicationManager::interactiveInput() {
    std::cout << "=== Матрица: Взрыв ===\n";
    frequency = readNumber("Частота появления линий (1-30 линий/сек): ", MIN_FREQUENCY, MAX_FREQUENCY);
    speed = readNumber("Скорость (1-30 символов/сек): ", MIN_SPEED, MAX_SPEED);
    length = readNumber("Длина линии (1-30 символов): ", MIN_LENGTH, MAX_LENGTH);
    epilepsyMode = readEpilepsyMode();
    explosionProbability = readNumber("Вероятность взрыва (1-1000): ", MIN_PROBABILITY, MAX_PROBABILITY);
    minExplosionRadius = readNumber("Минимальный радиус взрыва (1-10): ", MIN_RADIUS, MAX_RADIUS);
    maxExplosionRadius = readNumber("Максимальный радиус взрыва: ", minExplosionRadius, MAX_RADIUS);
}

bool ApplicationManager::parseArguments(int argc, char* argv[]) {
    if (argc == 1) {
        interactiveInput();
        return true;
    }
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "/?")) {
        printHelp();
        return false;
    }
    // Имя программы и семь параметров.
    if (argc != 8) {
        std::cerr << "Ошибка: неверное число аргументов.\n";
        printHelp();
        return false;
    }

    // Проверяем числовые параметры с учетом их допустимых диапазонов.
    auto validate = [&](int index, int& value, int minimum, int maximum, const char* name) {
        if (!parseNumber(argv[index], value) || value < minimum || value > maximum) {
            std::cerr << "Ошибка: " << name << " — целое число от "
                      << minimum << " до " << maximum << ".\n";
            return false;
        }
        return true;
    };

    if (!validate(1, frequency, MIN_FREQUENCY, MAX_FREQUENCY, "частота") ||
        !validate(2, speed, MIN_SPEED, MAX_SPEED, "скорость") ||
        !validate(3, length, MIN_LENGTH, MAX_LENGTH, "длина")) {
        return false;
    }

    const std::string mode = argv[4];
    if (mode.size() != 1) {
        std::cerr << "Ошибка: режим должен быть Y или N.\n";
        return false;
    }
    const char answer = static_cast<char>(std::toupper(static_cast<unsigned char>(mode[0])));
    if (answer != 'Y' && answer != 'N') {
        std::cerr << "Ошибка: режим должен быть Y или N.\n";
        return false;
    }
    epilepsyMode = (answer == 'Y');

    return validate(5, explosionProbability, MIN_PROBABILITY, MAX_PROBABILITY, "вероятность взрыва") &&
           validate(6, minExplosionRadius, MIN_RADIUS, MAX_RADIUS, "минимальный радиус") &&
           validate(7, maxExplosionRadius, minExplosionRadius, MAX_RADIUS, "максимальный радиус");
}

void ApplicationManager::printHelp() {
    std::cout
        << "Использование:\n"
        << "  matrix.exe\n"
        << "  matrix.exe <частота> <скорость> <длина> <Y/N> <вероятность> <мин. радиус> <макс. радиус>\n"
        << "  matrix.exe --help\n"
        << "  matrix.exe /?\n\n"
        << "Частота: 1-30 линий/сек.\n"
        << "Скорость: 1-30 символов/сек.\n"
        << "Длина: 1-30 символов.\n"
        << "Y — случайные цвета линий, N — зеленые линии.\n"
        << "Вероятность взрыва: 1-1000 (в тысячных долях на каждом шаге).\n"
        << "Радиусы: 1-10, максимальный не меньше минимального.\n"
        << "Взрывы всегда имеют случайные цвета.\n"
        << "Esc — выход.\n";
}

int ApplicationManager::run(int argc, char* argv[]) {
    try {
        if (!parseArguments(argc, argv)) {
            return argc == 2 && (std::string(argv[1]) == "--help" ||
                   std::string(argv[1]) == "/?") ? 0 : 1;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    const int width = std::max(1, console.getWidth());
    const int height = std::max(1, console.getHeight());
    ScreenBuffer buffer(width, height);
    // Единый полиморфный контейнер линий и взрывов.
    FigureList figures;
    FigureList newFigures;

    std::uniform_int_distribution<int> xDistribution(0, width - 1);
    std::uniform_int_distribution<int> timeDistribution(0, 1000);
    ArrayList<std::chrono::milliseconds> spawnTimes;
    int nextSpawnIndex = 0;
    auto windowStart = AnimationClock::now();

    // Создает отсортированное расписание появления линий на одну секунду.
    auto generateSchedule = [&]() {
        spawnTimes.clear();
        for (int i = 0; i < frequency; ++i) {
            spawnTimes.pushBack(std::chrono::milliseconds(timeDistribution(generator)));
        }
        std::sort(spawnTimes.begin(), spawnTimes.end());
        nextSpawnIndex = 0;
    };
    generateSchedule();

    console.clearScreen();
    console.hideCursor();
    // Восстанавливаем консоль даже при исключении в процессе анимации.
    int exitCode = 0;
    std::string errorMessage;
    try {
        while (true) {
            if (_kbhit() && _getch() == 27) {
                break;
            }
            const auto currentTime = AnimationClock::now();

            // Создаем все линии, для которых наступил запланированный момент.
            while (true) {
                if (nextSpawnIndex < frequency) {
                    const auto spawnTime = windowStart + spawnTimes[nextSpawnIndex];
                    if (currentTime < spawnTime) break;
                    figures.pushBack(std::make_unique<Line>(
                        xDistribution(generator), length, speed, epilepsyMode,
                        generator, explosionProbability, minExplosionRadius,
                        maxExplosionRadius, height, spawnTime
                    ));
                    ++nextSpawnIndex;
                } else {
                    const auto nextWindow = windowStart + std::chrono::seconds(1);
                    if (currentTime < nextWindow) break;
                    windowStart = nextWindow;
                    generateSchedule();
                }
            }

            // Виртуальный вызов update работает одинаково для любой фигуры.
            // Новые взрывы храним отдельно, чтобы не менять контейнер при обходе.
            for (auto it = figures.begin(); it != figures.end();) {
                if (!(*it)->update(currentTime, newFigures)) {
                    it = figures.erase(it);
                } else {
                    ++it;
                }
            }

            // Добавляем созданные взрывы после завершения обхода.
            for (auto& figure : newFigures) {
                figures.pushBack(std::move(figure));
            }
            newFigures.clear();

            // Формируем общий кадр, а затем выводим только изменившиеся ячейки.
            buffer.clear();
            for (const auto& figure : figures) {
                figure->draw(buffer);
            }
            buffer.present(console);

            // Не создаем потоки; лишь ненадолго приостанавливаем главный цикл.
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    } catch (const std::exception& error) {
        exitCode = 1;
        errorMessage = error.what();
    }

    console.setColor(7);
    console.showCursor();
    console.clearScreen();
    if (exitCode != 0) {
        std::cerr << errorMessage << '\n';
    } else {
        std::cout << "Программа завершена.\n";
    }
    return exitCode;
}
