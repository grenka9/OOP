#include "ScreenBuffer.h"
#include "ConsoleSystem.h"
#include "Symbol.h"

#include <algorithm>
#include <cstddef>

ScreenBuffer::ScreenBuffer(int screenWidth, int screenHeight)
    : width(std::max(1, screenWidth)),
      height(std::max(1, screenHeight)),
      current(static_cast<std::size_t>(width) * height),
      previous(static_cast<std::size_t>(width) * height) {}

void ScreenBuffer::clear() {
    std::fill(current.begin(), current.end(), Cell{});
}

void ScreenBuffer::setCell(int x, int y, char value, int color, int layer) {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }

    Cell& cell = current[static_cast<std::size_t>(y) * width + x];
    if (layer >= cell.layer) {
        cell.value = value;
        cell.color = color;
        cell.layer = layer;
    }
}

void ScreenBuffer::present(ConsoleSystem& console) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto index = static_cast<std::size_t>(y) * width + x;
            const Cell& cell = current[index];
            const Cell& oldCell = previous[index];

            // Не перерисовываем неизменившиеся символы.
            if (cell.value == oldCell.value && cell.color == oldCell.color) {
                continue;
            }

            Symbol symbol(cell.value, cell.color);
            if (cell.value == ' ') {
                symbol.erase(console, x, y);
            } else {
                symbol.draw(console, x, y);
            }
        }
    }
    previous.swap(current);
}
