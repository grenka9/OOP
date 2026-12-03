#pragma once
#include "List.h"

#include <memory>
#include <stdexcept>
#include <utility>

// Динамический массив. Память выделяется с запасом, объекты создаются
// только в занятых ячейках. Поддерживает перемещаемые типы, включая unique_ptr.
template <typename T>
class ArrayList : public List<T> {
private:
    // Аллокатор управляет сырой памятью, а не хранением элементов.
    using Allocator = std::allocator<T>;
    using AllocatorTraits = std::allocator_traits<Allocator>;
    Allocator allocator;
    T* data;
    std::size_t count = 0;
    std::size_t capacity;

    // Увеличивает емкость при заполнении массива.
    void ensureCapacity() {
        if (count < capacity) return;
        const auto limit = AllocatorTraits::max_size(allocator);
        if (capacity >= limit) throw std::length_error("ArrayList capacity");
        reserve(capacity > limit / 2 ? limit : capacity * 2);
    }

    // Переносит существующие элементы в новый непрерывный блок памяти.
    void reserve(std::size_t newCapacity) {
        T* newData = allocator.allocate(newCapacity);
        std::size_t constructed = 0;
        try {
            for (; constructed < count; ++constructed) {
                AllocatorTraits::construct(allocator, newData + constructed,
                                    std::move_if_noexcept(data[constructed]));
            }
        } catch (...) {
            while (constructed) AllocatorTraits::destroy(allocator, newData + --constructed);
            allocator.deallocate(newData, newCapacity);
            throw;
        }
        for (std::size_t i = 0; i < count; ++i) AllocatorTraits::destroy(allocator, data + i);
        allocator.deallocate(data, capacity);
        data = newData;
        capacity = newCapacity;
    }

public:
    // Создает пустой массив с начальной емкостью.
    ArrayList() : data(allocator.allocate(8)), capacity(8) {}

    // Создает массив из initialSize элементов, инициализированных по умолчанию.
    explicit ArrayList(std::size_t initialSize) : ArrayList() {
        if (initialSize > capacity) reserve(initialSize);
        while (count < initialSize) {
            AllocatorTraits::construct(allocator, data + count);
            ++count;
        }
    }

    ~ArrayList() override {
        clear();
        allocator.deallocate(data, capacity);
    }
    // Запрещаем поверхностное копирование владеющего массива.
    ArrayList(const ArrayList&) = delete;
    ArrayList& operator=(const ArrayList&) = delete;

    // Добавляет элемент в конец, увеличивая емкость при необходимости.
    void pushBack(T value) override {
        ensureCapacity();
        AllocatorTraits::construct(allocator, data + count, std::move(value));
        ++count;
    }

    // Вставка в середину сдвигает элементы вправо.
    void insert(std::size_t index, T value) override {
        if (index > count) throw std::out_of_range("ArrayList insert");
        if (index == count) { pushBack(std::move(value)); return; }
        ensureCapacity();
        AllocatorTraits::construct(allocator, data + count, std::move_if_noexcept(data[count - 1]));
        ++count;
        for (std::size_t i = count - 2; i > index; --i) {
            data[i] = std::move(data[i - 1]);
        }
        data[index] = std::move(value);
    }

    // Удаление сдвигает следующие элементы влево.
    void remove(std::size_t index) override {
        if (index >= count) throw std::out_of_range("ArrayList remove");
        for (std::size_t i = index; i + 1 < count; ++i) {
            data[i] = std::move(data[i + 1]);
        }
        AllocatorTraits::destroy(allocator, data + --count);
    }

    std::size_t size() const noexcept override { return count; }
    bool empty() const noexcept { return count == 0; }

    // Доступ по индексу с проверкой границ.
    T& operator[](std::size_t index) {
        if (index >= count) throw std::out_of_range("ArrayList index");
        return data[index];
    }
    const T& operator[](std::size_t index) const {
        if (index >= count) throw std::out_of_range("ArrayList index");
        return data[index];
    }

    // Уничтожает элементы, оставляя выделенную емкость для повторного использования.
    void clear() noexcept { while (count) AllocatorTraits::destroy(allocator, data + --count); }

    // Обменивает содержимое массивов без копирования элементов.
    void swap(ArrayList& other) noexcept {
        std::swap(data, other.data);
        std::swap(count, other.count);
        std::swap(capacity, other.capacity);
    }

    // Указатели на непрерывную память используются как итераторы массива.
    T* begin() noexcept { return data; }
    T* end() noexcept { return data + count; }
    const T* begin() const noexcept { return data; }
    const T* end() const noexcept { return data + count; }
};
