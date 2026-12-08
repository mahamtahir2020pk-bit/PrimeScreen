// SeatMaxHeap.h - DATA STRUCTURE 2: max-heap (stored in a dynamic array).
// Holds seat suggestions;
#ifndef SEATMAXHEAP_H
#define SEATMAXHEAP_H

#include "SeatMap.h"

class SeatMaxHeap {
private:
    SeatSuggestion* heap;
    int capacity;
    int size;

    // Checks if suggestion a better than suggestion b
    // Higher score wins

    bool better(const SeatSuggestion& a, const SeatSuggestion& b) const {
        if (a.score > b.score + 0.000001) 
            return true;
        if (b.score > a.score + 0.000001)
            return false;
        if (a.row != b.row) 
            return a.row < b.row;
        return a.startCol < b.startCol;
    }

    void grow() {   // doubles the array when it is full
        SeatSuggestion* bigger = new SeatSuggestion[capacity * 2];
        for (int i = 0; i < size; i++) 
            bigger[i] = heap[i];
        delete[] heap;

        heap = bigger;
        capacity *= 2;
    }

    void heapifyUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!better(heap[i], heap[parent]))
                break;
            SeatSuggestion temp = heap[i];
            heap[i] = heap[parent];
            heap[parent] = temp;
            i = parent;
        }
    }

    void heapifyDown(int i) {
        while (true) {
            int left = 2 * i + 1, right = 2 * i + 2, best = i;

            if (left < size && better(heap[left], heap[best]))
                best = left;
            if (right < size && better(heap[right], heap[best])) 
                best = right;
            if (best == i)
                break;

            SeatSuggestion temp = heap[i];
            heap[i] = heap[best];
            heap[best] = temp;
            i = best;
        }
    }

public:
    SeatMaxHeap() : capacity(16), size(0)
    {
        heap = new SeatSuggestion[capacity];
    }
    ~SeatMaxHeap() 
    {
        delete[] heap; 
    }

    bool isEmpty() const 
    {
        return size == 0;
    }
    int getSize() const
    {
        return size;
    }

    // O(log n)
    void insert(const SeatSuggestion& s) {
        if (size == capacity)
            grow();

        heap[size] = s;
        heapifyUp(size);
        size++;
    }

    // Removes and returns the best suggestion. O(log n)
    bool extractMax(SeatSuggestion& out) {
        if (size == 0)
            return false;

        out = heap[0];
        size--;
        heap[0] = heap[size];
        heapifyDown(0);

        return true;
    }
};

#endif