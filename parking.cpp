// Smart Parking Fee Calculation System
// Concepts: Classes, Inheritance, Polymorphism, Abstract class, Encapsulation,
//           STL vector, smart pointers, static members, enum class, exceptions-free validation

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>
using namespace std;

enum class VehicleType { TWO_WHEELER = 1, CAR = 2, TRUCK = 3 };

/* ---------------------------------------------------------------- */
/* Class 1 : Vehicle (abstract base class)                          */
/* ---------------------------------------------------------------- */
class Vehicle {
protected:
    string number;
    string owner;

public:
    Vehicle(const string &n, const string &o) : number(n), owner(o) {}
    virtual ~Vehicle() {}

    string getNumber() const { return number; }
    string getOwner() const { return owner; }

    virtual VehicleType getType() const = 0;
    virtual string getTypeName() const = 0;
    virtual double getRatePerHour() const = 0;
};

/* Class 2, 3, 4 : derived vehicle classes */
class TwoWheeler : public Vehicle {
public:
    TwoWheeler(const string &n, const string &o) : Vehicle(n, o) {}
    VehicleType getType() const override { return VehicleType::TWO_WHEELER; }
    string getTypeName() const override { return "Two-Wheeler"; }
    double getRatePerHour() const override { return 10.0; }
};

class Car : public Vehicle {
public:
    Car(const string &n, const string &o) : Vehicle(n, o) {}
    VehicleType getType() const override { return VehicleType::CAR; }
    string getTypeName() const override { return "Car"; }
    double getRatePerHour() const override { return 20.0; }
};

class Truck : public Vehicle {
public:
    Truck(const string &n, const string &o) : Vehicle(n, o) {}
    VehicleType getType() const override { return VehicleType::TRUCK; }
    string getTypeName() const override { return "Truck"; }
    double getRatePerHour() const override { return 40.0; }
};

/* ---------------------------------------------------------------- */
/* Class 5 : ParkingSlot                                            */
/* ---------------------------------------------------------------- */
class ParkingSlot {
    int slotNo;
    VehicleType type;
    bool occupied;

public:
    ParkingSlot(int no, VehicleType t) : slotNo(no), type(t), occupied(false) {}
    int getSlotNo() const { return slotNo; }
    VehicleType getType() const { return type; }
    bool isOccupied() const { return occupied; }
    void occupy() { occupied = true; }
    void release() { occupied = false; }
};

/* ---------------------------------------------------------------- */
/* Class 6 : ParkingTicket                                          */
/* ---------------------------------------------------------------- */
class ParkingTicket {
    int id;
    shared_ptr<Vehicle> vehicle;
    int slotNo;
    time_t entryTime;
    bool active;

public:
    ParkingTicket(int i, shared_ptr<Vehicle> v, int s)
        : id(i), vehicle(v), slotNo(s), entryTime(time(nullptr)), active(true) {}

    int getId() const { return id; }
    string getIdText() const { return "T" + to_string(id); }
    shared_ptr<Vehicle> getVehicle() const { return vehicle; }
    int getSlotNo() const { return slotNo; }
    time_t getEntryTime() const { return entryTime; }
    bool isActive() const { return active; }
    void close() { active = false; }

    string entryTimeText() const {
        char buf[32];
        strftime(buf, sizeof(buf), "%d-%m-%Y %H:%M:%S", localtime(&entryTime));
        return string(buf);
    }

    void print() const {
        cout << "\n------------ PARKING TICKET ------------\n"
             << "Ticket ID   : " << getIdText() << "\n"
             << "Vehicle No. : " << vehicle->getNumber() << "\n"
             << "Owner       : " << vehicle->getOwner() << "\n"
             << "Type        : " << vehicle->getTypeName() << "\n"
             << "Slot No.    : " << slotNo << "\n"
             << "Entry Time  : " << entryTimeText() << "\n"
             << "----------------------------------------\n";
    }
};

/* ---------------------------------------------------------------- */
/* Class 7 : FeeCalculator                                          */
/* ---------------------------------------------------------------- */
class FeeCalculator {
public:
    static constexpr double GST_RATE = 0.18;

    // Parking time is rounded UP to the next full hour (minimum 1 hour)
    static int billableHours(int minutes) {
        int hours = (int)ceil(minutes / 60.0);
        return hours < 1 ? 1 : hours;
    }
    static double baseFee(int minutes, double ratePerHour) {
        return billableHours(minutes) * ratePerHour;
    }
    static double gst(double base) { return base * GST_RATE; }
    static double total(double base) { return base + gst(base); }
};

/* ---------------------------------------------------------------- */
/* Class 8 : Payment                                                */
/* ---------------------------------------------------------------- */
class Payment {
    int paymentId;
    int ticketId;
    double amount;
    int mode;  // 1-Cash, 2-Card, 3-UPI
    bool success;

public:
    Payment(int pid, int tid, double amt, int m)
        : paymentId(pid), ticketId(tid), amount(amt), mode(m), success(true) {}

    double getAmount() const { return amount; }
    bool isSuccess() const { return success; }
    string getPaymentIdText() const { return "P" + to_string(paymentId); }
    string getModeText() const {
        if (mode == 1) return "Cash";
        if (mode == 2) return "Card";
        return "UPI";
    }
    int getTicketId() const { return ticketId; }
};

/* ---------------------------------------------------------------- */
/* Class 9 : ParkingLot (controller – manages everything)           */
/* ---------------------------------------------------------------- */
class ParkingLot {
    string name;
    vector<ParkingSlot> slots;
    vector<ParkingTicket> tickets;
    vector<Payment> payments;
    int nextTicketId;
    int nextPaymentId;
    double revenue;

    int totalSlots(VehicleType t) const {
        int c = 0;
        for (const auto &s : slots) if (s.getType() == t) c++;
        return c;
    }
    int freeSlots(VehicleType t) const {
        int c = 0;
        for (const auto &s : slots) if (s.getType() == t && !s.isOccupied()) c++;
        return c;
    }
    ParkingSlot *findFreeSlot(VehicleType t) {
        for (auto &s : slots) if (s.getType() == t && !s.isOccupied()) return &s;
        return nullptr;
    }
    ParkingSlot *findSlot(int no) {
        for (auto &s : slots) if (s.getSlotNo() == no) return &s;
        return nullptr;
    }
    ParkingTicket *findActiveTicket(int id) {
        for (auto &t : tickets) if (t.getId() == id && t.isActive()) return &t;
        return nullptr;
    }

public:
    ParkingLot(const string &n, int two, int car, int truck)
        : name(n), nextTicketId(1001), nextPaymentId(5001), revenue(0.0) {
        int no = 1;
        for (int i = 0; i < two; i++)   slots.emplace_back(no++, VehicleType::TWO_WHEELER);
        for (int i = 0; i < car; i++)   slots.emplace_back(no++, VehicleType::CAR);
        for (int i = 0; i < truck; i++) slots.emplace_back(no++, VehicleType::TRUCK);
    }

    void vehicleEntry(shared_ptr<Vehicle> v) {
        ParkingSlot *slot = findFreeSlot(v->getType());
        if (!slot) {
            cout << "\nSorry! No free slot available for " << v->getTypeName() << ".\n";
            return;
        }
        slot->occupy();
        tickets.emplace_back(nextTicketId++, v, slot->getSlotNo());
        tickets.back().print();
    }

    void vehicleExit(int ticketId, int parkedMinutes, int mode) {
        ParkingTicket *t = findActiveTicket(ticketId);
        if (!t) {
            cout << "\nInvalid or already closed ticket!\n";
            return;
        }
        int minutes = parkedMinutes;
        if (minutes < 0) minutes = (int)difftime(time(nullptr), t->getEntryTime()) / 60;

        double rate = t->getVehicle()->getRatePerHour();
        double base = FeeCalculator::baseFee(minutes, rate);
        double gst = FeeCalculator::gst(base);
        double total = FeeCalculator::total(base);

        payments.emplace_back(nextPaymentId++, ticketId, total, mode);
        const Payment &p = payments.back();
        revenue += p.getAmount();

        t->close();
        findSlot(t->getSlotNo())->release();

        cout << fixed << setprecision(2);
        cout << "\n---------------- PARKING BILL ----------------\n"
             << "Vehicle No. : " << t->getVehicle()->getNumber()
             << " (" << t->getVehicle()->getTypeName() << ")\n"
             << "Duration    : " << minutes << " minutes\n"
             << "Rate        : Rs. " << (int)rate << " per hour\n"
             << "Base Fee    : Rs. " << base << "\n"
             << "GST (18%)   : Rs. " << gst << "\n"
             << "TOTAL       : Rs. " << total << "\n"
             << "Payment ID  : " << p.getPaymentIdText()
             << " (Ticket " << t->getIdText() << ")\n"
             << "Mode        : " << p.getModeText() << "\n"
             << "Status      : " << (p.isSuccess() ? "SUCCESS" : "FAILED") << "\n"
             << "----------------------------------------------\n";
    }

    void showActiveRecords() const {
        int count = 0;
        for (const auto &t : tickets) if (t.isActive()) count++;
        cout << "\nActive Parking Records (" << count << ")\n";
        if (count == 0) return;
        cout << left << setw(8) << "Ticket" << setw(14) << "Vehicle No."
             << setw(13) << "Type" << setw(6) << "Slot" << "Entry Time\n";
        for (const auto &t : tickets) {
            if (!t.isActive()) continue;
            cout << left << setw(8) << t.getIdText()
                 << setw(14) << t.getVehicle()->getNumber()
                 << setw(13) << t.getVehicle()->getTypeName()
                 << setw(6) << t.getSlotNo() << t.entryTimeText() << "\n";
        }
    }

    void showAvailability() const {
        cout << "\nSlot Availability - " << name << "\n";
        cout << "Two-Wheeler Free: " << freeSlots(VehicleType::TWO_WHEELER) << " / "
             << totalSlots(VehicleType::TWO_WHEELER) << "\n";
        cout << "Car         Free: " << freeSlots(VehicleType::CAR) << " / "
             << totalSlots(VehicleType::CAR) << "\n";
        cout << "Truck       Free: " << freeSlots(VehicleType::TRUCK) << " / "
             << totalSlots(VehicleType::TRUCK) << "\n";
    }

    void showRevenue() const {
        cout << fixed << setprecision(2)
             << "\nTotal revenue collected: Rs. " << revenue << "\n";
    }
};

/* ---------------------------------------------------------------- */
/* Helper functions for safe input                                  */
/* ---------------------------------------------------------------- */
int readInt(const string &prompt, int minV, int maxV) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x && x >= minV && x <= maxV) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return x;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input! Please try again.\n";
    }
}

string readLine(const string &prompt) {
    string s;
    do {
        cout << prompt;
        getline(cin, s);
    } while (s.empty());
    return s;
}

void showMenu() {
    cout << "\n========== SMART PARKING FEE CALCULATION SYSTEM ==========\n"
         << " 1. Vehicle Entry (Generate Ticket)\n"
         << " 2. Vehicle Exit (Calculate Fee and Pay)\n"
         << " 3. View Active Parking Records\n"
         << " 4. View Slot Availability\n"
         << " 5. View Total Revenue\n"
         << " 0. Exit\n"
         << "==========================================================\n";
}

/* ---------------------------------------------------------------- */
/* main                                                             */
/* ---------------------------------------------------------------- */
int main() {
    ParkingLot lot("City Smart Parking", 3, 3, 2);
    int choice;

    do {
        showMenu();
        choice = readInt("Enter your choice: ", 0, 5);

        switch (choice) {
        case 1: {
            string number = readLine("Vehicle number : ");
            string owner = readLine("Owner name     : ");
            int type = readInt("Type (1-Two-Wheeler, 2-Car, 3-Truck): ", 1, 3);

            shared_ptr<Vehicle> v;          // runtime polymorphism
            if (type == 1)      v = make_shared<TwoWheeler>(number, owner);
            else if (type == 2) v = make_shared<Car>(number, owner);
            else                v = make_shared<Truck>(number, owner);
            lot.vehicleEntry(v);
            break;
        }
        case 2: {
            int id = readInt("Ticket ID (digits only, e.g. 1001): ", 1, 999999);
            int mins = readInt("Parked minutes (-1 = actual time): ", -1, 100000);
            int mode = readInt("Payment mode (1-Cash, 2-Card, 3-UPI): ", 1, 3);
            lot.vehicleExit(id, mins, mode);
            break;
        }
        case 3: lot.showActiveRecords(); break;
        case 4: lot.showAvailability(); break;
        case 5: lot.showRevenue(); break;
        case 0: cout << "\nThank you for using Smart Parking System!\n"; break;
        }
    } while (choice != 0);

    return 0;
}
