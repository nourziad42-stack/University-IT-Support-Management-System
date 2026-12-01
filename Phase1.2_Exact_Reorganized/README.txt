Phase 1.2 – reorganized source files

IMPORTANT: Existing implementation statements and UI code were retained from the supplied source. The original header contents are consolidated into Project.h. Only include directives/file boundaries were changed to support the new layout.

Ziad_Gamal.cpp: Original Organizer.cpp, Ticket.cpp and UI.cpp implementations.
Tony_Youssry.cpp: Tony-owned structures (LocationList, ProblemConfig, FinishedPriQueue) remain implemented inline exactly as in original Lists.h, now inside Project.h. This file is intentionally empty because those implementations were already inline.
Belal_Tarek.cpp: Original ITUnit.cpp implementation.
Ziad_Atef.cpp: Original Technician.cpp implementation.
Project.h: Consolidation of all original header contents.
main.cpp: Original main.cpp with the header include updated.

Compile all .cpp files together, e.g.: g++ -std=c++11 main.cpp Ziad_Gamal.cpp Tony_Youssry.cpp Belal_Tarek.cpp Ziad_Atef.cpp -o Phase1_2
