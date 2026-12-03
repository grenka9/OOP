#pragma once
#include "List.h"

#include <stdexcept>
#include <utility>
#include <type_traits>

// Двусвязный список: каждый узел хранит элемент и ссылки на соседей.
template <typename T>
class LinkedList : public List<T> {
private:
    // Узел содержит значение и адреса соседних узлов.
    struct Node {
        T value;
        Node* previous;
        Node* next;

        explicit Node(T&& item, Node* before, Node* after)
            : value(std::move(item)), previous(before), next(after) {}
    };

    // границы списка и число принадлежащих ему узлов.
    Node* head = nullptr;
    Node* tail = nullptr;
    std::size_t count = 0;

    // находит узел по индексу, начиная с ближайшего конца списка.
    Node* nodeAt(std::size_t index) const {
        if (index >= count) throw std::out_of_range("LinkedList index");
        if (index < count / 2) {
            Node* node = head;
            for (std::size_t i = 0; i < index; ++i) node = node->next;
            return node;
        }
        Node* node = tail;
        for (std::size_t i = count - 1; i > index; --i) node = node->previous;
        return node;
    }

    // вставляет узел между соседями, исправляя граничные указатели.
    void link(T&& value, Node* before, Node* after) {
        Node* node = new Node(std::move(value), before, after);
        if (before) before->next = node;
        else head = node;
        if (after) after->previous = node;
        else tail = node;
        ++count;
    }

    // удаляет узел и возвращает следующий узел для продолжения обхода.
    Node* unlink(Node* node) noexcept {
        Node* next = node->next;
        if (node->previous) node->previous->next = next;
        else head = next;
        if (next) next->previous = node->previous;
        else tail = node->previous;
        delete node;
        --count;
        return next;
    }

public:
    // Итератор позволяет последовательно обходить узлы без поиска по индексу.
    template <bool IsConst>
    class BasicIterator {
        friend class LinkedList;
        using NodePointer = typename std::conditional<IsConst, const Node*, Node*>::type;
        NodePointer node;
        explicit BasicIterator(NodePointer position) : node(position) {}
    public:
        using Reference = typename std::conditional<IsConst, const T&, T&>::type;
        Reference operator*() const { return node->value; }
        BasicIterator& operator++() { node = node->next; return *this; }
        bool operator==(const BasicIterator& other) const { return node == other.node; }
        bool operator!=(const BasicIterator& other) const { return !(*this == other); }
    };
    using Iterator = BasicIterator<false>;
    using ConstIterator = BasicIterator<true>;

    // Создает пустой список и освобождает узлы при уничтожении.
    LinkedList() = default;
    ~LinkedList() override { clear(); }
    // Запрещаем поверхностное копирование владельца узлов.
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    // Добавляет элементы в конец или начало за O(1).
    void pushBack(T value) override { link(std::move(value), tail, nullptr); }
    void pushFront(T value) { link(std::move(value), nullptr, head); }

    // Вставляет элемент в указанную позицию.
    void insert(std::size_t index, T value) override {
        if (index > count) throw std::out_of_range("LinkedList insert");
        if (index == count) { pushBack(std::move(value)); return; }
        Node* after = nodeAt(index);
        link(std::move(value), after->previous, after);
    }

    // Удаляет элемент по индексу.
    void remove(std::size_t index) override { unlink(nodeAt(index)); }
    std::size_t size() const noexcept override { return count; }
    bool empty() const noexcept { return count == 0; }

    // Возвращает граничные элементы с проверкой пустого списка.
    T& front() { return (*this)[0]; }
    const T& front() const { return (*this)[0]; }
    T& back() { return (*this)[count - 1]; }
    const T& back() const { return (*this)[count - 1]; }
    T& operator[](std::size_t index) { return nodeAt(index)->value; }
    const T& operator[](std::size_t index) const { return nodeAt(index)->value; }

    void popBack() { remove(count - 1); }
    void popFront() { remove(0); }

    // Итератор должен принадлежать этому списку и указывать на живой узел.
    Iterator erase(Iterator position) {
        if (position == end()) throw std::out_of_range("LinkedList erase");
        return Iterator(unlink(position.node));
    }

    // Освобождает все узлы списка.
    void clear() noexcept { while (head) unlink(head); }

    Iterator begin() { return Iterator(head); }
    Iterator end() { return Iterator(nullptr); }
    ConstIterator begin() const { return ConstIterator(head); }
    ConstIterator end() const { return ConstIterator(nullptr); }
};
