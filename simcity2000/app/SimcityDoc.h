#pragma once

#include <afxwin.h>
#include "sim/CityModel.h"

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

protected:
    DECLARE_MESSAGE_MAP()
private:
    sc2k::sim::CityModel city_;
    bool ready_ = false;
};
