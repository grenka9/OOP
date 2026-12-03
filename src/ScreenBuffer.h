#pragma once
#include "ArrayList.h"

class ConsoleSystem;

// Хранит текущий и предыдущий кадры, предотвращая стирание чужих фигур.
class ScreenBuffer {
private:
    // Состояние одной ячейки экрана; слой задает приоритет отрисовки.
    struct Cell {
        char value = ' ';
        int color = 7;
        int layer = 0;
    };

    int width;
    int height;
    ArrayList<Cell> current;
    ArrayList<Cell> previous;

public:
    // Создает буферы с заданными размерами консоли.
    ScreenBuffer(int screenWidth, int screenHeight);

    // Подготавливает пустой кадр перед отрисовкой всех фигур.
    void clear();

    // Помещает символ в кадр, учитывая границы и приоритет слоя.
    void setCell(int x, int y, char value, int color, int layer = 0);

    // Выводит в консоль только изменившиеся ячейки.
    void present(ConsoleSystem& console);
};
