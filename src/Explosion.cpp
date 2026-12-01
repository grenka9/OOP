#include "Explosion.h"
#include "ScreenBuffer.h"

#include <cstdlib>
#include <string>

namespace {
    // Независимая от скорости линии задержка между этапами взрыва.
    constexpr int EXPLOSION_STEP_MS = 500;
    // Взрыв отрисовывается поверх обычных линий.
    constexpr int EXPLOSION_LAYER = 1;
}

Explosion::Explosion(int x, int y, int finalRadius, std::mt19937& rng,
                     AnimationClock::time_point startTime)
    : centerX(x), centerY(y), maxRadius(finalRadius), generator(rng),
      nextStepTime(startTime + std::chrono::milliseconds(EXPLOSION_STEP_MS)) {
    generateParticles();
}

void Explosion::generateParticles() {
    static const std::string symbols = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*";
    std::uniform_int_distribution<std::size_t> symbolDistribution(0, symbols.size() - 1);
    std::uniform_int_distribution<int> colorDistribution(1, 15);
    particles.clear();

    // Условие |dx| + |dy| == radius образует кольцо в форме ромба.
    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            if (std::abs(dx) + std::abs(dy) != radius) {
                continue;
            }
            particles.push_back({centerX + dx, centerY + dy,
                                 symbols[symbolDistribution(generator)],
                                 colorDistribution(generator)});
        }
    }
}

bool Explosion::update(AnimationClock::time_point currentTime, FigureList&) {
    while (currentTime >= nextStepTime) {
        // Последнее кольцо показывается еще 500 мс, затем исчезает.
        if (radius >= maxRadius) {
            return false;
        }
        ++radius;
        generateParticles();
        nextStepTime += std::chrono::milliseconds(EXPLOSION_STEP_MS);
    }
    return true;
}

void Explosion::draw(ScreenBuffer& buffer) const {
    for (const auto& particle : particles) {
        buffer.setCell(particle.x, particle.y, particle.value,
                       particle.color, EXPLOSION_LAYER);
    }
}
