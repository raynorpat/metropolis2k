#pragma once

#include <afxwin.h>
#include "sim/CityModel.h"
#include "sim/SimulationClock.h"

// A validated city shared by all MDI views of this document.
class CSimcityDoc : public CDocument
{
    DECLARE_DYNCREATE(CSimcityDoc)

public:
    CSimcityDoc() = default;
    ~CSimcityDoc() override = default;
    BOOL OnOpenDocument(LPCTSTR path) override;
    void DeleteContents() override;
    const sc2k::sim::CityModel& City() const { return city_; }
    bool Ready() const { return ready_; }
    const sc2k::sim::SimulationClock& Clock() const { return clock_; }
    void Heartbeat();
    bool AdvanceSimulation();
    void UpdateDateTitle();

protected:
    afx_msg void OnSpeed(UINT command);
    afx_msg void OnUpdateSpeed(CCmdUI* command);
    DECLARE_MESSAGE_MAP()
private:
    sc2k::sim::CityModel city_;
    sc2k::sim::HeartbeatRuntime heartbeat_;
    sc2k::sim::SimulationClock clock_{heartbeat_};
    CString cityLabel_;
    bool ready_ = false;
};
