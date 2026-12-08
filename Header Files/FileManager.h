// FileManager.h is a header file for saving and loading everything 
// in plain text files. Fields are separated by '|'.
//   movies.txt     title | duration
//   rooms.txt      name | rows | cols | price
//   shows.txt      movieIndex | roomIndex | slot | price          (show ID = line number)
//   bookings.txt   ticketID | showID | customer | row | firstCol | count | price
//   cancelled.txt  same as bookings.txt, newest cancellation first (rebuilds the undo stack)
//   queue.txt      customerID | name | showID | groupSize | arrivalSec   (front of the line first)
//   meta.txt       nextTicketID | nextCustomerID
// Loading is careful. A bad line is skipped so it never crashes the program.

#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <fstream>
#include <string>
#include "Cinema.h"
using namespace std;

class FileManager {
private:
    static void writeBooking(ofstream& f, const Booking& b) {
        f << b.ticketID << '|' << b.showID << '|' << b.customerName << '|' << b.row << '|'
            << b.startCol << '|' << b.seatCount << '|' << b.totalPrice << '\n';
    }

    static bool parseBooking(const string& line, Booking& b) {
        string p[7];
        if (splitLine(line, p, 7) != 7) return false;

        if (!toInt(p[0], b.ticketID) || !toInt(p[1], b.showID) || !toInt(p[3], b.row) ||
            !toInt(p[4], b.startCol) || !toInt(p[5], b.seatCount) || !toInt(p[6], b.totalPrice))
            return false;

        b.customerName = p[2];
        if (b.customerName.empty() || b.ticketID <= 0 || b.showID <= 0)
            return false;

        if (b.seatCount < 1 || b.seatCount > Cinema::MAX_GROUP)
            return false;

        return true;
    }

    // Keeps a copy of a file before the program rewrites it.
    static void backup(const string& path) {
        ifstream in(path.c_str());
        if (!in) return;
        ofstream out((path + ".bak").c_str());
        string line;
        while (getline(in, line)) out << line << '\n';
    }

public:
    static bool anyCoreFileExists() {
        ifstream mf("data/movies.txt"), rf("data/rooms.txt"), sf("data/shows.txt"), bf("data/bookings.txt");
        return mf || rf || sf || bf;
    }

    static bool saveAll(const Cinema& c, string& error) {
        {
            ofstream file("data/movies.txt");
            if (!file) {
                error = "cannot write data/movies.txt (run the program from the project folder)";
                return false;
            }
            for (int i = 0; i < Cinema::MOVIE_COUNT; i++)
                file << c.movies[i].title << '|' << c.movies[i].duration << '\n';
        }
        {
            ofstream file("data/rooms.txt");
            if (!file) {
                error = "cannot write data/rooms.txt (run the program from the project folder)";
                return false;
            }
            for (int i = 0; i < Cinema::ROOM_COUNT; i++)
                file << c.rooms[i].name << '|' << c.rooms[i].rows << '|' << c.rooms[i].cols << '|' << c.rooms[i].price << '\n';
        }
        {
            ofstream file("data/shows.txt");
            if (!file) {
                error = "cannot write data/shows.txt (run the program from the project folder)";
                return false;
            }

            for (int i = 0; i < c.showCount; i++) {
                const Show* s = c.shows[i];
                file << s->movieIndex << '|' << s->roomIndex << '|' << s->slot << '|' << s->price << '\n';
            }
        }
        {
            ofstream file("data/bookings.txt");
            if (!file) {
                error = "cannot write data/bookings.txt (run the program from the project folder)";
                return false;
            }
            for (int i = 0; i < c.showCount; i++)
                for (BookingNode* n = c.shows[i]->bookings.getHead(); n != nullptr; n = n->next)
                    writeBooking(file, n->data);
        }
        {
            ofstream file("data/cancelled.txt");
            if (!file) {
                error = "cannot write data/cancelled.txt (run the program from the project folder)";
                return false;
            }
            for (CancellationStack::Node* n = c.cancelStack.getTop(); n != nullptr; n = n->next)
                writeBooking(file, n->data);
        }
        {
            ofstream file("data/queue.txt");
            if (!file) {
                error = "cannot write data/queue.txt (run the program from the project folder)";
                return false;
            }
            for (CustomerQueue::Node* n = c.customerQueue.getFront(); n != nullptr; n = n->next)
                file << n->data.customerID << '|' << n->data.name << '|' << n->data.showID << '|'
                << n->data.groupSize << '|' << n->data.arrivalSec << '\n';
        }
        {
            ofstream file("data/meta.txt");
            if (!file) {
                error = "cannot write data/meta.txt (run the program from the project folder)";
                return false;
            }
            file << c.nextTicketID << '|' << c.nextCustomerID << '\n';
        }
        return true;
    }

    // Returns false when there is no usable saved cinema, the caller will then build the defaults.
    static bool loadAll(Cinema& c, string& report) {
        ifstream mf("data/movies.txt"), rf("data/rooms.txt"), sf("data/shows.txt");
        if (!mf || !rf || !sf) return false;

        string line;
        string p[7];

        int n = 0;
        while (n < Cinema::MOVIE_COUNT && getline(mf, line)) {
            line = trim(line);
            if (line.empty())
                continue;

            int duration = 0;
            if (splitLine(line, p, 2) != 2 || p[0].empty() || !toInt(p[1], duration)) return false;

            c.movies[n].title = p[0];
            c.movies[n].duration = duration;
            n++;
        }
        if (n != Cinema::MOVIE_COUNT) return false;

        n = 0;
        while (n < Cinema::ROOM_COUNT && getline(rf, line)) {
            line = trim(line);
            if (line.empty()) continue;

            int rows = 0, cols = 0, price = 0;
            if (splitLine(line, p, 4) != 4 || p[0].empty() || !toInt(p[1], rows) ||
                !toInt(p[2], cols) || !toInt(p[3], price) || rows < 1 || rows > 26 || cols < 1 || cols > 30)
                return false;

            c.rooms[n].name = p[0];
            c.rooms[n].rows = rows;
            c.rooms[n].cols = cols;
            c.rooms[n].price = price;
            n++;
        }
        if (n != Cinema::ROOM_COUNT) return false;

        c.clearShows();
        while (getline(sf, line)) {
            line = trim(line);
            if (line.empty()) continue;

            int movie = 0, room = 0, price = 0;
            if (splitLine(line, p, 4) != 4 || !toInt(p[0], movie) || !toInt(p[1], room) ||
                p[2].empty() || !toInt(p[3], price) || c.addShow(movie, room, p[2], price) == nullptr)
                return false;
        }
        if (c.showCount == 0) return false;

        int skipped = 0, tickets = 0, undoable = 0, queued = 0;

        ifstream bf("data/bookings.txt");
        while (bf && getline(bf, line)) {
            line = trim(line);
            if (line.empty()) continue;

            Booking b;
            if (!parseBooking(line, b) || !c.restoreBooking(b)) {
                skipped++;
                continue;
            }
            tickets++;
        }

        ifstream cf("data/cancelled.txt");
        Stack<Booking> temp;
        while (cf && getline(cf, line)) {
            line = trim(line);
            if (line.empty()) continue;

            Booking b;
            if (!parseBooking(line, b)) {
                skipped++;
                continue;
            }

            temp.push(b);
            if (b.ticketID >= c.nextTicketID) c.nextTicketID = b.ticketID + 1;
            undoable++;
        }
        Booking moved;
        while (temp.pop(moved))
            c.cancelStack.push(moved);

        ifstream qf("data/queue.txt");
        while (qf && getline(qf, line)) {
            line = trim(line);
            if (line.empty())
                continue;

            Customer cu;
            if (splitLine(line, p, 5) != 5 || !toInt(p[0], cu.customerID) || p[1].empty() ||
                !toInt(p[2], cu.showID) || !toInt(p[3], cu.groupSize) || !toInt(p[4], cu.arrivalSec) ||
                c.findShow(cu.showID) == nullptr || cu.groupSize < 1 || cu.groupSize > Cinema::MAX_GROUP) {
                skipped++;
                continue;
            }

            cu.name = p[1];
            c.customerQueue.enqueue(cu);
            if (cu.customerID >= c.nextCustomerID)
                c.nextCustomerID = cu.customerID + 1;

            queued++;
        }

        ifstream metaf("data/meta.txt");
        if (metaf && getline(metaf, line)) {
            int t = 0, cust = 0;
            if (splitLine(trim(line), p, 2) == 2 && toInt(p[0], t) && toInt(p[1], cust)) {
                if (t > c.nextTicketID)
                    c.nextTicketID = t;
                if (cust > c.nextCustomerID)
                    c.nextCustomerID = cust;
            }
        }

        report = "Loaded " + to_string(c.showCount) + " shows, " + to_string(tickets) + " tickets, " +
            to_string(undoable) + " undoable cancellations, " + to_string(queued) + " queued customers";

        if (skipped > 0) {
            backup("data/bookings.txt");
            backup("data/cancelled.txt");
            backup("data/queue.txt");
            report += " (" + to_string(skipped) + " invalid lines skipped, originals kept as .bak)";
        }

        report += ".";
        return true;
    }
};
#endif