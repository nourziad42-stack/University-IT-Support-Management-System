#include "Project.h"

// ===== Original implementation from Organizer.cpp =====
#include <fstream>
#include <cstdlib>
using namespace std;

Organizer::Organizer() {
    numST = numGT = 0;
    numNR = numSR = numUR = 0;
}

Organizer::~Organizer() {
    // lists that the Organizer owns; the IT unit cleans its own lists
    Ticket* t;
    while (All_Requests.dequeue(t)) delete t;
    while (Completed_Tickets.dequeue(t)) delete t;
    while (Cancelled_Tickets.dequeue(t)) delete t;
    Cancellation* c;
    while (All_Cancellations.dequeue(c)) delete c;
    Technician* tech;
    while (Busy_Technicians.dequeue(tech)) delete tech;
}

// ------------------------------------------------------------------
// File loading
// ------------------------------------------------------------------
bool Organizer::loadFile(const char* fileName) {
    ifstream in(fileName);
    if (!in.is_open()) return false;

    char word[64];

    // locations
    int L;
    in >> L;
    Locations_List.initArray(L);
    for (int i = 1; i <= L; i++) {
        in >> word;
        Locations_List.setName(i, word);
    }

    // problem configuration (PC = row number)
    int K;
    in >> K;
    for (int i = 1; i <= K; i++) {
        char category;
        int duration;
        in >> category >> duration;
        Problem_Config.enqueue(new ProblemInfo(i, category, duration));
    }

    // technicians: ST first (IDs 1..numST), then GT
    in >> numST >> numGT;
    for (int i = 1; i <= numST; i++)
        unit.addFreeTech(new Technician(i, TECH_ST));
    for (int i = 1; i <= numGT; i++)
        unit.addFreeTech(new Technician(numST + i, TECH_GT));

    // requests
    int R;
    in >> R;
    for (int i = 0; i < R; i++) {
        int qt, rid, lid, pc, pr = 0;
        in >> word >> qt >> rid >> lid >> pc;
        TicketType type = T_NR;
        if (word[0] == 'S') type = T_SR;
        else if (word[0] == 'U') { type = T_UR; in >> pr; }

        int duration;
        if (!Problem_Config.getDurationByPC(pc, duration) || !Locations_List.isValid(lid)) {
            cout << "Warning: request " << rid << " has an invalid LID / PC and is ignored." << endl;
            continue;
        }

        All_Requests.enqueue(new Ticket(type, rid, qt, lid, pc, pr, duration));
        Locations_List.updateLocStats(lid);
        if (type == T_NR) numNR++;
        else if (type == T_SR) numSR++;
        else numUR++;
    }

    // cancellation records
    int C;
    in >> C;
    for (int i = 0; i < C; i++) {
        int ct, rid;
        in >> ct >> rid;
        All_Cancellations.enqueue(new Cancellation(ct, rid));
    }

    return true;
}

// Phase 1: save ALL requests in their related waiting lists
void Organizer::moveRequestsToWaitingLists() {
    Ticket* t;
    while (All_Requests.dequeue(t))
        unit.addTicket(t);
}

// ------------------------------------------------------------------
// Phase 1 test simulation
// ------------------------------------------------------------------
void Organizer::finishTicket(Ticket* t, int timestep) {
    t->status = COMPLETED;
    t->FT = timestep;
    Completed_Tickets.enqueue(t);
}

void Organizer::simulateStep(int timestep) {
    int r = rand() % 100 + 1;
    Ticket* t = nullptr;
    Technician* tech = nullptr;

    if (r >= 10 && r < 20) {
        if (unit.takeUR(t)) { finishTicket(t, timestep); ui.printAction(timestep, r, "UR ticket moved to Finished list:", t->RID); }
        else ui.printAction(timestep, r, "no waiting UR ticket, nothing to do", -1);
    }
    else if (r >= 20 && r < 30) {
        if (unit.takeSR(t)) { finishTicket(t, timestep); ui.printAction(timestep, r, "SR ticket moved to Finished list:", t->RID); }
        else ui.printAction(timestep, r, "no waiting SR ticket, nothing to do", -1);
    }
    else if (r >= 30 && r < 45) {
        if (unit.takeNR(t)) { finishTicket(t, timestep); ui.printAction(timestep, r, "NR ticket moved to Finished list:", t->RID); }
        else ui.printAction(timestep, r, "no waiting NR ticket, nothing to do", -1);
    }
    else if (r >= 45 && r < 50) {
        if (unit.cancelRandomNR(t)) {
            t->status = CANCELLED;
            Cancelled_Tickets.enqueue(t);
            ui.printAction(timestep, r, "waiting NR ticket cancelled:", t->RID);
        }
        else ui.printAction(timestep, r, "no waiting NR ticket, nothing to do", -1);
    }
    else if (r >= 50 && r < 60) {
        if (unit.takeFreeST(tech)) { Busy_Technicians.enqueue(tech); ui.printAction(timestep, r, "ST technician moved Free -> Busy: ID", tech->getTID()); }
        else ui.printAction(timestep, r, "no free ST technician, nothing to do", -1);
    }
    else if (r >= 60 && r < 70) {
        if (unit.takeFreeGT(tech)) { Busy_Technicians.enqueue(tech); ui.printAction(timestep, r, "GT technician moved Free -> Busy: ID", tech->getTID()); }
        else ui.printAction(timestep, r, "no free GT technician, nothing to do", -1);
    }
    else if (r >= 70 && r < 85) {
        if (Busy_Technicians.dequeue(tech)) { unit.addFreeTech(tech); ui.printAction(timestep, r, "technician moved Busy -> Free: ID", tech->getTID()); }
        else ui.printAction(timestep, r, "no busy technician, nothing to do", -1);
    }
    else {
        ui.printAction(timestep, r, "no event", -1);
    }
}

void Organizer::run() {
    ui.readMode();

    char fileName[100];
    ui.readFileName(fileName, 100);

    if (!loadFile(fileName)) {
        ui.printMessage("Error: cannot open the input file.");
        return;
    }

    if (ui.isInteractive()) {
        ui.printLoaded(Locations_List.getCount(), Problem_Config.getCount(), numST, numGT,
                       numNR, numSR, numUR, All_Cancellations.getCount());
        cout << "Tickets per location:" << endl;
        Locations_List.printLocations();
    } else {
        ui.printMessage("Silent Mode");
    }
    ui.printMessage("Simulation Starts...");

    moveRequestsToWaitingLists();

    // end when ALL tickets are in the Finished or Cancelled lists
    int timestep = 1;
    while (unit.getWaitingCount() > 0) {
        simulateStep(timestep);
        ui.printTimestep(timestep, unit.getWaitingUR(), unit.getWaitingSR(),
                         unit.getWaitingNR(), Completed_Tickets, Cancelled_Tickets);
        timestep++;
    }

    cout << "Simulation ends at minute " << timestep - 1 << ": "
         << Completed_Tickets.getCount() << " finished, "
         << Cancelled_Tickets.getCount() << " cancelled." << endl;
}


// ===== Original implementation from Ticket.cpp =====
Ticket::Ticket(TicketType t, int rid, int qt, int lid, int pc, int pr, int s) {
    type = t;
    status = WAITING;
    RID = rid;
    QT = qt;
    LID = lid;
    PC = pc;
    PR = pr;
    S = s;
    AT = ST = FT = WT = 0;
}

ostream& operator<<(ostream& out, const Ticket& t) {
    out << t.RID;
    return out;
}

Cancellation::Cancellation(int ct, int rid) {
    CT = ct;
    RID = rid;
}

ostream& operator<<(ostream& out, const Cancellation& c) {
    out << c.RID;
    return out;
}


// ===== Original implementation from UI.cpp =====
#include <iostream>
using namespace std;

UI::UI() {
    interactive = false;
}

void UI::readMode() {
    int choice = 0;
    while (choice != 1 && choice != 2) {
        cout << "Choose the mode:  1 = Interactive   2 = Silent : ";
        if (!(cin >> choice)) {            // bad input / end of input
            cin.clear();
            cin.ignore(1000, '\n');
            choice = 0;
        }
    }
    interactive = (choice == 1);
}

void UI::readFileName(char* name, int size) {
    cout << "Input file name: ";
    cin >> name;
    name[size - 1] = '\0';
    cin.ignore(1000, '\n');   // remove the Enter typed after the name
}

void UI::printMessage(const char* msg) const {
    cout << msg << endl;
}

void UI::printLoaded(int locations, int problems, int st, int gt,
                     int nr, int sr, int ur, int cancellations) const {
    cout << "File loaded:" << endl;
    cout << "  Locations: " << locations << ", Problem codes: " << problems << endl;
    cout << "  Technicians: " << st + gt << " [ST: " << st << ", GT: " << gt << "]" << endl;
    cout << "  Requests: " << nr + sr + ur << " [NR: " << nr << ", SR: " << sr
         << ", UR: " << ur << "]" << endl;
    cout << "  Cancellation records: " << cancellations << endl;
}

void UI::printAction(int timestep, int randomNumber, const char* text, int id) const {
    if (!interactive) return;
    cout << "\nTimestep " << timestep << "  (random number = " << randomNumber << ")" << endl;
    cout << "  Action: " << text;
    if (id >= 0) cout << " " << id;
    cout << endl;
}

void UI::printTimestep(int timestep,
                       const URPriQueue& waitingUR,
                       const Queue<Ticket*>& waitingSR,
                       const NRQueue& waitingNR,
                       const FinishedPriQueue& finished,
                       const Queue<Ticket*>& cancelled) const {
    if (!interactive) return;

    cout << "------------ Current Timestep: " << timestep << " ------------" << endl;

    cout << waitingUR.getCount() << " waiting UR tickets: ";
    waitingUR.print();
    cout << endl;

    cout << waitingSR.getCount() << " waiting SR tickets: ";
    waitingSR.print();
    cout << endl;

    cout << waitingNR.getCount() << " waiting NR tickets: ";
    waitingNR.print();
    cout << endl;

    cout << finished.getCount() << " finished tickets: ";
    finished.print();
    cout << endl;

    cout << cancelled.getCount() << " cancelled tickets: ";
    cancelled.print();
    cout << endl;

    waitForEnter();
}

void UI::waitForEnter() const {
    cout << "Press Enter to advance to the next minute." << endl;
    cin.get();
}

