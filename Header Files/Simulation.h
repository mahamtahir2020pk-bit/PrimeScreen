
// Simulation.h - 500 buyers arrive at random times, wait in a queue and are served by 3 counters.
// Sold-out handling: if the wanted show is full (or has no seats together), the buyer is offered
// another screening of the same movie. If there is none, the buyer is turned away.
#ifndef SIMULATION_H
#define SIMULATION_H

#include <iostream>
#include "Cinema.h"
using namespace std;

class Simulation {
private:
    Cinema& cinema;
    int totalBuyers;

    // results
    int firstChoice, movedToOther, declined, turnedAway, soldOutHits, seatsSold;
    long revenue;
    int printedNormal, printedSpecial;

    static const int COUNTERS = 3;
    static const int ACCEPT_OTHER_SHOW = 70;     // % of buyers who accept another screening

    // Prints only a few events so the screen does not fill up with 500 lines.
    void note(const string& text, bool special) {
        if (special && printedSpecial < 25) { cout << "  " << text << "\n"; printedSpecial++; }
        else if (!special && printedNormal < 5) { cout << "  " << text << "\n"; printedNormal++; }
    }

    // Serves one buyer at the counter.
    void serve(const Customer& c, int now, int counterNo) {
        Show* s = cinema.findShow(c.showID);
        if (s == nullptr) { turnedAway++; return; }

        string who = "[" + clockTime(now) + " C" + to_string(counterNo) + "] " + c.name + " x" +
            to_string(c.groupSize) + " (show " + to_string(c.showID) + "): ";
        Booking b;

        // 1) the show the buyer asked for: best K seats together (heap)
        if (cinema.bookBestSeats(s, c.groupSize, c.name, b)) {
            firstChoice++;
            seatsSold += b.seatCount;
            revenue += b.totalPrice;
            note(who + "booked " + seatRange(b.row, b.startCol, b.seatCount) + " (ticket " + to_string(b.ticketID) + ")", false);
            return;
        }

        // 2) sold out / no block of that size
        bool soldOut = (s->seatMap->countFree() == 0);
        if (soldOut) soldOutHits++;
        string why = soldOut ? "SOLD OUT" : "no seats together";

        SeatSuggestion alt;
        Show* other = cinema.findAlternativeShow(s, c.groupSize, alt);
        if (other == nullptr) {
            turnedAway++;
            note(who + why + ", no other screening -> turned away", true);
        }
        else if (rand() % 100 < ACCEPT_OTHER_SHOW &&
            cinema.bookSeats(other, alt.row, alt.startCol, c.groupSize, c.name, b)) {
            movedToOther++;
            seatsSold += b.seatCount;
            revenue += b.totalPrice;
            note(who + why + " -> moved to show " + to_string(other->showID) + " (" + other->slot + "), seats " +
                seatRange(b.row, b.startCol, b.seatCount), true);
        }
        else {
            declined++;
            note(who + why + " -> declined the other screening and left", true);
        }
    }

public:
    Simulation(Cinema& c, int buyers = 500) : cinema(c), totalBuyers(buyers) {}

    void run() {
        firstChoice = movedToOther = declined = turnedAway = soldOutHits = seatsSold = 0;
        revenue = 0;
        printedNormal = printedSpecial = 0;

        const int OPEN_TIME = 9 * 3600;                 // box office opens at 09:00

        // Buyers arrive at random times (1-120 seconds apart) and join the queue in arrival order.
        Queue<Customer> line;
        int clock = OPEN_TIME;
        for (int i = 0; i < totalBuyers; i++) {
            clock += 1 + rand() % 120;
            Customer c;
            c.customerID = i + 1;
            c.name = randomName();
            c.showID = 1 + rand() % (1 + rand() % cinema.showCount);   // low show IDs are more popular
            int r = rand() % 100;
            c.groupSize = r < 30 ? 1 : r < 60 ? 2 : r < 75 ? 3 : r < 90 ? 4 : r < 95 ? 5 : 6;
            c.arrivalSec = clock;
            line.enqueue(c);
        }

        int freeAt[COUNTERS];                           // time when each counter becomes free
        for (int i = 0; i < COUNTERS; i++) freeAt[i] = OPEN_TIME;

        cout << "\n  Selected events from the box office:\n";
        long waitSum = 0;
        int maxWait = 0, lastTime = OPEN_TIME;
        Customer c;
        while (line.dequeue(c)) {
            int best = 0;                               // the counter that is free first
            for (int i = 1; i < COUNTERS; i++)
                if (freeAt[i] < freeAt[best]) best = i;
            int start = (freeAt[best] > c.arrivalSec) ? freeAt[best] : c.arrivalSec;
            int wait = start - c.arrivalSec;
            waitSum += wait;
            if (wait > maxWait) maxWait = wait;

            serve(c, start, best + 1);

            freeAt[best] = start + 30 + rand() % 60 + 10 * c.groupSize;   // service time
            if (freeAt[best] > lastTime) lastTime = freeAt[best];
        }

        int soldOutShows = 0;
        for (int i = 0; i < cinema.showCount; i++)
            if (cinema.shows[i]->seatMap->countFree() == 0) soldOutShows++;

        int ok = firstChoice + movedToOther;
        cout << "\n  ================ SIMULATION REPORT ================\n";
        cout << "  Buyers: " << totalBuyers << "   Counters: " << COUNTERS << "\n";
        cout << "  Box office open " << clockTime(OPEN_TIME) << " - last buyer served " << clockTime(lastTime) << "\n\n";
        cout << "  Got seats in the show they wanted ..... " << firstChoice << "\n";
        cout << "  Moved to another screening ............ " << movedToOther << "\n";
        cout << "  Declined the other screening .......... " << declined << "\n";
        cout << "  Turned away (nothing available) ....... " << turnedAway << "\n";
        cout << "  Times the wanted show was SOLD OUT .... " << soldOutHits << "\n";
        cout << "  -> " << ok << " of " << totalBuyers << " buyers got tickets\n\n";
        cout << "  Seats sold: " << seatsSold << "   Revenue: $" << revenue << "\n";
        cout << "  Average wait: " << fixed1(waitSum / 60.0 / totalBuyers) << " min   Longest wait: "
            << fixed1(maxWait / 60.0) << " min\n";
        cout << "  Shows completely sold out at the end: " << soldOutShows << "\n";
    }
};

#endif
