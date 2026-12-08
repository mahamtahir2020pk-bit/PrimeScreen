// Cinema.h 
//   SeatMap (2D array) + SeatMaxHeap (best seats) + BookingList (linked list, per show)
//   HashTable (ticket lookup) + Stack (undo cancellation) + Queue (ticket counter)
#ifndef CINEMA_H
#define CINEMA_H

#include <iostream>
#include <string>
#include <cmath>
#include "Utils.h"
#include "SeatMap.h"
#include "SeatMaxHeap.h"
#include "Booking.h"
#include "HashTable.h"
#include "Stack.h"
#include "Queue.h"
using namespace std;

typedef Stack<Booking> CancellationStack;   // cancelled bookings (newest on top)
typedef Queue<Customer> CustomerQueue;      // customers waiting at the counter

struct Movie {
    string title;
    int duration;       // in minutes
    Movie() : duration(0) {}
};

// The three rooms are Economy, Business and First Class.
struct Room {
    string name;
    int rows;
    int cols;
    int price;
    Room() : rows(0), cols(0), price(0) {}
};

// One screening: a movie, in a room, at a time. Every show has its own seat map and booking list.
class Show {
public:
    int showID;
    int movieIndex;
    int roomIndex;
    string slot;
    int price;
    SeatMap* seatMap;
    BookingList bookings;

    Show(int id, int movie, int room, const string& time, int p, int rows, int cols)
        : showID(id), movieIndex(movie), roomIndex(room), slot(time), price(p) {
        seatMap = new SeatMap(rows, cols);
    }
    ~Show() { delete seatMap; }

    Show(const Show&) = delete;
    Show& operator=(const Show&) = delete;
};

// Results of undoLastCancellation()
const int UNDO_NOTHING = 0;
const int UNDO_OK = 1;
const int UNDO_FAILED = 2;

class Cinema {
public:
    static const int MOVIE_COUNT = 6;
    static const int ROOM_COUNT = 3;
    static const int MAX_SHOWS = 60;
    static const int MAX_GROUP = 8;

    // Data members are public to keep the code easy to read for beginners.
    Movie movies[MOVIE_COUNT];
    Room rooms[ROOM_COUNT];
    Show** shows;                    // array of pointers to heap-allocated shows
    int showCount;
    HashTable ticketTable;
    CancellationStack cancelStack;
    CustomerQueue customerQueue;
    int nextTicketID;
    int nextCustomerID;

    Cinema() : showCount(0), nextTicketID(100001), nextCustomerID(1) {
        shows = new Show * [MAX_SHOWS];
    }

    ~Cinema() {
        clearShows();
        delete[] shows;
    }


    void clearShows() {
        for (int i = 0; i < showCount; i++) delete shows[i];
        showCount = 0;
    }

    // Returns nullptr if the indexes are wrong or there is no room for more shows.
    Show* addShow(int movieIdx, int roomIdx, const string& slot, int price) {
        if (movieIdx < 0 || movieIdx >= MOVIE_COUNT || roomIdx < 0 || roomIdx >= ROOM_COUNT) return nullptr;
        if (showCount >= MAX_SHOWS) return nullptr;
        Show* s = new Show(showCount + 1, movieIdx, roomIdx, slot, price,
            rooms[roomIdx].rows, rooms[roomIdx].cols);
        shows[showCount++] = s;
        return s;
    }

    bool isSlotTaken(int roomIdx, const string& slot) const {
        for (int i = 0; i < showCount; i++)
            if (shows[i]->roomIndex == roomIdx && shows[i]->slot == slot) return true;
        return false;
    }

    // Builds the default cinema
    void setupDefaults() {
        clearShows();
        const char* titles[MOVIE_COUNT] = { "Galaxy Drifters", "The Last Orchard", "Neon Harbor",
                                           "Desert Echo", "Silent Compass", "Paper Moons" };
        int lengths[MOVIE_COUNT] = { 120, 105, 135, 110, 125, 98 };
        for (int i = 0; i < MOVIE_COUNT; i++) {
            movies[i].title = titles[i];
            movies[i].duration = lengths[i];
        }

        const char* roomNames[ROOM_COUNT] = { "Economy", "Business", "First Class" };
        int roomRows[ROOM_COUNT] = { 10, 8, 6 };
        int roomCols[ROOM_COUNT] = { 12, 10, 8 };
        int roomPrice[ROOM_COUNT] = { 8, 12, 20 };
        for (int i = 0; i < ROOM_COUNT; i++) {
            rooms[i].name = roomNames[i];
            rooms[i].rows = roomRows[i];
            rooms[i].cols = roomCols[i];
            rooms[i].price = roomPrice[i];
        }

        const char* days[3] = { "Fri", "Sat", "Sun" };
        const char* times[4] = { "12:00", "15:30", "18:30", "21:30" };
        for (int d = 0; d < 3; d++)
            for (int t = 0; t < 4; t++)
                for (int r = 0; r < ROOM_COUNT; r++) {
                    int movie = (t % 2) * 3 + r;          // every movie always plays in the same room
                    addShow(movie, r, string(days[d]) + " " + times[t], rooms[r].price);
                }
    }


    Show* findShow(int id) const {
        if (id < 1 || id > showCount) return nullptr;
        return shows[id - 1];
    }

    Booking* findBooking(int ticketID) const { return ticketTable.search(ticketID); }

    int totalSeats() const {
        int total = 0;
        for (int i = 0; i < showCount; i++) total += shows[i]->seatMap->capacity();
        return total;
    }

    int seatsSold() const {
        int sold = 0;
        for (int i = 0; i < showCount; i++)
            sold += shows[i]->seatMap->capacity() - shows[i]->seatMap->countFree();
        return sold;
    }

    // The "Available Movies" table
    void displayShows() const {
        cout << "\n  " << padRight("ID", 5) << padRight("Movie", 27) << padRight("Room", 13)
            << padRight("Time", 11) << padRight("Price", 8) << "Free seats\n";
        cout << "  " << string(75, '-') << "\n";
        for (int i = 0; i < showCount; i++) {
            const Show* s = shows[i];
            cout << "  " << padRight(to_string(s->showID), 5)
                << padRight(movies[s->movieIndex].title, 27)
                << padRight(rooms[s->roomIndex].name, 13)
                << padRight(s->slot, 11)
                << padRight("$" + to_string(s->price), 8)
                << s->seatMap->countFree() << "/" << s->seatMap->capacity() << "\n";
        }
    }

    void printTicket(const Booking& b) const {
        const Show* s = findShow(b.showID);
        cout << "\n TICKET \n";
        cout << "  Ticket ID : " << b.ticketID << "\n";
        cout << "  Customer  : " << b.customerName << "\n";
        if (s != nullptr) {
            cout << "  Movie     : " << movies[s->movieIndex].title << "\n";
            cout << "  Room      : " << rooms[s->roomIndex].name << "\n";
            cout << "  Time      : " << s->slot << "  (Show " << s->showID << ")\n";
        }
        cout << "  Seats     : " << seatRange(b.row, b.startCol, b.seatCount) << "  (" << b.seatCount << " seat(s))\n";
        cout << "  Total     : $" << b.totalPrice << "\n\n";
    }


    // Finds every block of k free seats side by side, puts them all into a max-heap
    int suggestSeats(const Show* s, int k, SeatSuggestion out[], int maxOut) const {
        const SeatMap* map = s->seatMap;
        if (k < 1 || k > map->getCols() || maxOut < 1) return 0;

        SeatMaxHeap heap;
        double centreX = (map->getCols() - 1) / 2.0;      // the screen centre is in front of row A
        for (int r = 0; r < map->getRows(); r++) {
            for (int c = 0; c + k <= map->getCols(); c++) {
                if (!map->isBlockFree(r, c, k)) continue;
                double dx = (c + (k - 1) / 2.0) - centreX;
                double dy = r + 1;
                SeatSuggestion sug;
                sug.row = r;
                sug.startCol = c;
                sug.groupSize = k;
                sug.score = -std::sqrt(dx * dx + dy * dy);
                heap.insert(sug);
            }
        }
        int n = 0;
        SeatSuggestion best;
        while (n < maxOut && heap.extractMax(best)) out[n++] = best;
        return n;
    }

    bool bestSeats(const Show* s, int k, SeatSuggestion& best) const {
        return suggestSeats(s, k, &best, 1) == 1;
    }

    // another screening of the same movie that still has k seats together.
    Show* findAlternativeShow(const Show* s, int k, SeatSuggestion& seats) const {
        for (int i = 0; i < showCount; i++) {
            Show* other = shows[i];
            if (other == s || other->movieIndex != s->movieIndex) continue;
            if (bestSeats(other, k, seats)) return other;
        }
        return nullptr;
    }


    // Books k seats side by side. Returns false if they are not free.
    bool bookSeats(Show* s, int row, int col, int k, const string& name, Booking& out) {
        if (k < 1 || k > MAX_GROUP) return false;
        if (!s->seatMap->bookBlock(row, col, k)) return false;

        Booking b;
        b.ticketID = nextTicketID;
        b.customerName = name;
        b.showID = s->showID;
        b.row = row;
        b.startCol = col;
        b.seatCount = k;
        b.totalPrice = k * s->price;

        Booking* stored = s->bookings.addBooking(b);      // linked list owns the booking
        ticketTable.insert(b.ticketID, stored);          // hash table only points to it
        nextTicketID++;
        out = b;
        return true;
    }

    bool bookBestSeats(Show* s, int k, const string& name, Booking& out) {
        SeatSuggestion best;
        if (!bestSeats(s, k, best)) return false;
        return bookSeats(s, best.row, best.startCol, k, name, out);
    }

    // Puts a booking back exactly as it was (used by file loading and by undo).
    bool restoreBooking(const Booking& b) {
        Show* s = findShow(b.showID);
        if (s == nullptr) return false;
        if (ticketTable.search(b.ticketID) != nullptr) return false;       // duplicate ID
        if (!s->seatMap->bookBlock(b.row, b.startCol, b.seatCount)) return false;
        Booking* stored = s->bookings.addBooking(b);
        ticketTable.insert(b.ticketID, stored);
        if (b.ticketID >= nextTicketID) nextTicketID = b.ticketID + 1;
        return true;
    }


    bool cancelBooking(int ticketID, Booking& out) {
        Booking* found = ticketTable.search(ticketID);        // hash lookup
        if (found == nullptr) return false;
        Booking copy = *found;                               // copy first
        ticketTable.remove(ticketID);
        Show* s = findShow(copy.showID);
        if (s != nullptr) {
            s->seatMap->cancelBlock(copy.row, copy.startCol, copy.seatCount);
            s->bookings.removeBooking(ticketID);
        }
        cancelStack.push(copy);                              // newest cancellation on top
        out = copy;
        return true;
    }

    int undoLastCancellation(Booking& out) {
        Booking b;
        if (!cancelStack.pop(b)) return UNDO_NOTHING;
        out = b;
        if (!restoreBooking(b)) return UNDO_FAILED;          // seats were sold again meanwhile
        return UNDO_OK;
    }


    void clearAllBookings() {
        for (int i = 0; i < showCount; i++) {
            shows[i]->bookings.clear();
            shows[i]->seatMap->reset();
        }
        ticketTable.clear();
        cancelStack.clear();
        customerQueue.clear();
        nextTicketID = 100001;
        nextCustomerID = 1;
    }

    // Creates `count` random bookings (groups of 1-3 people) for the test dataset.
    // Every show keeps at least 35% of its seats free, so you can still try booking afterwards.
    int generateDataset(int count) {
        int made = 0, tries = 0;
        while (made < count && tries < count * 20) {
            tries++;
            Show* s = shows[rand() % showCount];
            if (s->seatMap->countFree() * 100 < s->seatMap->capacity() * 35) continue;
            int r = rand() % 5;
            int k = (r < 2) ? 1 : (r < 4) ? 2 : 3;
            Booking b;
            if (bookBestSeats(s, k, randomName(), b)) made++;
        }
        return made;
    }
};

#endif