#include "Line.h"
#include "Explosion.h"
#include "ScreenBuffer.h"

#include <string>

namespace {
    // Определяет, получает ли каждый символ собственный случайный цвет.
    constexpr bool COLOR_PER_SYMBOL = true;
    // Число равновероятных исходов для проверки взрыва.
    constexpr int PROBABILITY_SCALE = 1000;
}

int Line::randomColor() {
    std::uniform_int_distribution<int> distribution(1, 15);
    return distribution(generator);
}

char Line::randomSymbol() {
    static const std::string symbols = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*";
    std::uniform_int_distribution<std::size_t> distribution(0, symbols.size() - 1);
    return symbols[distribution(generator)];
}

Line::Line(int positionX, int lineLength, int lineSpeed, bool epilepsy,
           std::mt19937& rng, int probability, int minRadius, int maxRadius,
           int screenHeight, AnimationClock::time_point startTime)
    : x(positionX), length(lineLength), speed(lineSpeed), lineColor(10),
      epilepsyMode(epilepsy), generator(rng), explosionProbability(probability),
      minExplosionRadius(minRadius), maxExplosionRadius(maxRadius),
      height(screenHeight), currentY(screenHeight - 1), nextStepTime(startTime),
      stepInterval(std::chrono::duration_cast<AnimationClock::duration>(
          std::chrono::duration<double>(1.0 / speed))) {
    if (epilepsyMode && !COLOR_PER_SYMBOL) {
        lineColor = randomColor();
    }
}

void Line::trimTail() {
    // При движении за верхнюю границу хвост продолжает исчезать по одному символу.
    while (!cells.empty() && cells.back().y >= currentY + length) {
        cells.pop_back();
    }
}

void Line::tryExplode(AnimationClock::time_point stepTime, FigureList& newFigures) {
    // За пределами экрана нет видимого символа, который мог бы стать центром взрыва.
    if (cells.empty()) {
        return;
    }

    std::uniform_int_distribution<int> probabilityDistribution(1, PROBABILITY_SCALE);
    if (probabilityDistribution(generator) > explosionProbability) {
        return;
    }

    std::uniform_int_distribution<int> radiusDistribution(minExplosionRadius, maxExplosionRadius);
    const int radius = radiusDistribution(generator);

    // Центром является первый видимый символ линии в момент взрыва.
    newFigures.push_back(std::make_unique<Explosion>(
        x, cells.front().y, radius, generator, stepTime
    ));

    // Уменьшаем длину на единицу, сохраняя непрерывное движение головы.
    --length;
    trimTail();
    if (length == 0) {
        cells.clear();
    }
}

void Line::step(AnimationClock::time_point stepTime, FigureList& newFigures) {
    // Добавляем новый символ в голову, не перемещая уже отрисованные символы.
    if (currentY >= 0 && currentY < height) {
        int color = 10;
        if (epilepsyMode) {
            color = COLOR_PER_SYMBOL ? randomColor() : lineColor;
        }
        cells.push_front({currentY, randomSymbol(), color});
    }
    trimTail();
    tryExplode(stepTime, newFigures);
    --currentY;
}

bool Line::update(AnimationClock::time_point currentTime, FigureList& newFigures) {
    while (currentTime >= nextStepTime) {
        step(nextStepTime, newFigures);
        nextStepTime += stepInterval;

        // Линия уничтожена взрывами или полностью вышла за верхнюю границу.
        if (length == 0 || (currentY < 0 && cells.empty())) {
            return false;
        }
    }
    return true;
}

void Line::draw(ScreenBuffer& buffer) const {
    for (const auto& cell : cells) {
        buffer.setCell(x, cell.y, cell.value, cell.color);
    }
}
