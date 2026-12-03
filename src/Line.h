#pragma once
#include "Figure.h"

#include "LinkedList.h"
#include <random>

// Представляет движущуюся снизу вверх вертикальную линию.
class Line : public Figure {
private:
    // Видимый символ линии с собственной координатой и цветом.
    struct LineCell {
        int y;
        char value;
        int color;
    };

    // Горизонтальная координата, длина и скорость линии.
    int x;
    int length;
    int speed;
    int lineColor;
    bool epilepsyMode;
    std::mt19937& generator;

    // Параметры взрыва: вероятность в тысячных долях и диапазон радиусов.
    int explosionProbability;
    int minExplosionRadius;
    int maxExplosionRadius;

    // Размер экрана и координата следующего нового символа.
    int height;
    int currentY;
    AnimationClock::time_point nextStepTime;
    AnimationClock::duration stepInterval;
    // Символы хранятся от головы линии к хвосту.
    LinkedList<LineCell> cells;

    // Генерирует цвет и символ линии.
    int randomColor();
    char randomSymbol();
    // Удаляет символы, вышедшие за пределы текущей длины.
    void trimTail();
    // Проверяет вероятность и создает новую фигуру взрыва.
    void tryExplode(AnimationClock::time_point stepTime, FigureList& newFigures);
    // Выполняет один шаг движения линии.
    void step(AnimationClock::time_point stepTime, FigureList& newFigures);

public:
    // Инициализирует линию, параметры взрывов и время первого шага.
    Line(int positionX, int lineLength, int lineSpeed, bool epilepsy,
         std::mt19937& rng, int probability, int minRadius, int maxRadius,
         int screenHeight, AnimationClock::time_point startTime);

    // Обновляет линию без блокирующего ожидания.
    bool update(AnimationClock::time_point currentTime,
                FigureList& newFigures) override;

    // Отрисовывает текущие видимые символы линии.
    void draw(ScreenBuffer& buffer) const override;
};
