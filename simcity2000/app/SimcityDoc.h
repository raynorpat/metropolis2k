#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include "data/Palette.h"
#include "sim/CityModel.h"
#include "sim/SimulationSession.h"
#include <variant>
#include "sim/NewCity.h"

class CInformationWindow;

// A validated city shared by all MDI views of this document.
class CSimcityDoc : public CDocument
{
    DECLARE_DYNCREATE(CSimcityDoc)

public:
    CSimcityDoc();
    ~CSimcityDoc() override;
    BOOL OnNewDocument() override;
    bool EditingMap() const;
    bool MakeMap(const sc2k::sim::Landscape& settings);
    bool Paint(sc2k::sim::MapBrush brush,int x,int y,int target=0);
    bool FinishMap();
    bool DemoEnded() const;
#ifdef SIMCITY2K_DEMO
    unsigned DemoRemaining() const;
#endif
    BOOL OnOpenDocument(LPCTSTR path) override;
#ifndef SIMCITY2K_DEMO
    BOOL CanCloseFrame(CFrameWnd* frame) override;
    BOOL DoFileSave() override;
    BOOL DoSave(LPCTSTR path, BOOL replace = TRUE) override;
    BOOL OnSaveDocument(LPCTSTR path) override;
    bool CanSaveCity() const;
#endif
    void DeleteContents() override;
    const sc2k::sim::CityModel& City() const { return Session().City(); }
    bool Ready() const { return simulation_ != nullptr; }
    const sc2k::sim::SimulationSession& Session() const;
    static constexpr LPARAM MapChanged = 1;
    static constexpr LPARAM RotationChanged = 2;
    static constexpr LPARAM UndergroundChanged = 3;
    static constexpr LPARAM StatisticsChanged = 4;
    static constexpr LPARAM PaletteChanged = 5;
    static constexpr LPARAM ToolsChanged = 6;
    static constexpr LPARAM TreeChanged = 7;
    static constexpr LPARAM QuakeStarted = 8;
    struct TileHint : CObject { int x, y; };
    sc2k::sim::EditResult CommitEdit(sc2k::sim::EditRequest request);
    using Drag=std::variant<sc2k::sim::ZoneDrag,sc2k::sim::TransportDrag,sc2k::sim::FacilitySite>;
    sc2k::sim::EditResult CommitDrag(const Drag& drag);
    const sc2k::data::PaletteResult& MapPalette() const { return mapPalette_; }
    bool Underground() const { return underground_; }
    bool SetLabel(int x,int y,unsigned tag,const CString& name,int team=-1);
    void ToggleUnderground();
    int Turns() const { return turns_; }
    void Rotate(bool clockwise);
    HWND InformationWindow(UINT id) const;
    void SetIndustryTax(int index,int rate,bool all);
    void ToggleInformation(UINT id);
    void ActivateInformation(bool active);
    void Heartbeat();
    bool CanRunCityCommands() const;
    void DisasterCommand(UINT id,sc2k::sim::EventSelectionRuntime centre);
    void Dispatch(unsigned service,int x,int y);
    bool AdvanceSimulation();
    void UpdateDateTitle();

protected:
    afx_msg void OnDebugAction(UINT);
    afx_msg void OnCityOption(UINT);
    afx_msg void OnUpdateCityOption(CCmdUI*);
    afx_msg void OnNewspaper(UINT);
    afx_msg void OnUpdateNewspaper(CCmdUI*);
    afx_msg void OnBudget(UINT);
    afx_msg void OnUpdateBudget(CCmdUI*);
    afx_msg void OnSpeed(UINT command);
    afx_msg void OnUpdateSpeed(CCmdUI* command);
    DECLARE_MESSAGE_MAP()
private:
    friend class CSimcityApp;
    BOOL StartCity(const sc2k::sim::CityModel& city,LPCTSTR path,
                   const sc2k::sim::ScenarioProgression* scenario=nullptr);
    bool PublishMap(const sc2k::sim::CityModel&);
    void RefreshInformation();
    void MarkChanged() {
#ifndef SIMCITY2K_DEMO
        SetModifiedFlag(TRUE);
#endif
    }
#ifndef SIMCITY2K_DEMO
    CString scenarioSource_;
    bool saving_ = false;
    BOOL WriteCity(LPCTSTR path, bool overwrite);
#endif
    std::array<std::unique_ptr<CInformationWindow>,5> information_;
    struct LiveSimulation;
    std::unique_ptr<LiveSimulation> simulation_;
    CString cityLabel_;
    sc2k::data::PaletteResult mapPalette_;
    int turns_ = 0;
    bool underground_ = false;
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
