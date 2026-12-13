#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityDoc.h"
#include "InformationWindow.h"
#include "MainFrame.h"
#include "SimcityApp.h"
#include "data/CityFile.h"
#include "render/PaletteCycle.h"
#include "resource.h"
#include "sim/SpriteMetrics.h"
#include "tools/HeadlessNumericProfile.h"
#include "ui/BudgetHost.h"
#include "BudgetDialog.h"
#include "NewspaperDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CSimcityDoc, CDocument)

namespace {
void RefreshCityStatus()
{
    if (auto* frame = DYNAMIC_DOWNCAST(CMainFrame, theApp.m_pMainWnd))
        frame->RefreshStatus();
}
}

struct CSimcityDoc::LiveSimulation {
    sc2k::sim::SimulationSession session;
    sc2k::ui::BudgetHost host;
    sc2k::sim::Phase0CallbackDriver driver;
#ifdef SIMCITY2K_DEMO
    unsigned remaining=9000;
    bool demoPulse=false;
#endif
    std::unique_ptr<sc2k::sim::SimulationInputs> editorInputs;
    unsigned seed=0;
    bool editor=false, ended=false;
    bool stopped = false;
    bool advancing = false;
    explicit LiveSimulation(const sc2k::tools::HeadlessNumericProfile& profile)
        : host(profile.Environment(), 0), driver(session, host)
    {
        host.SetSoundSink([](int id) { theApp.PlayEffect(id); });
        // The silent year comparison uses the same fixed playback input as
        // HeadlessNumericProfile. Only interactive sessions query a device.
        if (!theApp.SmokeTest()) host.playing=[] { return theApp.MusicPlaying(); };
        host.budgetMusic=[](unsigned id) { theApp.CueMusic(sc2k::audio::MusicEvent::Budget,id); };
        host.bank=&theApp.newspapers;
        host.newspaper=[this](const sc2k::ui::Newspaper& issue) {
            const auto date=session.Calendar();
            ShowNewspaper(issue,date.year-date.steps/300+issue.steps/300);
        };
        host.minimized=[] { return theApp.m_pMainWnd && theApp.m_pMainWnd->IsIconic(); };
        host.show=[this](sc2k::sim::BudgetDraft& draft,unsigned month) {
            return ShowBudget(draft,month,false,session.City().name.c_str(),session.Calendar().year);
        };
    }
};
CSimcityDoc::CSimcityDoc() = default;
CSimcityDoc::~CSimcityDoc() = default;
const sc2k::sim::SimulationSession& CSimcityDoc::Session() const { return simulation_->session; }

BEGIN_MESSAGE_MAP(CSimcityDoc, CDocument)
    ON_COMMAND_RANGE(32909,32910,&CSimcityDoc::OnDebugAction)
    ON_COMMAND_RANGE(32922,32928,&CSimcityDoc::OnDebugAction)
    ON_COMMAND_RANGE(32931,32931,&CSimcityDoc::OnDebugAction)
    ON_COMMAND_RANGE(ID_SUBSCRIPTION, ID_PAPER_LAST, &CSimcityDoc::OnNewspaper)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SUBSCRIPTION, ID_PAPER_LAST, &CSimcityDoc::OnUpdateNewspaper)
    ON_COMMAND_RANGE(ID_AUTO_BUDGET, ID_AUTO_GOTO, &CSimcityDoc::OnCityOption)
    ON_UPDATE_COMMAND_UI_RANGE(ID_AUTO_BUDGET, ID_AUTO_GOTO, &CSimcityDoc::OnUpdateCityOption)
    ON_COMMAND_RANGE(ID_BUDGET, ID_ORDINANCES, &CSimcityDoc::OnBudget)
    ON_UPDATE_COMMAND_UI_RANGE(ID_BUDGET, ID_ORDINANCES, &CSimcityDoc::OnUpdateBudget)
    ON_COMMAND_RANGE(ID_SPEED_PAUSE, ID_SPEED_CHEETAH, &CSimcityDoc::OnSpeed)
    ON_COMMAND_RANGE(ID_SPEED_SWALLOW, ID_SPEED_SWALLOW, &CSimcityDoc::OnSpeed)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SPEED_PAUSE, ID_SPEED_CHEETAH, &CSimcityDoc::OnUpdateSpeed)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SPEED_SWALLOW, ID_SPEED_SWALLOW, &CSimcityDoc::OnUpdateSpeed)
END_MESSAGE_MAP()

BOOL CSimcityDoc::OnOpenDocument(LPCTSTR path)
{
    auto loaded = sc2k::data::CityFile::Load(std::filesystem::path(path));
    if (!loaded) {
        CString message;
        message.Format("Unable to load %s\n\n%s", path, loaded.error.Format().c_str());
        theApp.ReportFailure(message);
        return FALSE;
    }
    const bool scn=!_wcsicmp(std::filesystem::path(path).extension().c_str(),L".scn");
    if (!scn && !loaded.scenario.present) return StartCity(loaded.city,path);
#ifdef SIMCITY2K_DEMO
    AfxMessageBox(IDS_DEMO_SAVE);
    return FALSE;
#else
    const auto& data=loaded.scenario;
    const auto& bytes=data.conditions;
    auto word=[&](int n) { return std::uint16_t(bytes[n]*256+bytes[n+1]); };
    auto number=[&](int n) { return std::uint32_t(word(n))*65536u+word(n+2); };
    sc2k::sim::ScenarioProgression scenario;
    scenario.countdown=static_cast<std::uint16_t>(data.Months());
    if (!data.Playable()) {
        theApp.ReportFailure("Missing scenario conditions, invalid time limit or disaster location.");
        return FALSE;
    }
    auto& goals=scenario.goals;
    goals.minimumPopulation=number(10);
    goals.minimumBalance=std::int32_t(number(26));
    goals.minimumLandValue=number(30);
    for (int i=0;i<3;++i) {
        goals.minimumAccountAmounts[i]=std::int32_t(number(14+4*i));
        goals.maximumStatistics[i]=std::int32_t(number(34+4*i));
    }
    for (int i=0;i<2;++i) {
        goals.buildingIds[i]=bytes[46+i];
        goals.minimumBuildingCounts[i]=std::int16_t(word(48+2*i));
    }
    // Remove only scenario records from the simulation's accounting. Unknown
    // city records still prevent lossy saves, even after a scenario victory.
    loaded.city.chunkCount-=data.metadataChunks;
    if (!StartCity(loaded.city,path,&scenario)) return FALSE;
    scenarioSource_=path;
    if (!theApp.SmokeTest() && !data.description.empty()) AfxMessageBox(data.description.c_str());
    if (word(4)) {
        using sc2k::sim::Disaster;
        const auto type=Disaster(word(4));
        switch (type) {
        case Disaster::Fire: case Disaster::Flood: case Disaster::Riot:
        case Disaster::Earthquake: case Disaster::Tornado: case Disaster::Monster:
        case Disaster::Hurricane: case Disaster::AirCrash:
            simulation_->session.RequestDisaster(type,{bytes[6],bytes[7]});
            break;
        default:
            if (!theApp.SmokeTest()) AfxMessageBox("The starting disaster is unavailable for this scenario.");
        }
    }
    return TRUE;
#endif
}

BOOL CSimcityDoc::StartCity(const sc2k::sim::CityModel& city,LPCTSTR path,
                            const sc2k::sim::ScenarioProgression* scenario)
{
    std::string error;
    std::vector<sc2k::sim::MarkerSpriteMetrics> metrics;
    if (!sc2k::sim::BuildSpriteMetrics(theApp.special, theApp.large, theApp.smallmed, metrics, error)) {
        theApp.ReportFailure(error.c_str());
        return FALSE;
    }
    // Use the declared demo replay inputs until desktop startup state is recovered.
    auto profile = std::make_unique<sc2k::tools::HeadlessNumericProfile>(
        sc2k::sim::RandomState{1,1,1}, std::move(metrics), std::uint8_t{0});
    auto next = std::make_unique<LiveSimulation>(*profile);
    auto inputs=profile->Inputs();
    if (scenario) {
        inputs.phase22->terminal.scenarioActive=1;
        inputs.phase22->scenario=*scenario;
    }
    if (!next->session.Load(city, inputs, error)) {
        CString message;
        message.Format("Unable to load %s\n\n%s", path, error.c_str());
        theApp.ReportFailure(message);
        return FALSE;
    }
    cityLabel_ = city.name.empty()
        ? CString(std::filesystem::path(path).stem().c_str()) : CString(city.name.c_str());
    for (auto& window:information_) window.reset();
    next->editor=!scenario && next->session.State().controls.mode==0;
    if (next->editor) {
        next->editorInputs=std::make_unique<sc2k::sim::SimulationInputs>(std::move(inputs));
        next->session.SetSpeed(sc2k::sim::Speed::Pause);
        next->seed=theApp.SmokeTest()?42u:GetTickCount();
    }
    simulation_ = std::move(next);
    mapPalette_ = theApp.palette;
    turns_ = 0;
    underground_ = false;
    theApp.CueMusic(Session().State().controls.mode==2 ? sc2k::audio::MusicEvent::Disaster :
                                                    sc2k::audio::MusicEvent::Resume);
    SetModifiedFlag(FALSE);
    return TRUE;
}

bool CSimcityDoc::EditingMap() const { return Ready() && simulation_->editor; }

bool CSimcityDoc::PublishMap(const sc2k::sim::CityModel& map)
{
    std::string error;
    if (!simulation_->session.Load(map,*simulation_->editorInputs,error)) {
        theApp.ReportFailure(error.c_str());
        return false;
    }
    simulation_->session.SetSpeed(sc2k::sim::Speed::Pause);
    MarkChanged();
    UpdateAllViews(nullptr,MapChanged);
    return true;
}

bool CSimcityDoc::MakeMap(const sc2k::sim::Landscape& settings)
{
    if (!EditingMap()) return false;
    CWaitCursor wait;
    auto map=sc2k::sim::GenerateMap(settings,++simulation_->seed);
    if (!map) return false;
    map->name=City().name;
    return PublishMap(*map);
}

bool CSimcityDoc::Paint(sc2k::sim::MapBrush brush,int x,int y,int target)
{
    if (!EditingMap()) return false;
    auto map=std::make_unique<sc2k::sim::CityModel>(City());
    return sc2k::sim::PaintMap(*map,brush,x,y,target,++simulation_->seed) && PublishMap(*map);
}

void CSimcityDoc::DeleteContents()
{
    for (auto& window:information_) window.reset();
#ifndef SIMCITY2K_DEMO
    scenarioSource_.Empty();
#endif
    simulation_.reset();
    mapPalette_ = {};
    cityLabel_.Empty();
    CDocument::DeleteContents();
    // Closing the last hidden MDI child need not activate another window.
    RefreshCityStatus();
}

void CSimcityDoc::ToggleUnderground()
{
    if (!Ready() || EditingMap()) return;
    underground_ = !underground_;
    UpdateAllViews(nullptr, UndergroundChanged);
}

void CSimcityDoc::Rotate(bool clockwise)
{
    if (!Ready()) return;
    turns_ = (turns_ + (clockwise ? 3 : 1)) & 3;
    UpdateAllViews(nullptr, RotationChanged);
    RefreshInformation();
}

sc2k::sim::EditResult CSimcityDoc::CommitEdit(sc2k::sim::EditRequest request)
{
    using namespace sc2k::sim;
    if (!Ready() || EditingMap()) return {EditStatus::NotLoaded};
    if (simulation_->advancing) return {EditStatus::Busy};
    if (simulation_->stopped) return {EditStatus::Stopped};
    const auto prior = Session().State().availability.masks;
    const auto result = simulation_->session.CommitEdit(request);
    if (result.removalSound) theApp.PlayEffect(result.removalSound);
    if (request.tool==EditTool::Trees || request.tool==EditTool::Water) {
        if (result.status==EditStatus::InsufficientFunds) theApp.PlayEffect(501);
        if (result.status==EditStatus::Committed) theApp.PlayEffect(request.tool==EditTool::Trees ? 503 : 511);
    }
    if (result.status == EditStatus::Committed) {
        MarkChanged();
        TileHint tile;
        tile.x = request.x;
        tile.y = request.y;
        if (request.tool==EditTool::Trees) UpdateAllViews(nullptr,TreeChanged,&tile);
        else UpdateAllViews(nullptr,MapChanged);
        if (prior!=Session().State().availability.masks) UpdateAllViews(nullptr,ToolsChanged);
        RefreshInformation();
        RefreshCityStatus();
    }
    return result;
}

sc2k::sim::EditResult CSimcityDoc::CommitDrag(const Drag& drag)
{
    using namespace sc2k::sim;
    if (!Ready() || EditingMap()) return {EditStatus::NotLoaded};
    if (simulation_->advancing) return {EditStatus::Busy};
    if (simulation_->stopped) return {EditStatus::Stopped};
    const auto* zone=std::get_if<ZoneDrag>(&drag);
    const auto* site=std::get_if<FacilitySite>(&drag);
    auto& session=simulation_->session;
    const auto prior=session.State().availability.masks;
    const auto result=zone ? session.CommitZone(*zone) :
                      site ? session.CommitFacility(*site) :
                             session.CommitTransport(std::get<TransportDrag>(drag));
    const bool dezone=zone && !zone->zone;
    if (!dezone && (result.status==EditStatus::Blocked || result.status==EditStatus::InsufficientFunds ||
                    result.status==EditStatus::Unchanged)) theApp.PlayEffect(501);
    if (result.status==EditStatus::Committed) {
        MarkChanged();
        // 00432A85, after the placement result is known.
        if (site) {
            using K=FacilityKind;
            if (site->kind>=K::SmallPark && site->kind<=K::Marina)
                theApp.CueMusic(sc2k::audio::MusicEvent::Recreation);
            switch (site->kind) {
            case K::Bus: theApp.PlayEffect(521); break;
            case K::RailDepot: theApp.PlayEffect(524); theApp.PlayEffect(500); break;
            case K::Police: case K::Hospital: theApp.PlayEffect(506); break;
            case K::Fire: theApp.PlayEffect(509); break;
            case K::Prison: theApp.PlayEffect(522); break;
            case K::Zoo: theApp.PlayEffect(527); break;
            case K::School: case K::College: case K::Library: case K::Museum:
                theApp.PlayEffect(523); break;
            case K::Mayor: case K::CityHall: case K::Statue: case K::Dome:
            case K::Plymouth: case K::Forest: case K::Darco: case K::Launch:
            case K::SmallPark: case K::BigPark: case K::Stadium: case K::Marina:
                theApp.PlayEffect(513); break;
            default: theApp.PlayEffect(500); break;
            }
        } else if (zone) {
            if (!dezone) theApp.PlayEffect(zone->zone>=8 ? 500 : 503);
        } else {
            theApp.PlayEffect(std::get<TransportDrag>(drag).tool==TransportTool::PowerLine ? 514 : 500);
        }
        UpdateAllViews(nullptr,MapChanged);
        if (prior!=session.State().availability.masks) UpdateAllViews(nullptr,ToolsChanged);
        RefreshInformation();
        RefreshCityStatus();
    }
    return result;
}

bool CSimcityDoc::SetLabel(int x,int y,unsigned tag,const CString& name,int team)
{
    if (!Ready() || EditingMap() || simulation_->advancing || simulation_->stopped ||
        !simulation_->session.CommitLabel(x,y,tag,name.GetString(),team)) return false;
    MarkChanged();
    UpdateAllViews(nullptr,MapChanged);
    return true;
}

bool CSimcityDoc::CanRunCityCommands() const
{
    return Ready() && !EditingMap() && !simulation_->stopped && !simulation_->advancing;
}

void CSimcityDoc::DisasterCommand(UINT id,sc2k::sim::EventSelectionRuntime centre)
{
    if (!CanRunCityCommands()) return;
    using sc2k::sim::Disaster;
    auto& session=simulation_->session;
    if (id==32782) { session.ToggleDisasters(); MarkChanged(); return; }
    constexpr Disaster commands[]={Disaster::Fire,Disaster::Flood,Disaster::AirCrash,
        Disaster::Tornado,Disaster::Earthquake,Disaster::Monster};
    if (id>=32776 && id<=32781) session.RequestDisaster(commands[id-32776],centre);
    if (id==32919) session.RequestDisaster(Disaster::Hurricane,centre);
    if (id==32920) session.RequestDisaster(Disaster::Riot,centre);
    if (session.State().events.pending) MarkChanged();
}

void CSimcityDoc::Dispatch(unsigned service,int x,int y)
{
    if (!CanRunCityCommands() || service>=3) return;
    using sc2k::sim::DispatchStatus;
    const auto status=simulation_->session.Dispatch(service,x,y);
    if (status==DispatchStatus::Placed) {
        MarkChanged();
        constexpr int sounds[]={506,509,525};
        theApp.PlayEffect(sounds[service]);
        UpdateAllViews(nullptr,MapChanged);
    }
    if (status==DispatchStatus::InvalidTarget || status==DispatchStatus::RepeatedWarning)
        theApp.PlayEffect(501);
    if (status==DispatchStatus::Unavailable) AfxMessageBox(120+2*service);
    if (status==DispatchStatus::InvalidTarget) AfxMessageBox(121+2*service);
}

bool CSimcityDoc::DemoEnded() const { return Ready() && simulation_->ended; }
#ifdef SIMCITY2K_DEMO
unsigned CSimcityDoc::DemoRemaining() const { return Ready() ? simulation_->remaining : 0; }
#endif

void CSimcityDoc::Heartbeat()
{
    if (!Ready() || simulation_->stopped) return;
#ifdef SIMCITY2K_DEMO
    // 00407ADC counts wall-clock beats even at Pause. Dispatch from idle
    // so a nested modal loop cannot modify an in-flight simulation tick.
    auto& live=*simulation_;
    if (!live.editor && !live.demoPulse && !live.advancing && live.remaining) {
        --live.remaining;
        live.demoPulse=live.remaining<=1500 && live.remaining%100==0;
        if (live.remaining%5==0 && !theApp.SmokeTest()) UpdateDateTitle();
    }
#endif
    simulation_->session.Heartbeat();
    sc2k::render::CyclePalette(mapPalette_, Session().HeartbeatTicks() == 0);
    UpdateAllViews(nullptr, PaletteChanged);
}

bool CSimcityDoc::AdvanceSimulation()
{
    using namespace sc2k::sim;
    if (!CanRunCityCommands()) return false;
    auto& live = *simulation_;
    live.advancing = true;
    struct Guard { bool& flag; ~Guard() { flag = false; } } guard{live.advancing};
    std::string error;
#ifdef SIMCITY2K_DEMO
    if (live.demoPulse) {
        live.demoPulse=false;
        if (!live.remaining) {
            live.stopped=live.ended=true;
            AfxMessageBox(82);
            return true;
        }
        if (live.remaining==1500) {
            AfxMessageBox(81);
            if (Session().State().settings.newspaperExtra) live.session.ToggleOption(CityOption::Extra);
        }
        if (!live.session.QueueDemoEvent(error)) {
            live.stopped=true;
            theApp.ReportFailure(error.c_str());
            return false;
        }
    }
#endif
    using Step=SimulationSession::EmergencyStep;
    const auto advanceEmergency=[&](bool afterTick) {
        const auto pending=live.session.State().events.pending;
        const auto step=live.session.AdvanceEmergency(GetTickCount(),afterTick,error);
        // Both earthquakes and meltdowns run Quake. A short incident can clear
        // its runtime in the first scan, so use the consumed event instead.
        const auto& events=live.session.State().events;
        if ((step==Step::Advanced || step==Step::Finished) && (pending==6 || pending==9) &&
            !events.pending && events.last==pending) UpdateAllViews(nullptr,QuakeStarted);
        return step;
    };
    if (Session().State().controls.mode==2) {
        const auto step=advanceEmergency(false);
        if (step==Step::Failed) {
            live.stopped=true;
            theApp.ReportFailure(error.c_str());
            return false;
        }
        if (step==Step::Idle) return false;
        MarkChanged();
        for (int id:live.session.Disasters().sounds) theApp.PlayEffect(id);
        if (step==Step::Finished) {
            theApp.CueMusic(sc2k::audio::MusicEvent::Resume);
            UpdateAllViews(nullptr,ToolsChanged);
        }
        UpdateAllViews(nullptr,MapChanged);
        RefreshInformation();
        RefreshCityStatus();
        return false;
    }
    for (;;) {
        const auto previousMasks = Session().State().availability.masks;
        const auto& phase=live.session.Phase22State();
        const auto months=phase && phase->terminal.scenarioActive ? phase->scenario.countdown : 0;
        const auto result = live.driver.Advance();
        if (!result) return false;
        if (result->completed) {
            MarkChanged();
            // 004763A6 consumes the pending word after the simulation call.
            // The numeric runner retains its selection-only contract.
            const auto step=advanceEmergency(true);
            if (step==Step::Failed) break;
            const bool launched=step!=Step::Idle;
            if (launched) theApp.CueMusic(sc2k::audio::MusicEvent::Disaster);
            if (launched) for (int id:live.session.Disasters().sounds) theApp.PlayEffect(id);
            const auto& current=live.session.Phase22State();
            if (result->calendarChanged || result->phase22Effects.terminal.count ||
                (months && current && current->scenario.countdown!=months)) UpdateDateTitle();
            RefreshInformation();
            RefreshCityStatus();
            if (launched || previousMasks != Session().State().availability.masks)
                UpdateAllViews(nullptr, ToolsChanged);
            if (launched || result->mapChanged) UpdateAllViews(nullptr, MapChanged);
            else if (result->statisticsChanged) UpdateAllViews(nullptr, StatisticsChanged);
            if (!live.host.ConsumeCommitted(*result, error)) break;
            const auto& tail=result->phase22Effects.terminal;
            for (unsigned i=0;i<tail.count;++i) {
                const auto& effects=tail.invocations[i].effects;
                for (unsigned j=0;j<effects.count;++j)
                    if (effects.events[j].kind==TerminalEffectKind::Dialog)
                        theApp.ShowCityResult(effects.events[j].resource,effects.events[j].messageResource);
            }
            if (result->status==AdvanceStatus::Stopped) live.stopped=live.ended=true;
            return true;
        }
        if (result->status == AdvanceStatus::NeedsCallback) {
            if (live.driver.DispatchPending(error) == Phase0DispatchStatus::Handled) continue;
            break;
        }
        if (result->status == AdvanceStatus::NeedsDecision && result->decision &&
            result->decision->kind == DecisionKind::SpecialAreaOffer) {
            const int answer = AfxMessageBox(240, MB_YESNO | MB_ICONQUESTION);
            if ((answer == IDYES || answer == IDNO) &&
                live.session.ResolveDecision(result->decision->id, answer, error)) continue;
            break;
        }
        if (result->status == AdvanceStatus::NotDue || result->status == AdvanceStatus::Paused ||
            result->status == AdvanceStatus::ClockLimit || result->status == AdvanceStatus::Busy) return false;
        error = result->error;
        break;
    }
    live.stopped = true;
    AfxMessageBox(error.empty() ? "Simulation could not continue." : error.c_str(), MB_ICONERROR);
    return false;
}

void CSimcityDoc::UpdateDateTitle()
{
    if (!Ready()) return;
    CString title;
    const auto date = sc2k::ui::StatusSnapshot::Read(&Session()).Date();
    title.Format("%s - %s", cityLabel_.GetString(), date.c_str());
#ifndef SIMCITY2K_DEMO
    const auto& phase=Session().Phase22State();
    if (phase && phase->terminal.scenarioActive) {
        CString remaining;
        const unsigned months=phase->scenario.countdown;
        remaining.Format("  [Scenario - %u month%s left]",months,months==1?"":"s");
        title+=remaining;
    }
#endif
    if (simulation_->editor) title+="  [Map Editor - choose Done to start]";
#ifdef SIMCITY2K_DEMO
    else if (!theApp.SmokeTest()) {
        CString timer;
        timer.Format("  [%02u:%02u]",DemoRemaining()/300,DemoRemaining()/5%60);
        title+=timer;
    }
#endif
    SetTitle(title);
}

void CSimcityDoc::SetIndustryTax(int index,int rate,bool all)
{
    if (!CanRunCityCommands()) return;
    sc2k::sim::BudgetDraft draft(Session().State());
    if (draft.SetIndustryTax(index,rate,all) && simulation_->session.CommitBudget(draft)) {
        MarkChanged();
        RefreshInformation();
    }
}

void CSimcityDoc::OnCityOption(UINT id)
{
    using sc2k::sim::CityOption;
    if (Ready() && !simulation_->stopped && !simulation_->advancing &&
        simulation_->session.ToggleOption(id==ID_AUTO_BUDGET ? CityOption::AutoBudget : CityOption::AutoGoto))
        MarkChanged();
}

void CSimcityDoc::OnUpdateCityOption(CCmdUI* ui)
{
    const bool active=Ready() && Session().State().controls.mode;
    ui->Enable(active && !simulation_->stopped && !simulation_->advancing);
    ui->SetCheck(active && (ui->m_nID==ID_AUTO_BUDGET ? Session().State().settings.automaticBudget :
        Session().State().settings.autoGoto));
}

void CSimcityDoc::OnUpdateNewspaper(CCmdUI* ui)
{
    if (!Ready() || EditingMap()) { ui->Enable(FALSE); ui->SetCheck(FALSE); return; }
    const auto& state=Session().State();
    const auto id=ui->m_nID;
    ui->Enable(!simulation_->stopped && !simulation_->advancing &&
        (id!=ID_SUBSCRIPTION || state.controls.mode) &&
        (id<ID_PAPER_FIRST || id-ID_PAPER_FIRST<sc2k::sim::PublicationCount(state)));
    ui->SetCheck(id==ID_SUBSCRIPTION ? state.settings.newspaperSubscription!=0 :
        id==ID_EXTRA_EDITION ? state.settings.newspaperExtra!=0 :
        state.settings.newspaperSelection==id-ID_PAPER_FIRST);
}

void CSimcityDoc::OnNewspaper(UINT id)
{
    using sc2k::sim::CityOption;
    if (!CanRunCityCommands()) return;
    auto& live=*simulation_;
    if (id<ID_PAPER_FIRST) {
        if (live.session.ToggleOption(id==ID_SUBSCRIPTION ? CityOption::Subscription : CityOption::Extra)) MarkChanged();
        return;
    }
    const unsigned index=id-ID_PAPER_FIRST;
    if (!live.session.SelectPublication(index)) return;
    MarkChanged();
    live.advancing=true;
    struct Guard { bool& flag; ~Guard(){flag=false;} } guard{live.advancing};
    ShowNewspaper(theApp.newspapers.Issue(Session().State(),Session().City().name,
        Session().Calendar().steps,index),Session().Calendar().year);
}

void CSimcityDoc::OnUpdateBudget(CCmdUI* ui)
{
    ui->Enable(CanRunCityCommands());
}

void CSimcityDoc::OnBudget(UINT id)
{
    if (!CanRunCityCommands()) return;
    auto& live=*simulation_;
    live.advancing=true;
    struct Guard { bool& flag; ~Guard(){flag=false;} } guard{live.advancing};
    sc2k::sim::BudgetDraft draft(Session().State());
    if (id==ID_BUDGET && !theApp.m_pMainWnd->IsIconic())
        theApp.CueMusic(sc2k::audio::MusicEvent::Budget,live.session.SelectBudgetMusic());
    if (!ShowBudget(draft,Session().Calendar().month,id==ID_ORDINANCES,City().name.c_str(),Session().Calendar().year)) return;
    if (!live.session.CommitBudget(draft)) {
        theApp.ReportFailure("Unable to apply budget changes.");
        return;
    }
    MarkChanged();
    UpdateAllViews(nullptr,ToolsChanged);
    RefreshInformation();
    RefreshCityStatus();
}

void CSimcityDoc::OnDebugAction(UINT id)
{
    using sc2k::sim::DebugAction;
    if (!CanRunCityCommands()) return;
    const auto action=id==32909?DebugAction::Funds:id==32910?DebugAction::Gifts:
        id==32931?DebugAction::Graphs:static_cast<DebugAction>(unsigned(DebugAction::Riots)+id-32922);
    if (!simulation_->session.ApplyDebugAction(action)) return;
    MarkChanged();
    UpdateAllViews(nullptr,ToolsChanged);
    RefreshInformation();
    RefreshCityStatus();
}

void CSimcityDoc::OnSpeed(UINT command)
{
    if (!Ready() || simulation_->stopped) return;
    const auto speed = command == ID_SPEED_SWALLOW ? sc2k::sim::Speed::Swallow
        : static_cast<sc2k::sim::Speed>(command - ID_SPEED_PAUSE + 1);
    if (simulation_->editor && speed!=sc2k::sim::Speed::Pause) {
        if (!FinishMap()) return;
    }
    if (Session().CurrentSpeed()!=speed) MarkChanged();
    simulation_->session.SetSpeed(speed);
    RefreshCityStatus();
}

void CSimcityDoc::OnUpdateSpeed(CCmdUI* command)
{
    const bool enabled = Ready() && !simulation_->stopped;
    command->Enable(enabled);
    const auto speed = enabled ? Session().CurrentSpeed() : sc2k::sim::Speed::Pause;
    const UINT selected = speed == sc2k::sim::Speed::Swallow
        ? ID_SPEED_SWALLOW : ID_SPEED_PAUSE + static_cast<UINT>(speed) - 1;
    command->SetRadio(enabled && command->m_nID == selected);
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
