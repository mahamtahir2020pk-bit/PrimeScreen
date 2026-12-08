// Queue.h - DATA STRUCTURE 6: queue (template, linked nodes). First in, first out.
// Used as the "CustomerQueue" at the ticket counter and for the buyer simulation.
#ifndef QUEUE_H
#define QUEUE_H

template <typename T>
class Queue {
public:
    struct Node {
        T data;
        Node* next;
    };

private:
    Node* frontNode;
    Node* rearNode;
    int count;

public:
    Queue() : frontNode(nullptr), rearNode(nullptr), count(0) {}
    ~Queue() { clear(); }

    bool isEmpty() const { return frontNode == nullptr; }
    int size() const { return count; }
    Node* getFront() const { return frontNode; }   // for displaying / saving (front first)

    void enqueue(const T& value) {                 // O(1): add at the back
        Node* node = new Node;
        node->data = value;
        node->next = nullptr;
        if (rearNode == nullptr) { frontNode = node; rearNode = node; }
        else { rearNode->next = node; rearNode = node; }
        count++;
    }

    bool dequeue(T& out) {                         // O(1): remove from the front
        if (frontNode == nullptr) return false;
        Node* node = frontNode;
        out = node->data;
        frontNode = node->next;
        if (frontNode == nullptr) rearNode = nullptr;
        delete node;
        count--;
        return true;
    }

    void clear() {
        T ignored;
        while (dequeue(ignored)) {}
    }
};

#endif