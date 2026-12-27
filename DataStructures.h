// Our own Stack and Queue, both made with linked lists.
#ifndef DATASTRUCTURES_H
#define DATASTRUCTURES_H

// Stack: last in, first out. Used to match brackets.
template <class T>
class Stack {
    struct Node {
        T data;
        Node* next;
    };
    Node* head;

public:
    Stack() : head(nullptr) {}
    ~Stack() { while (!isEmpty()) pop(); }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    bool isEmpty() const { return head == nullptr; }
    void push(const T& value) { head = new Node{value, head}; }
    T top() const { return head->data; }   // only if not empty
    void pop() {                           // only if not empty
        Node* old = head;
        head = head->next;
        delete old;
    }
};

// Queue: first in, first out. Holds the tokens in order.
template <class T>
class Queue {
    struct Node {
        T data;
        Node* next;
    };
    Node* head;
    Node* tail;

public:
    Queue() : head(nullptr), tail(nullptr) {}
    ~Queue() { while (!isEmpty()) dequeue(); }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    bool isEmpty() const { return head == nullptr; }
    T front() const { return head->data; }   // only if not empty
    void enqueue(const T& value) {
        Node* node = new Node{value, nullptr};
        if (tail) tail->next = node;
        else head = node;
        tail = node;
    }
    void dequeue() {                         // only if not empty
        Node* old = head;
        head = head->next;
        if (!head) tail = nullptr;
        delete old;
    }
};

#endif
