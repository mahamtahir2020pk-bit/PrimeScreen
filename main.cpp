// PrimeScreen - Smart Cinema Ticketing and Seat Allocation System
// Data Structures and Algorithm Lab (CS216L) - Group 7

#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
#include "../include/Cinema.h"
#include "../include/FileManager.h"
#include "../include/Simulation.h"
using namespace std;

//helper functions
void printHeader(const Cinema& cinema) {
    cout << "                   P R I M E S C R E E N \n"
        << "        Smart Cinema Ticketing & Seat Allocation\n\n"
        << "  Shows: " << cinema.showCount << "   Tickets: " << cinema.ticketTable.getCount()
        << "   Seats sold: " << cinema.seatsSold() << " / " << cinema.totalSeats() << "\n";
}

void printMenu() {
    cout << "\n   1. Available Movies / Book Tickets\n"
        << "   2. View Seat Map of a Show\n"
        << "   3. Best Seat Suggestion for a Group\n"
        << "   4. Search Ticket by ID\n"
        << "   5. Cancel Ticket\n"
        << "   6. Undo Last Cancellation\n"
        << "   7. View All Bookings of a Show\n"
        << "   8. Ticket Counter Queue\n"
        << "   9. Run Simulation (500 buyers)\n"
        << "  10. Generate Test Dataset (1000 tickets)\n"
        << "  11. Reset All Bookings\n"
        << "  12. Save Data\n"
        << "  13. Cinema Administration\n"
        << "   0. Save and Exit\n";
}

// Shows the list of shows and lets the user pick one. Returns nullptr if the user goes back.
Show* selectShow(Cinema& cinema) {
    cinema.displayShows();
    int id = readInt("\n Enter show ID (0 = back): ",
        0, cinema.showCount);

    if (id == 0) return nullptr;

    Show* s = cinema.findShow(id);

    if (s == nullptr) {
        cout << " [!] Invalid show ID.\n";
        return nullptr;
    }
    return s;
}

// main menu actions

void bookTickets(Cinema& cinema) {

    cout << "\n   AVAILABLE MOVIES \n";

    Show* s = selectShow(cinema);
    if (s == nullptr) return;

    cout << "\n  " << cinema.movies[s->movieIndex].title << " - " << cinema.rooms[s->roomIndex].name
        << " - " << s->slot << " - $" << s->price << " per seat\n";
    s->seatMap->display();
    if (s->seatMap->countFree() == 0) {
        cout << "\n  This show is SOLD OUT.\n";
    }

    int k = readInt("\n  How many people in the group (1-" + to_string(Cinema::MAX_GROUP) + ", 0 = back): ", 0, Cinema::MAX_GROUP);

    if (k == 0)
        return;

    string name = readText("  Customer name: ");

    SeatSuggestion best[3];
    int found = cinema.suggestSeats(s, k, best, 3);

    // Not possible: no block of k seats together -> sold-out handling
    if (found == 0) {
        cout << "\n  Sorry, there are no " << k << " seats together in this show.\n";

        SeatSuggestion alt;
        Show* other = cinema.findAlternativeShow(s, k, alt);

        if (other == nullptr) {
            cout << "  No other screening of this movie has " << k << " seats together either.\n";
            return;
        }
        cout << "  But show " << other->showID << " (" << cinema.movies[other->movieIndex].title << ", " << cinema.rooms[other->roomIndex].name << ", " << other->slot << ") has seats " << seatRange(alt.row, alt.startCol, k) << ".\n";

        if (readYesNo("  Book those seats instead?")) {
            Booking b;

            if (cinema.bookSeats(other, alt.row, alt.startCol, k, name, b))
                cinema.printTicket(b);
            else
                cout << "  [!] Booking failed.\n";
        }
        return;
    }

    cout << "\n  Best seats for " << k << " people (closest to the screen centre):\n";

    for (int i = 0; i < found; i++)
        cout << "   " << (i + 1) << ". " << seatRange(best[i].row, best[i].startCol, k) << "   (distance " << fixed1(-best[i].score) << ")\n";

    s->seatMap->display(&best[0]);

    Booking b;
    if (readYesNo("\n  Book the best seats " + seatRange(best[0].row, best[0].startCol, k) + "?")) {
        if (cinema.bookSeats(s, best[0].row, best[0].startCol, k, name, b))
            cinema.printTicket(b);
        else
            cout << "  [!] Booking failed.\n";

        return;
    }

    // The user wants to choose the seats by hand.
    while (true) {
        string text = trim(readLine("  Enter the FIRST seat of your block (example C5, 0 = cancel): "));

        if (text == "0")
        {
            cout << "  Booking cancelled.\n";
            return;
        }

        int row = 0, col = 0;
        if (!parseSeat(text, s->seatMap->getRows(), s->seatMap->getCols(), row, col)) {
            cout << "  [!] That seat does not exist. Rows are A-" << (char)('A' + s->seatMap->getRows() - 1) << ", seats 1-" << s->seatMap->getCols() << ".\n";
            continue;
        }
        if (!s->seatMap->isBlockFree(row, col, k)) {
            cout << "  [!] " << k << " seats starting at " << seatLabel(row, col) << " are not all free.\n";
            continue;
        }
        if (cinema.bookSeats(s, row, col, k, name, b)) cinema.printTicket(b);

        return;
    }
}

void viewSeatMap(Cinema& cinema) {
    Show* s = selectShow(cinema);
    if (s == nullptr)
        return;
    cout << "\n  " << cinema.movies[s->movieIndex].title << " - " << cinema.rooms[s->roomIndex].name << " - " << s->slot;
    s->seatMap->display();
}

void bestSeatMenu(Cinema& cinema) {
    Show* s = selectShow(cinema);
    if (s == nullptr) return;
    int k = readInt("\n  Group size (1-" + to_string(Cinema::MAX_GROUP) + ", 0 = back): ", 0, Cinema::MAX_GROUP);
    if (k == 0) return;

    SeatSuggestion best[3];
    int found = cinema.suggestSeats(s, k, best, 3);
    if (found == 0) {
        cout << "\n  No block of " << k << " seats together is free in this show.\n";

        SeatSuggestion alt;
        Show* other = cinema.findAlternativeShow(s, k, alt);

        if (other != nullptr)
            cout << "  Try show " << other->showID << " (" << other->slot << "): seats " << seatRange(alt.row, alt.startCol, k) << " are free together.\n";

        return;
    }
    cout << "\n  Top " << found << " suggestion(s) for " << k << " people sitting together:\n";
    for (int i = 0; i < found; i++)
        cout << "   " << (i + 1) << ". " << seatRange(best[i].row, best[i].startCol, k) << "   (distance from screen centre: " << fixed1(-best[i].score) << ")\n";
    cout << "  The best option is shown with # on the map.\n";
    s->seatMap->display(&best[0]);
}

void searchTicket(Cinema& cinema) {
    int id = readInt("\n  Enter ticket ID (0 = back): ", 0, 999999999);

    if (id == 0)
        return;
    Booking* b = cinema.findBooking(id);

    if (b == nullptr)
        cout << "  [!] No active ticket with ID " << id << ".\n";

    else cinema.printTicket(*b);
}

void cancelTicket(Cinema& cinema) {
    int id = readInt("\n  Enter ticket ID to cancel (0 = back): ", 0, 999999999);

    if (id == 0)
        return;

    Booking* b = cinema.findBooking(id);

    if (b == nullptr)
    {
        cout << "  [!] No active ticket with ID " << id << ".\n";
        return;
    }
    cinema.printTicket(*b);

    if (!readYesNo("  Cancel this ticket?"))
    {
        cout << "  Nothing was cancelled.\n";
        return;
    }

    Booking done;
    if (cinema.cancelBooking(id, done)) {
        cout << " Ticket " << done.ticketID
            << " cancelled successfully.\n";
    }
    else {
        cout << " [!] Ticket cancellation failed.\n";
    }
}

void undoCancellation(Cinema& cinema) {
    Booking b;
    int result = cinema.undoLastCancellation(b);
    if (result == UNDO_NOTHING)
        cout << "\n  There is no cancellation to undo.\n";
    else if (result == UNDO_OK)
    {
        cout << "\n  Restored the last cancelled ticket:";
        cinema.printTicket(b);
    }
    else
        cout << "\n  [!] Ticket " << b.ticketID << " could not be restored because its seats were sold again.\n";
}

void viewShowBookings(Cinema& cinema) {
    Show* s = selectShow(cinema);

    if (s == nullptr)
        return;
    cout << "\n Bookings for " << cinema.movies[s->movieIndex].title
        << " - " << s->slot
        << " (" << s->bookings.getCount() << " bookings)\n";

    if (s->bookings.getCount() == 0)
    {
        cout << "  No bookings yet.\n";
        return;
    }
    cout << "  " << padRight("Ticket", 9) << padRight("Customer", 22) << padRight("Seats", 10) << "Price\n";
    for (BookingNode* n = s->bookings.getHead(); n != nullptr; n = n->next)
        cout << "  " << padRight(to_string(n->data.ticketID), 9) << padRight(n->data.customerName, 22) << padRight(seatRange(n->data.row, n->data.startCol, n->data.seatCount), 10) << "$" << n->data.totalPrice << "\n";
}

void counterMenu(Cinema& cinema) {
    while (true) {
        cout << "\n TICKET COUNTER QUEUE \n"
            << "  Customers waiting: " << cinema.customerQueue.size() << "\n"
            << "  1. Add customer to the queue\n"
            << "  2. Serve next customer\n"
            << "  3. Show the queue\n"
            << "  0. Back\n";
        int choice = readInt("  Enter (0-3): ", 0, 3);

        if (choice == 0) return;

        if (choice == 1) {
            string name = readText("\n  Customer name: ");
            Show* s = selectShow(cinema);

            if (s == nullptr)
                continue;
            int k = readInt("  Group size (1-" + to_string(Cinema::MAX_GROUP) + "): ", 1, Cinema::MAX_GROUP);

            Customer c;
            c.customerID = cinema.nextCustomerID++;
            c.name = name;
            c.showID = s->showID;
            c.groupSize = k;
            c.arrivalSec = 0;

            cinema.customerQueue.enqueue(c);

            cout << "  " << name << " joined the queue as customer #" << c.customerID << " (position " << cinema.customerQueue.size() << ").\n";
        }
        else if (choice == 2) {
            Customer c;
            if (!cinema.customerQueue.dequeue(c))
            {
                cout << "  The queue is empty.\n";
                continue;
            }

            Show* s = cinema.findShow(c.showID);
            cout << "  Now serving #" << c.customerID << " " << c.name << " (" << c.groupSize << " people).\n";

            Booking b;
            if (s != nullptr && cinema.bookBestSeats(s, c.groupSize, c.name, b)) {
                cinema.printTicket(b);
                continue;
            }
            cout << "  [!] No " << c.groupSize << " seats together in the requested show.\n";

            SeatSuggestion alt;
            Show* other = (s != nullptr) ? cinema.findAlternativeShow(s, c.groupSize, alt) : nullptr;

            if (other == nullptr)
            {
                cout << "  No other screening available. Customer leaves.\n";
                continue;
            }
            cout << "  Show " << other->showID << " (" << other->slot << ") has seats " << seatRange(alt.row, alt.startCol, c.groupSize) << ".\n";

            if (readYesNo("  Move the customer to that show?") && cinema.bookSeats(other, alt.row, alt.startCol, c.groupSize, c.name, b))
                cinema.printTicket(b);
            else
                cout << "  Customer leaves without a ticket.\n";
        }
        else {
            if (cinema.customerQueue.isEmpty())
            {
                cout << "  The queue is empty.\n";
                continue;
            }
            int pos = 1;

            cout << "\n  Pos  ID    Name                  Show  People\n";

            for (CustomerQueue::Node* n = cinema.customerQueue.getFront(); n != nullptr; n = n->next, pos++)
                cout << "  " << padRight(to_string(pos), 5) << padRight(to_string(n->data.customerID), 6) << padRight(n->data.name, 22) << padRight(to_string(n->data.showID), 6) << n->data.groupSize << "\n";
        }
    }
}

void runSimulation(Cinema& cinema) {
    cout << "\n  The simulation books real tickets for 500 random buyers.\n";
    if (readYesNo("  Clear all existing bookings first (recommended)?"))
        cinema.clearAllBookings();

    Simulation sim(cinema, 500);
    sim.run();
}

void generateData(Cinema& cinema) {
    if (!readYesNo("\n  This clears the current bookings and creates 1000 new tickets. Continue?"))
        return;
    cinema.clearAllBookings();
    int made = cinema.generateDataset(1000);
    cout << "  Created " << made << " tickets.\n";
}

void resetBookings(Cinema& cinema) {
    if (!readYesNo("\n  Delete ALL bookings, cancellations and the queue?"))
        return;
    cinema.clearAllBookings();
    cout << "  Everything was cleared. The cinema is empty now.\n";
}

void saveData(const Cinema& cinema) {
    string error;
    if (FileManager::saveAll(cinema, error))
        cout << "\n  All data saved.\n";
    else
        cout << "\n  [!] Could not save: " << error << "\n";
}

// Cinema Administration: occupancy report, add a show, change a price, edit a movie.
void listMovies(const Cinema& cinema) {
    cout << "\n";
    for (int i = 0; i < Cinema::MOVIE_COUNT; i++)
        cout << "  " << (i + 1) << ". " << cinema.movies[i].title << " (" << cinema.movies[i].duration << " min)\n";
}

void salesReport(const Cinema& cinema) {
    long total = 0;
    cout << "\n  " << padRight("Show", 6) << padRight("Movie", 28) << padRight("Time", 12)
        << padRight("Sold", 10) << "Revenue\n";
    for (int i = 0; i < cinema.showCount; i++) {
        const Show* s = cinema.shows[i];
        long revenue = 0;
        for (BookingNode* n = s->bookings.getHead(); n != nullptr; n = n->next)
            revenue += n->data.totalPrice;
        total += revenue;
        int sold = s->seatMap->capacity() - s->seatMap->countFree();
        cout << "  " << padRight(to_string(s->showID), 6) << padRight(cinema.movies[s->movieIndex].title, 28)
            << padRight(s->slot, 12) << padRight(to_string(sold) + "/" + to_string(s->seatMap->capacity()), 10)
            << "$" << revenue << "\n";
    }
    cout << "\n  Total revenue: $" << total << "\n";
}

void adminMenu(Cinema& cinema) {
    while (true) {
        cout << "\n CINEMA ADMINISTRATION \n"
            << "  1. Occupancy and revenue report\n"
            << "  2. Add a new show\n"
            << "  3. Change the ticket price of a show\n"
            << "  4. Edit a movie\n"
            << "  0. Back\n";
        int choice = readInt("  Enter (0-4): ", 0, 4);
        if (choice == 0) return;

        if (choice == 1) salesReport(cinema);
        else if (choice == 2) {
            if (cinema.showCount >= Cinema::MAX_SHOWS) {
                cout << "  [!] The schedule is full (" << Cinema::MAX_SHOWS << " shows).\n";
                continue;
            }
            listMovies(cinema);
            int movie = readInt("  Movie number (0 = back): ", 0, Cinema::MOVIE_COUNT);
            if (movie == 0) continue;
            for (int i = 0; i < Cinema::ROOM_COUNT; i++)
                cout << "  " << (i + 1) << ". " << cinema.rooms[i].name << "\n";
            int room = readInt("  Room number (0 = back): ", 0, Cinema::ROOM_COUNT);
            if (room == 0) continue;
            string slot = readText("  Day and time (example Mon 18:30): ");
            if (cinema.isSlotTaken(room - 1, slot)) {
                cout << "  [!] That room already has a show at " << slot << ".\n";
                continue;
            }
            int price = readInt("  Price per seat (1-1000): ", 1, 1000);
            Show* s = cinema.addShow(movie - 1, room - 1, slot, price);
            if (s != nullptr) cout << "  Added show " << s->showID << ".\n";
        }
        else if (choice == 3) {
            Show* s = selectShow(cinema);
            if (s == nullptr) continue;
            s->price = readInt("  New price per seat (1-1000): ", 1, 1000);
            cout << "  Price updated. Tickets already sold keep their old price.\n";
        }
        else {
            listMovies(cinema);
            int movie = readInt("  Movie number to edit (0 = back): ", 0, Cinema::MOVIE_COUNT);
            if (movie == 0) continue;
            cinema.movies[movie - 1].title = readText("  New title: ");
            cinema.movies[movie - 1].duration = readInt("  Duration in minutes (1-500): ", 1, 500);
            cout << "  Movie updated.\n";
        }
    }
}

//main

int main() {

    srand((unsigned int)time(0));
    Cinema cinema;

    string report;
    if (FileManager::loadAll(cinema, report)) {
        cout << "\n  " << report << "\n";
    }
    else if (FileManager::anyCoreFileExists()) {
        // Saved data is there but damaged: stop, so that nothing gets overwritten.
        cerr << "\n  [!] The saved data in data/ is damaged or incomplete.\n"
            << "  Check movies.txt, rooms.txt and shows.txt. Nothing was changed.\n";
        return 1;
    }
    else {
        cout << "\n  No saved data found. Creating the default cinema and generating 1000 test tickets\n";
        cinema.setupDefaults();

        int made = cinema.generateDataset(1000);

        cout << "  Done: " << cinema.showCount << " shows and " << made << " tickets created.\n";
    }

    try {
        while (true) {
            printHeader(cinema);
            printMenu();
            int choice = readInt("\n  Enter an option (0-13): ", 0, 13);
            if (choice == 0)
                break;

            switch (choice) {
            case 1:
                bookTickets(cinema);
                break;
            case 2:
                viewSeatMap(cinema);
                break;
            case 3:
                bestSeatMenu(cinema);
                break;
            case 4:
                searchTicket(cinema);
                break;
            case 5:
                cancelTicket(cinema);
                break;
            case 6:
                undoCancellation(cinema);
                break;
            case 7:
                viewShowBookings(cinema);
                break;
            case 8:
                counterMenu(cinema);
                break;
            case 9:
                runSimulation(cinema);
                break;
            case 10:
                generateData(cinema);
                break;
            case 11:
                resetBookings(cinema);
                break;
            case 12:
                saveData(cinema);
                break;
            case 13:
                adminMenu(cinema);
                break;
            }
            pause();
        }
    }
    catch (const InputClosed&) {
        cout << "\n  Input closed, saving and exiting.\n";
    }

    string error;
    if (!FileManager::saveAll(cinema, error)) {
        cerr << "  [!] Could not save data: " << error << "\n";
        return 1;
    }
    cout << "  All data saved. Goodbye!\n";

    return 0;
}