#pragma once
#include <random>
#include <chrono>

class ConsoleSystem;

// Представляет вертикальную линию из случайно генерируемых символов.
// Управляет движением линии, ее длиной, скоростью и цветовым режимом.
class Line {
private:
    // Горизонтальная координата расположения линии в консоли.
    int x;
    // Количество символов в линии.
    int length;
    // Скорость движения линии в символах за секунду.
    int speed;
    // Цвет всей линии, используемый при отключенном режиме случайного цвета каждого символа.
    int lineColor;
    // Показывает, включен ли режим случайного изменения цветов.
    bool epilepsyMode;
    // Ссылка на генератор случайных чисел приложения.
    std::mt19937& generator;

    // Текущая вертикальная координата верхнего символа линии.
    int currentY;
    // Время, когда необходимо выполнить следующий шаг движения.
    std::chrono::steady_clock::time_point nextStepTime;
    // Интервал времени между шагами движения.
    std::chrono::milliseconds stepInterval;
    // Показывает, было ли установлено начальное положение линии.
    bool initialized = false;

    // Генерирует случайный цвет консоли.
    int randomColor();
    // Генерирует случайный символ из заранее заданного набора.
    char randomSymbol();

public:
    // Инициализирует параметры линии и задает ее цвет.
    Line(int positionX, int lineLength, int lineSpeed,
         bool epilepsy, std::mt19937& rng);

    // Обновляет положение линии, если наступило время следующего шага.
    // Возвращает false, если линия полностью покинула экран.
    bool update(ConsoleSystem& console,
            std::chrono::steady_clock::time_point currentTime);

};
