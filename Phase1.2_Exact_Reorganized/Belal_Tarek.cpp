#include "Project.h"

// ===== Original implementation from ITUnit.cpp =====
ITUnit::~ITUnit() {
    Ticket* t;
    while (Waiting_UR.dequeue(t)) delete t;
    while (Waiting_SR.dequeue(t)) delete t;
    while (Waiting_NR.dequeue(t)) delete t;
    Technician* tech;
    while (Free_ST.dequeue(tech)) delete tech;
    while (Free_GT.dequeue(tech)) delete tech;
}

void ITUnit::addTicket(Ticket* t) {
    if (t == nullptr) return;
    if (t->type == T_UR) Waiting_UR.enqueue(t);
    else if (t->type == T_SR) Waiting_SR.enqueue(t);
    else Waiting_NR.enqueue(t);
}

bool ITUnit::takeUR(Ticket*& t) { return Waiting_UR.dequeue(t); }
bool ITUnit::takeSR(Ticket*& t) { return Waiting_SR.dequeue(t); }
bool ITUnit::takeNR(Ticket*& t) { return Waiting_NR.dequeue(t); }
bool ITUnit::cancelRandomNR(Ticket*& t) { return Waiting_NR.removeRandom(t); }

int ITUnit::getWaitingCount() const {
    return Waiting_UR.getCount() + Waiting_SR.getCount() + Waiting_NR.getCount();
}

void ITUnit::addFreeTech(Technician* tech) {
    if (tech == nullptr) return;
    if (tech->getType() == TECH_ST) Free_ST.enqueue(tech);
    else Free_GT.enqueue(tech);
}

bool ITUnit::takeFreeST(Technician*& tech) { return Free_ST.dequeue(tech); }
bool ITUnit::takeFreeGT(Technician*& tech) { return Free_GT.dequeue(tech); }

