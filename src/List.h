#pragma once
#include <cstddef>

/* Абстрактный интерфейс последовательного контейнера.
Индексация начинается с нуля. Вставка разрешена и в позицию size(). */
template <typename T>
class List {
public:
    virtual ~List() = default;

    // добавляет элемент в конец; принимает и перемещаемые объекты.
    virtual void pushBack(T value) = 0;
    // вставляет элемент перед заданной позицией.
    virtual void insert(std::size_t index, T value) = 0;
    // вдаляет элемент по позиции.
    virtual void remove(std::size_t index) = 0;
    // возвращает текущее количество элементов.
    virtual std::size_t size() const noexcept = 0;
};
