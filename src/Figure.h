#pragma once
#include <chrono>
#include <memory>
#include "LinkedList.h"

class ScreenBuffer;
class Figure;

// Общий тип времени для всех анимируемых фигур.
using AnimationClock = std::chrono::steady_clock;
// Контейнер фигур с автоматическим управлением памятью.
using FigureList = LinkedList<std::unique_ptr<Figure>>;

// Абстрактная фигура: задает общий интерфейс анимации и отрисовки.
class Figure {
public:
    // Обеспечивает корректное уничтожение объектов производных классов.
    virtual ~Figure() = default;

    // Обновляет состояние, при необходимости добавляет новые фигуры.
    // Возвращает false, если фигура завершила анимацию.
    virtual bool update(AnimationClock::time_point currentTime,
                        FigureList& newFigures) = 0;

    // Помещает видимые символы фигуры в общий буфер кадра.
    virtual void draw(ScreenBuffer& buffer) const = 0;
};
