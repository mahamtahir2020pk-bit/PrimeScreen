// HashTable.h  
// This is hash table for finding a ticket by its ID.
// The table does not own the bookings, the show's BookingList does. it only points to them.

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Booking.h"

struct HashNode {
    int ticketID;
    Booking* booking;
    HashNode* next;
};

class HashTable {
private:
    HashNode** table;      // array of chains
    int capacity;
    int count;

    int hashFunction(int key) const { return key % capacity; }

    static bool isPrime(int n) {
        if (n < 2) return false;
        for (int d = 2; d * d <= n; d++)
            if (n % d == 0) return false;
        return true;
    }

    // Moves every node into a table about twice as big. O(n)
    void rehash() {
        int newCapacity = capacity * 2 + 1;
        while (!isPrime(newCapacity)) newCapacity++;

        HashNode** bigger = new HashNode * [newCapacity];
        for (int i = 0; i < newCapacity; i++)
            bigger[i] = nullptr;

        for (int i = 0; i < capacity; i++) {
            HashNode* cur = table[i];
            while (cur != nullptr) {
                HashNode* next = cur->next;
                int index = cur->ticketID % newCapacity;
                cur->next = bigger[index];
                bigger[index] = cur;
                cur = next;
            }
        }
        delete[] table;
        table = bigger;
        capacity = newCapacity;
    }

public:
    HashTable(int cap = 1009) : capacity(cap), count(0) {
        table = new HashNode * [capacity];
        for (int i = 0; i < capacity; i++)
            table[i] = nullptr;
    }

    ~HashTable() {
        clear();
        delete[] table;
    }

    int getCount() const { return count; }
    int getCapacity() const { return capacity; }

    // Returns false if the ticket ID already exists as duplicate IDs are not allowed.
    bool insert(int ticketID, Booking* booking) {
        if (search(ticketID) != nullptr)
            return false;

        // keep the load factor at or below 0.75
        if ((count + 1) * 4 > capacity * 3)
            rehash();

        int index = hashFunction(ticketID);
        HashNode* node = new HashNode;
        node->ticketID = ticketID;
        node->booking = booking;
        node->next = table[index];
        table[index] = node;
        count++;
        return true;
    }

    // This is O(1) on average. It Returns nullptr when the ticket does not exist.
    Booking* search(int ticketID) const {
        for (HashNode* cur = table[hashFunction(ticketID)]; cur != nullptr; cur = cur->next)

            if (cur->ticketID == ticketID)
                return cur->booking;

        return nullptr;
    }

    bool remove(int ticketID) {
        int index = hashFunction(ticketID);
        HashNode* prev = nullptr;
        HashNode* cur = table[index];

        while (cur != nullptr && cur->ticketID != ticketID) {
            prev = cur;
            cur = cur->next;
        }

        if (cur == nullptr)
            return false;

        if (prev == nullptr)
            table[index] = cur->next;
        else
            prev->next = cur->next;

        delete cur;
        count--;
        return true;
    }

    void clear() {
        for (int i = 0; i < capacity; i++) {
            HashNode* cur = table[i];
            while (cur != nullptr) {
                HashNode* next = cur->next;
                delete cur;
                cur = next;
            }
            table[i] = nullptr;
        }
        count = 0;
    }
};
#endif