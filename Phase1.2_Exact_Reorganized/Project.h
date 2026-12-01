#ifndef PROJECT_H
#define PROJECT_H

#include <iostream>
#include <cstdlib>
#include <cstring>
using namespace std;

// ===== Original content: Ticket.h =====
using namespace std;

/*
RID -> Request ID            QT -> Request (arrival) time      PR -> Priority
NR/SR/UR -> Normal / Specialist / Urgent request
AT -> Assignment time        ST -> Service start time          FT -> Service finish time
S  -> Service duration       WT -> Waiting time                CT -> Cancellation time
LID -> Location ID           PC -> Problem code
*/

enum TicketType { T_NR, T_SR, T_UR };
enum TicketStatus { WAITING, IN_SERVICE, COMPLETED, CANCELLED };

class Ticket {
public:
    TicketType type;
    TicketStatus status;
    int RID;
    int QT;     // original request time (never changed)
    int LID;    // original location      (never changed)
    int PC;     // original problem code  (never changed)
    int PR;     // priority (UR only, 0 otherwise)
    int S;      // service duration from the problem configuration
    int AT, ST, FT, WT;

    Ticket(TicketType t, int rid, int qt, int lid, int pc, int pr, int s);

    friend ostream& operator<<(ostream& out, const Ticket& t);
};

class Cancellation {
public:
    int CT;
    int RID;

    Cancellation(int ct, int rid);

    friend ostream& operator<<(ostream& out, const Cancellation& c);
};


// ===== Original content: Technician.h =====
using namespace std;

enum TechType { TECH_ST, TECH_GT };   // Specialist / General technician

class Technician {
private:
    int TID;
    TechType type;
    Ticket* currentTicket;   // the ticket being handled (not owned)
    int busyTime;

public:
    Technician(int id, TechType t);

    int getTID() const { return TID; }
    TechType getType() const { return type; }
    Ticket* getCurrentTicket() const { return currentTicket; }
    int getBusyTime() const { return busyTime; }
    bool isAvailable() const { return currentTicket == nullptr; }
    int getFinishTime() const;   // FT of the current ticket (0 if free)

    // assign: link the ticket, AT = ST = now, FT = now + S
    void startTicket(Ticket* t, int now);
    // complete: ticket Completed, busy time += FT - ST, technician released
    Ticket* finishTicket();
    // cancel: ticket Cancelled, busy time += now - ST, technician released
    Ticket* cancelTicket(int now);

    friend ostream& operator<<(ostream& out, const Technician& t);
};


// ===== Original content: Queue.h =====
using namespace std;

// A node of the linked list
template <typename T>
class Node {
public:
    T data;
    Node<T>* next;

    Node(const T& d) {
        data = d;
        next = nullptr;
    }
};

// ---------------------------------------------------------------
// Queue : normal linked FIFO queue.
// We always use T = pointer (Ticket*, Technician*, ...) so objects
// are never copied: they are only moved from one list to another.
// The priority queues of the project are classes derived from it
// (see Lists.h); they only change the way enqueue() works.
// ---------------------------------------------------------------
template <typename T>
class Queue {
protected:
    Node<T>* front;
    Node<T>* rear;
    int count;

    // insert a new node after the node 'prev'
    // (prev == nullptr means: insert at the beginning of the list)
    void insertAfter(Node<T>* prev, const T& value) {
        Node<T>* n = new Node<T>(value);
        if (prev == nullptr) {
            n->next = front;
            front = n;
        } else {
            n->next = prev->next;
            prev->next = n;
        }
        if (n->next == nullptr)
            rear = n;
        count++;
    }

    // remove the node 'cur' (its previous node is 'prev') from the list
    void removeNode(Node<T>* prev, Node<T>* cur) {
        if (prev == nullptr)
            front = cur->next;
        else
            prev->next = cur->next;
        if (cur == rear)
            rear = prev;
        delete cur;
        count--;
    }

public:
    Queue() {
        front = nullptr;
        rear = nullptr;
        count = 0;
    }

    ~Queue() { clear(); }

    // remove all the nodes (the objects pointed to are not deleted)   O(n)
    void clear() {
        T temp;
        while (dequeue(temp));
    }

    bool isEmpty() const { return count == 0; }
    int getCount() const { return count; }

    // add at the end                                  O(1)
    void enqueue(const T& value) {
        insertAfter(rear, value);
    }

    // remove the first element                        O(1)
    bool dequeue(T& value) {
        if (front == nullptr)
            return false;
        value = front->data;
        removeNode(nullptr, front);
        return true;
    }

    // read the first element without removing it     O(1)
    bool peek(T& value) const {
        if (front == nullptr)
            return false;
        value = front->data;
        return true;
    }

    // print all elements:  a, b, c                    O(n)
    void print() const {
        Node<T>* cur = front;
        while (cur != nullptr) {
            cout << *(cur->data);
            if (cur->next != nullptr)
                cout << ", ";
            cur = cur->next;
        }
    }
};


// ===== Original content: Lists.h =====
// All the lists of the project that are derived from Queue,
// plus the Locations list (array).

using namespace std;

// ---------------------------------------------------------------
// NRQueue (Waiting_NR) : derived from Queue<Ticket*>
// extra functions: cancelByID, removeRandom
// ---------------------------------------------------------------
class NRQueue : public Queue<Ticket*> {
public:
    // remove the NR ticket with this RID from the middle of the queue
    // (the order of the other tickets does not change)          O(n)
    bool cancelByID(int rid, Ticket*& t) {
        Node<Ticket*>* prev = nullptr;
        Node<Ticket*>* cur = front;
        while (cur != nullptr) {
            if (cur->data->RID == rid) {
                t = cur->data;
                removeNode(prev, cur);
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    // remove a random NR ticket (used in the Phase 1 simulation)   O(n)
    bool removeRandom(Ticket*& t) {
        if (count == 0)
            return false;
        int index = rand() % count;
        Node<Ticket*>* prev = nullptr;
        Node<Ticket*>* cur = front;
        for (int i = 0; i < index; i++) {
            prev = cur;
            cur = cur->next;
        }
        t = cur->data;
        removeNode(prev, cur);
        return true;
    }
};

// ---------------------------------------------------------------
// URPriQueue (Waiting_UR) : priority queue derived from Queue<Ticket*>
// order: higher PR first, then smaller QT, then smaller RID
// enqueue: O(n)      dequeue, peek: O(1)
// ---------------------------------------------------------------
class URPriQueue : public Queue<Ticket*> {
private:
    // true if a must be served before b
    bool comesBefore(Ticket* a, Ticket* b) {
        if (a->PR != b->PR) return a->PR > b->PR;
        if (a->QT != b->QT) return a->QT < b->QT;
        return a->RID < b->RID;
    }

public:
    void enqueue(Ticket* t) {
        Node<Ticket*>* prev = nullptr;
        Node<Ticket*>* cur = front;
        while (cur != nullptr && !comesBefore(t, cur->data)) {
            prev = cur;
            cur = cur->next;
        }
        insertAfter(prev, t);
    }
};

// ---------------------------------------------------------------
// FinishedPriQueue (Completed_Tickets) : priority queue derived from Queue<Ticket*>
// order: smaller FT first, then smaller RID
// ---------------------------------------------------------------
class FinishedPriQueue : public Queue<Ticket*> {
private:
    bool comesBefore(Ticket* a, Ticket* b) {
        if (a->FT != b->FT) return a->FT < b->FT;
        return a->RID < b->RID;
    }

public:
    void enqueue(Ticket* t) {
        Node<Ticket*>* prev = nullptr;
        Node<Ticket*>* cur = front;
        while (cur != nullptr && !comesBefore(t, cur->data)) {
            prev = cur;
            cur = cur->next;
        }
        insertAfter(prev, t);
    }
};

// ---------------------------------------------------------------
// FreeTechPriQueue (Free_ST and Free_GT) : priority queue derived from
// Queue<Technician*>.  order: smaller TID first
// ---------------------------------------------------------------
class FreeTechPriQueue : public Queue<Technician*> {
public:
    void enqueue(Technician* tech) {
        Node<Technician*>* prev = nullptr;
        Node<Technician*>* cur = front;
        while (cur != nullptr && tech->getTID() > cur->data->getTID()) {
            prev = cur;
            cur = cur->next;
        }
        insertAfter(prev, tech);
    }
};

// ---------------------------------------------------------------
// BusyPriQueue (Busy_Technicians) : priority queue derived from
// Queue<Technician*>.  order: smaller finish time first, then smaller TID
// extra function: cancelInServiceNR
// ---------------------------------------------------------------
class BusyPriQueue : public Queue<Technician*> {
private:
    bool comesBefore(Technician* a, Technician* b) {
        if (a->getFinishTime() != b->getFinishTime())
            return a->getFinishTime() < b->getFinishTime();
        return a->getTID() < b->getTID();
    }

public:
    void enqueue(Technician* tech) {
        Node<Technician*>* prev = nullptr;
        Node<Technician*>* cur = front;
        while (cur != nullptr && !comesBefore(tech, cur->data)) {
            prev = cur;
            cur = cur->next;
        }
        insertAfter(prev, tech);
    }

    // find the technician that is serving the NR ticket 'rid' and
    // remove him from the middle of the queue                     O(n)
    bool cancelInServiceNR(int rid, Technician*& tech) {
        Node<Technician*>* prev = nullptr;
        Node<Technician*>* cur = front;
        while (cur != nullptr) {
            Ticket* t = cur->data->getCurrentTicket();
            if (t != nullptr && t->RID == rid && t->type == T_NR) {
                tech = cur->data;
                removeNode(prev, cur);
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }
};

// ---------------------------------------------------------------
// ProblemConfig : derived from Queue<ProblemInfo*>  (K rows)
// extra function: getDurationByPC
// ---------------------------------------------------------------
class ProblemInfo {
public:
    int PC;          // row number, starts at 1
    char category;   // 'B' or 'H'
    int duration;

    ProblemInfo(int pc, char c, int d) {
        PC = pc;
        category = c;
        duration = d;
    }
};

class ProblemConfig : public Queue<ProblemInfo*> {
public:
    ~ProblemConfig() {
        ProblemInfo* p;
        while (dequeue(p))
            delete p;
    }

    // find the row of the problem code                              O(K)
    bool getDurationByPC(int pc, int& duration) const {
        Node<ProblemInfo*>* cur = front;
        while (cur != nullptr) {
            if (cur->data->PC == pc) {
                duration = cur->data->duration;
                return true;
            }
            cur = cur->next;
        }
        return false;
    }
};

// ---------------------------------------------------------------
// LocationList : the Locations list, an array indexed by LID (1..L)
// ---------------------------------------------------------------
class Location {
public:
    char name[32];
    int ticketCount;

    Location() {
        name[0] = '\0';
        ticketCount = 0;
    }
};

class LocationList {
private:
    Location* arr;
    int L;

public:
    LocationList() {
        arr = nullptr;
        L = 0;
    }

    ~LocationList() { delete[] arr; }

    void initArray(int numLocations) {
        L = numLocations;
        arr = new Location[L + 1];     // index 0 is not used
    }

    int getCount() const { return L; }

    bool isValid(int lid) const { return lid >= 1 && lid <= L; }

    // direct access by LID                                          O(1)
    Location* getLocation(int lid) {
        if (!isValid(lid)) return nullptr;
        return &arr[lid];
    }

    void setName(int lid, const char* name) {
        if (isValid(lid)) {
            strncpy(arr[lid].name, name, 31);
            arr[lid].name[31] = '\0';
        }
    }

    // one more ticket was reported at this location            O(1)
    void updateLocStats(int lid) {
        if (isValid(lid))
            arr[lid].ticketCount++;
    }

    void printLocations() const {
        for (int i = 1; i <= L; i++)
            cout << "  " << i << ": " << arr[i].name
                 << " (tickets: " << arr[i].ticketCount << ")" << endl;
    }
};


// ===== Original content: ITUnit.h =====

// The centralized IT unit: waiting tickets (UR, SR, NR) and free technicians.
class ITUnit {
private:
    URPriQueue Waiting_UR;           // priority queue (PR, QT, RID)
    Queue<Ticket*> Waiting_SR;    // FCFS queue
    NRQueue Waiting_NR;           // FCFS queue + cancel from the middle
    FreeTechPriQueue Free_ST;        // smallest TID first
    FreeTechPriQueue Free_GT;        // smallest TID first

public:
    ~ITUnit();   // deletes the tickets / technicians still in its lists

    // waiting tickets
    void addTicket(Ticket* t);           // goes to the list of its type
    bool takeUR(Ticket*& t);
    bool takeSR(Ticket*& t);
    bool takeNR(Ticket*& t);
    bool cancelRandomNR(Ticket*& t);
    int getWaitingCount() const;

    // free technicians
    void addFreeTech(Technician* tech);  // goes to the list of its type
    bool takeFreeST(Technician*& tech);
    bool takeFreeGT(Technician*& tech);

    // read-only access for the UI
    const URPriQueue& getWaitingUR() const { return Waiting_UR; }
    const Queue<Ticket*>& getWaitingSR() const { return Waiting_SR; }
    const NRQueue& getWaitingNR() const { return Waiting_NR; }
};


// ===== Original content: UI.h =====

// All console input / output of the program. (It never touches the files.)
class UI {
private:
    bool interactive;

public:
    UI();

    void readMode();                          // Interactive or Silent
    void readFileName(char* name, int size);  // input file name
    bool isInteractive() const { return interactive; }

    void printMessage(const char* msg) const;
    void printLoaded(int locations, int problems, int st, int gt,
                     int nr, int sr, int ur, int cancellations) const;

    // what the random step did at this minute (Interactive mode only)
    void printAction(int timestep, int randomNumber, const char* text, int id) const;

    // state of the lists at the end of the minute (Interactive mode only)
    void printTimestep(int timestep,
                       const URPriQueue& waitingUR,
                       const Queue<Ticket*>& waitingSR,
                       const NRQueue& waitingNR,
                       const FinishedPriQueue& finished,
                       const Queue<Ticket*>& cancelled) const;

    void waitForEnter() const;
};


// ===== Original content: Organizer.h =====

// The maestro class: owns the lists that are outside the IT unit,
// loads the input file and runs the (Phase 1) test simulation.
class Organizer {
private:
    UI ui;
    ITUnit unit;

    Queue<Ticket*> All_Requests;              // loaded requests (sorted by QT)
    Queue<Cancellation*> All_Cancellations;   // loaded cancellation records (sorted by CT)
    LocationList Locations_List;              // array, LID = 1..L
    ProblemConfig Problem_Config;             // K rows
    BusyPriQueue Busy_Technicians;               // priority queue by FT
    FinishedPriQueue Completed_Tickets;          // priority queue by (FT, RID)
    Queue<Ticket*> Cancelled_Tickets;         // chronological order

    int numST, numGT;
    int numNR, numSR, numUR;

    bool loadFile(const char* fileName);
    void moveRequestsToWaitingLists();
    void simulateStep(int timestep);          // the random-number test of Phase 1
    void finishTicket(Ticket* t, int timestep);

public:
    Organizer();
    ~Organizer();

    void run();
};


#endif // PROJECT_H
