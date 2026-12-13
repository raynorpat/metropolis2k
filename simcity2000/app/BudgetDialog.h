#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

namespace sc2k::sim { class BudgetDraft; class SimulationState; }
bool CheckBudgetControls(const sc2k::sim::SimulationState&);
bool ShowBudget(sc2k::sim::BudgetDraft&,unsigned month,bool ordinances,const char* name,unsigned year);

#endif // WIN32 && SIMCITY2K_WIN32_MFC
