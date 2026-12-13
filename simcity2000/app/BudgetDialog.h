#pragma once
namespace sc2k::sim { class BudgetDraft; class SimulationState; }
bool CheckBudgetControls(const sc2k::sim::SimulationState&);
bool ShowBudget(sc2k::sim::BudgetDraft&,unsigned month,bool ordinances,const char* name,unsigned year);
