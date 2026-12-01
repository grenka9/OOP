#pragma once
#include <random>
#include <string>

#include "ConsoleSystem.h"

// Управляет параметрами, расписанием появления линий и всеми фигурами.
class ApplicationManager {
private:
    // Объект для выполнения операций с консолью.
    ConsoleSystem console;
    // Общий генератор случайных чисел приложения.
    std::mt19937 generator{std::random_device{}()};

    int frequency = 3;
    int speed = 10;
    int length = 10;
    bool epilepsyMode = false;
    // Параметры взрыва (вероятность в тысячных долях).
    int explosionProbability = 100;
    int minExplosionRadius = 1;
    int maxExplosionRadius = 3;

    // Преобразует строку в целое число, проверяя отсутствие лишних символов.
    bool parseNumber(const std::string& text, int& result);
    // Считывает целое число в заданном диапазоне.
    int readNumber(const std::string& prompt, int minValue, int maxValue);
    // Считывает режим случайного изменения цветов.
    bool readEpilepsyMode();
    // Запрашивает семь параметров в диалоговом режиме.
    void interactiveInput();
    // Обрабатывает аргументы командной строки или запускает диалоговый ввод.
    bool parseArguments(int argc, char* argv[]);

public:
    // Выводит справку по использованию программы.
    static void printHelp();
    // Выполняет главный цикл приложения и восстанавливает состояние консоли.
    int run(int argc, char* argv[]);
};
