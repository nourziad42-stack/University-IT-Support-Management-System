#include "Project.h"

// ===== Original implementation from Technician.cpp =====
Technician::Technician(int id, TechType t) {
    TID = id;
    type = t;
    currentTicket = nullptr;
    busyTime = 0;
}

int Technician::getFinishTime() const {
    if (currentTicket == nullptr) return 0;
    return currentTicket->FT;
}

void Technician::startTicket(Ticket* t, int now) {
    currentTicket = t;
    t->status = IN_SERVICE;
    t->AT = now;
    t->ST = now;
    t->FT = now + t->S;
    t->WT = t->ST - t->QT;
}

Ticket* Technician::finishTicket() {
    Ticket* t = currentTicket;
    if (t == nullptr) return nullptr;
    t->status = COMPLETED;
    busyTime += t->FT - t->ST;
    currentTicket = nullptr;
    return t;
}

Ticket* Technician::cancelTicket(int now) {
    Ticket* t = currentTicket;
    if (t == nullptr) return nullptr;
    t->status = CANCELLED;
    busyTime += now - t->ST;
    currentTicket = nullptr;
    return t;
}

ostream& operator<<(ostream& out, const Technician& t) {
    out << (t.type == TECH_ST ? "ST" : "GT") << t.TID;
    return out;
}

