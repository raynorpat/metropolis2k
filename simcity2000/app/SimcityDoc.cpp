#include "SimcityDoc.h"
#include "SimcityApp.h"
#include "data/CityFile.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CSimcityDoc, CDocument)

BEGIN_MESSAGE_MAP(CSimcityDoc, CDocument)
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
    std::string error;
    const auto clock=sc2k::sim::SimulationClock::PrepareLoad(loaded.city,error);
    if (!clock) {
        CString message;
        message.Format("Unable to load %s\n\n%s", path, error.c_str());
        theApp.ReportFailure(message);
        return FALSE;
    }
    cityLabel_ = loaded.city.name.empty()
        ? CString(std::filesystem::path(path).stem().c_str()) : CString(loaded.city.name.c_str());
    city_ = std::move(loaded.city);
    clock_.CommitLoad(*clock);
    ready_ = true;
    SetModifiedFlag(FALSE);
    return TRUE;
}

void CSimcityDoc::DeleteContents()
{
    ready_ = false;
    city_ = {};
    clock_.Reset();
    cityLabel_.Empty();
    CDocument::DeleteContents();
}

void CSimcityDoc::Heartbeat()
{
    if (ready_) clock_.Heartbeat();
}

bool CSimcityDoc::AdvanceSimulation()
{
    const auto month = clock_.Month();
    if (!ready_ || !clock_.TryStep()) return false;
    // City passes will be dispatched here in subsequent M1 slices. Calendar
    // changes update captions without rerendering the unchanged tile model.
    if (clock_.Month() != month) UpdateDateTitle();
    return true;
}

void CSimcityDoc::UpdateDateTitle()
{
    if (!ready_) return;
    static const char* const months[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    CString title;
    title.Format("%s - %s %u", cityLabel_.GetString(), months[clock_.Month()], clock_.Year());
    SetTitle(title);
}

void CSimcityDoc::OnSpeed(UINT command)
{
    if (!ready_) return;
    const auto speed = command == ID_SPEED_SWALLOW ? sc2k::sim::Speed::Swallow
        : static_cast<sc2k::sim::Speed>(command - ID_SPEED_PAUSE + 1);
    clock_.SetSpeed(speed);
}

void CSimcityDoc::OnUpdateSpeed(CCmdUI* command)
{
    command->Enable(ready_);
    const UINT selected = clock_.CurrentSpeed() == sc2k::sim::Speed::Swallow
        ? ID_SPEED_SWALLOW : ID_SPEED_PAUSE + static_cast<UINT>(clock_.CurrentSpeed()) - 1;
    command->SetRadio(ready_ && command->m_nID == selected);
}
