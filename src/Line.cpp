#include "Line.h"
#include "ConsoleSystem.h"
#include "Symbol.h"

#include <conio.h>
#include <chrono>
#include <string>
#include <thread>
#include <random>

namespace {
    // Определяет, получает ли каждый символ линии собственный случайный цвет.
    constexpr bool COLOR_PER_SYMBOL = true;
}

int Line::randomColor() {
    std::uniform_int_distribution<int> dist(1, 15);
    return dist(generator);
}

char Line::randomSymbol() {
    static const std::string symbols =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "!@#$%^&*";

    std::uniform_int_distribution<std::size_t> dist(
        0, symbols.size() - 1
    );

    return symbols[dist(generator)];
}

Line::Line(int positionX, int lineLength, int lineSpeed,
           bool epilepsy, std::mt19937& rng)
    : x(positionX),
      length(lineLength),
      speed(lineSpeed),
      lineColor(10),
      epilepsyMode(epilepsy),
      generator(rng),
      currentY(0),
      nextStepTime(std::chrono::steady_clock::now()),
      stepInterval(1000/lineSpeed),
      initialized(false) {
    if (epilepsyMode && !COLOR_PER_SYMBOL) {
        lineColor = randomColor();
    }
}

bool Line::update(
ConsoleSystem& console,
std::chrono::steady_clock::time_point currentTime
) {
// При первом обновлении устанавливаем начальное положение линии.
if (!initialized) {
currentY = console.getHeight() - 1;
nextStepTime = currentTime;
initialized = true;
}

// Выполняем шаги, которые должны были произойти к текущему моменту.
while (currentTime >= nextStepTime) {
    const int height = console.getHeight();

    // Рисуем новый символ, если он находится внутри экрана.
    if (currentY >= 0 && currentY < height) {
        int color = 10;

        if (epilepsyMode) {
            color = COLOR_PER_SYMBOL
                ? randomColor()
                : lineColor;
        }

        Symbol symbol(randomSymbol(), color);
        symbol.draw(console, x, currentY);
    }

    // Стираем символ, который вышел за пределы заданной длины линии.
    int tailY = currentY + length;

    if (tailY >= 0 && tailY < height) {
        Symbol blank(' ', 7);
        blank.erase(console, x, tailY);
    }

    // Перемещаем линию на одну позицию вверх.
    --currentY;

    // Назначаем время следующего шага.
    nextStepTime += stepInterval;

    // Проверяем, полностью ли линия покинула экран.
    if (currentY < -(length - 1)) {
        // Удаляем оставшиеся символы линии в верхней части экрана.
        for (int clearY = 0; clearY < length; ++clearY) {
            Symbol blank(' ', 7);
            blank.erase(console, x, clearY);
        }

        return false;
    }
}

// Линия еще находится в процессе движения.
return true;

}