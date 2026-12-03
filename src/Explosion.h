#pragma once
#include "Figure.h"

#include <random>
#include "ArrayList.h"

// Представляет радиально расширяющийся взрыв случайных символов.
class Explosion : public Figure {
private:
    // Один символ текущего кольца взрыва.
    struct Particle {
        int x;
        int y;
        char value;
        int color;
    };

    // Центр взрыва в координатах консоли.
    int centerX;
    int centerY;
    // Текущий и предельный радиусы.
    int radius = 0;
    int maxRadius;
    std::mt19937& generator;
    // Время очередного расширения кольца.
    AnimationClock::time_point nextStepTime;
    ArrayList<Particle> particles;

    // Генерирует ромбовидное кольцо случайных символов и цветов.
    void generateParticles();

public:
    // Создает взрыв с заданным центром, радиусом и временем начала.
    Explosion(int x, int y, int finalRadius, std::mt19937& rng,
              AnimationClock::time_point startTime);

    // Расширяет взрыв на одну ячейку каждые 500 мс.
    bool update(AnimationClock::time_point currentTime,
                FigureList& newFigures) override;

    // Отрисовывает текущее кольцо взрыва поверх линий.
    void draw(ScreenBuffer& buffer) const override;
};
