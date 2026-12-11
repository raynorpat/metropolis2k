#include "SimcityApp.h"
#include "SimcityDoc.h"
#include "MainFrame.h"
#include "resource.h"
#include <climits>
#include <cstdio>

namespace {
class ModalClockCheck : public CDialog
{
public:
    ModalClockCheck(CMainFrame* frame, CSimcityDoc* city) : frame_(frame), city_(city) {}
    bool unchanged = false;
protected:
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        PostMessage(WM_APP + 2); // handled by the real modal message loop
        return TRUE;
    }
    afx_msg LRESULT OnProbe(WPARAM, LPARAM)
    {
        before_ = city_->Clock().ElapsedSteps();
        for (int i = 0; i < 8; ++i) frame_->SendMessage(WM_TIMER, 1);
        // Return to the modal pump and allow it to become idle before a later
        // timer checks the date. A synchronous assertion would not test this.
        if (!SetTimer(2, 50, nullptr)) EndDialog(IDCANCEL);
        return 0;
    }
    afx_msg void OnTimer(UINT_PTR timer)
    {
        if (timer != 2) { CDialog::OnTimer(timer); return; }
        KillTimer(2);
        unchanged = city_->Clock().ElapsedSteps() == before_;
        EndDialog(IDOK);
    }
    DECLARE_MESSAGE_MAP()
private:
    CMainFrame* frame_;
    CSimcityDoc* city_;
    std::uint32_t before_ = 0;
};
BEGIN_MESSAGE_MAP(ModalClockCheck, CDialog)
    ON_MESSAGE(WM_APP + 2, &ModalClockCheck::OnProbe)
    ON_WM_TIMER()
END_MESSAGE_MAP()

class RemovalWaitClockCheck : public CWnd
{
public:
    RemovalWaitClockCheck(CSimcityApp& app,CMainFrame& frame,CSimcityDoc& city)
        :app_(app),frame_(frame),city_(city),before_(city.Clock().ElapsedSteps()){}
    ~RemovalWaitClockCheck(){if(GetSafeHwnd())DestroyWindow();}
    bool observed=true;
    unsigned callbacks=0;
protected:
    afx_msg void OnTimer(UINT_PTR timer)
    {
        ++callbacks;observed&=app_.RemovalInProgress();
        frame_.SendMessage(WM_TIMER,1);app_.OnIdle(1);
        observed&=city_.Clock().ElapsedSteps()==before_;
        if(timer==1){
            observed&=PostMessage(WM_TIMER,2)!=FALSE;
            for(unsigned attempt=0;attempt<32&&callbacks<2;++attempt)app_.WaitForRemovalAnimation(0);
            observed&=callbacks==2&&app_.RemovalInProgress();
        }
    }
    DECLARE_MESSAGE_MAP()
private:
    CSimcityApp& app_;CMainFrame& frame_;CSimcityDoc& city_;std::uint32_t before_;
};
BEGIN_MESSAGE_MAP(RemovalWaitClockCheck,CWnd)
    ON_WM_TIMER()
END_MESSAGE_MAP()
} // namespace

// Extend the existing bounded startup check through real MFC routing. No
// private clock mutation or alternate scheduling path is used by the check.
bool CSimcityApp::CheckLiveClock(CSimcityDoc* city)
{
    auto fail = [this](const char* message) { ReportFailure(message); return false; };
    auto* frame = static_cast<CMainFrame*>(m_pMainWnd);
    POSITION position = city->GetFirstViewPosition();
    auto* view = city->GetNextView(position);
    frame->MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    if (city->Clock().ElapsedSteps() == INT_MAX) {
        frame->SendMessage(WM_TIMER, 1);
        if (city->Clock().CurrentSpeed() != sc2k::sim::Speed::Swallow || OnIdle(1) ||
            city->Clock().ElapsedSteps() != INT_MAX)
            return fail("Clock check: saturated Swallow did not terminate idle work.");
        std::puts("SC2K clock limit OK: Swallow stops at INT_MAX");
        std::fflush(stdout);
        return true;
    }
    if (frame->ActiveCity() != city || city->Clock().ElapsedSteps() != 9610 ||
        city->Clock().Year() != 1982 || city->Clock().Month() != 0 ||
        city->Clock().CurrentSpeed() != sc2k::sim::Speed::Cheetah)
        return fail("Clock check: initial demo clock or active document is wrong.");

    const UINT commands[] = {ID_SPEED_PAUSE, ID_SPEED_TURTLE, ID_SPEED_LLAMA,
                            ID_SPEED_CHEETAH, ID_SPEED_SWALLOW};
    auto menuState = [&](UINT selected, bool enabled) {
        auto* menu = frame->GetMenu();
        for (int i = 0; menu && i < menu->GetMenuItemCount(); ++i) {
            HMENU popup = ::GetSubMenu(menu->GetSafeHmenu(), i);
            if (::GetMenuState(popup, ID_SPEED_PAUSE, MF_BYCOMMAND) == UINT(-1)) continue;
            frame->SendMessage(WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(popup), MAKELPARAM(i, FALSE));
            for (UINT command : commands) {
                const auto state = ::GetMenuState(popup, command, MF_BYCOMMAND);
                if (state == UINT(-1) || bool(state & (MF_DISABLED | MF_GRAYED)) == enabled ||
                    bool(state & MF_CHECKED) != (enabled && command == selected)) return false;
            }
            return true;
        }
        return false;
    };
    for (unsigned i = 0; i < 5; ++i) {
        frame->SendMessage(WM_COMMAND, commands[i]);
        if (city->Clock().CurrentSpeed() != static_cast<sc2k::sim::Speed>(i + 1) ||
            !menuState(commands[i], true))
            return fail("Clock check: speed command or checked menu state is wrong.");
    }
    frame->SendMessage(WM_COMMAND, ID_SPEED_CHEETAH);
    auto beat = [&] { frame->SendMessage(WM_TIMER, 1); OnIdle(1); };
    // Observe actual timer creation/delivery, not just a synthetic message.
    bool receivedTimer = false;
    const auto deadline = ::GetTickCount64() + 1500;
    while (::GetTickCount64() < deadline) {
        MSG message{};
        if (::PeekMessage(&message, frame->GetSafeHwnd(), WM_TIMER, WM_TIMER, PM_REMOVE)) {
            if (message.wParam != 1) continue;
            ::DispatchMessage(&message);
            receivedTimer = true;
            break;
        }
        ::MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_TIMER);
    }
    if (!receivedTimer) return fail("Clock check: no real simulation timer arrived.");
    if (!OnIdle(0) || city->Clock().ElapsedSteps() != 9610)
        return fail("Clock check: simulation ran before base MFC idle work finished.");
    OnIdle(1);
    if (city->Clock().ElapsedSteps() != 9611)
        return fail("Clock check: timer/idle routing did not advance exactly once.");
    frame->SendMessage(WM_COMMAND, ID_SPEED_PAUSE);
    for (int i = 0; i < 8; ++i) beat();
    if (city->Clock().ElapsedSteps() != 9611 || OnIdle(1))
        return fail("Clock check: pause advanced or kept requesting idle work.");
    frame->SendMessage(WM_COMMAND, ID_SPEED_CHEETAH);
    OnIdle(1);
    if (city->Clock().ElapsedSteps() != 9612)
        return fail("Clock check: resume lost coalesced pending work.");

    // Use the actual MFC modal loop with a resource-free, immediately completed
    // dialog. App idle processing must not run while its messages are handled.
    struct {
        DLGTEMPLATE dialog{};
        WORD menu = 0, windowClass = 0, title = 0;
    } modalTemplate;
    modalTemplate.dialog.style = WS_POPUP;
    ModalClockCheck modal(frame, city);
    if (!modal.InitModalIndirect(&modalTemplate.dialog, frame) ||
        modal.DoModal() != IDOK || !modal.unchanged)
        return fail("Clock check: the modal loop advanced or failed to run.");
    OnIdle(1);
    if (city->Clock().ElapsedSteps() != 9613 || OnIdle(1))
        return fail("Clock check: modal timer work did not coalesce to one step.");

    // Open a separate document through the template's normal creation path.
    // OpenDocumentFile would intentionally reuse the already-open same path.
    auto* other = DYNAMIC_DOWNCAST(CSimcityDoc, cityTemplate_->CreateNewDocument());
    const CString demoPath((dataDirectory_ / "DEMOCITY.SC2").c_str());
    if (!other || !other->OnOpenDocument(demoPath))
        return fail("Clock check: independent document could not load.");
    auto* otherFrame = static_cast<CMDIChildWnd*>(cityTemplate_->CreateNewFrame(other, nullptr));
    if (!otherFrame) return fail("Clock check: independent document frame could not load.");
    cityTemplate_->InitialUpdateFrame(otherFrame, other, FALSE);
    frame->MDIActivate(otherFrame);
    for (int i = 0; i < 3; ++i) beat();
    if (city->Clock().ElapsedSteps() != 9613 || other->Clock().ElapsedSteps() != 9613)
        return fail("Clock check: inactive or independent document stepped incorrectly.");
    frame->MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    if (OnIdle(1) || city->Clock().ElapsedSteps() != 9613)
        return fail("Clock check: inactive document accumulated catch-up work.");
    other->OnCloseDocument();

    frame->SendMessage(WM_COMMAND, ID_CITY_MAP);
    unsigned views = 0;
    position = city->GetFirstViewPosition();
    while (position) {
        if (city->GetNextView(position)->GetDocument() != city)
            return fail("Clock check: map view has a different document.");
        ++views;
    }
    if (views != 2 || frame->ActiveCity() != city || city->Clock().ElapsedSteps() != 9613)
        return fail("Clock check: new map view reset or duplicated the clock.");
    beat();
    if (city->Clock().ElapsedSteps() != 9614)
        return fail("Clock check: two views advanced more than one clock step.");
    for (int i = 0; i < 11; ++i) beat();
    if (city->Clock().Month() != 1 || city->Clock().Year() != 1982 ||
        city->GetTitle().Find("Feb 1982") < 0)
        return fail("Clock check: month transition did not update the document title.");
    position = city->GetFirstViewPosition();
    while (position) {
        CString title;
        auto* child = city->GetNextView(position)->GetParentFrame();
        // CDocument::UpdateFrameCounts intentionally skips hidden frames.
        // Exercise their normal title-refresh path explicitly in headless mode.
        child->OnUpdateFrameTitle(TRUE);
        child->GetWindowText(title);
        if (title.Find("Feb 1982") < 0)
            return fail("Clock check: a shared map frame has a stale date.");
    }
    frame->SendMessage(WM_COMMAND, ID_SPEED_SWALLOW);
    beat();
    const auto before = city->Clock().ElapsedSteps();
    if (!OnIdle(0) || city->Clock().ElapsedSteps() != before)
        return fail("Clock check: Swallow bypassed base MFC idle processing.");
    for (LONG count = 1; count <= 3; ++count)
        if (!OnIdle(count) || city->Clock().ElapsedSteps() != before + count)
            return fail("Clock check: increasing idle counts did not take one Swallow step each.");

    RemovalWaitClockCheck wait(*this,*frame,*city);
    if(!wait.CreateEx(0,AfxRegisterWndClass(0),"",0,0,0,0,0,HWND_MESSAGE,nullptr)||
        !wait.PostMessage(WM_TIMER,1))return fail("Removal wait check: unable to create timer probe.");
    const auto beforeWait=city->Clock().ElapsedSteps();
    for(unsigned attempt=0;attempt<32&&wait.callbacks<2;++attempt)WaitForRemovalAnimation(0);
    if(!wait.observed||wait.callbacks!=2||RemovalInProgress()||city->Clock().ElapsedSteps()!=beforeWait)
        return fail("Removal wait check: nested timer dispatch ran simulation idle or lost busy state.");
    if(!OnIdle(1)||city->Clock().ElapsedSteps()!=beforeWait+1)
        return fail("Removal wait check: simulation idle did not resume after the outer wait.");
    wait.DestroyWindow();
    std::puts("SC2K removal wait OK: real MFC filtering, nested timers, busy idle gate and resume");

    city->OnCloseDocument(); // deletes the document and both map frames
    if (frame->ActiveCity() || !menuState(0, false))
        return fail("Clock check: empty workspace retains an active city or speed command.");
    beat();
    if (OnIdle(1)) return fail("Clock check: empty workspace kept requesting idle work.");
    auto* reloaded = DYNAMIC_DOWNCAST(CSimcityDoc, cityTemplate_->OpenDocumentFile(demoPath, FALSE));
    if (!reloaded || !reloaded->Ready() || reloaded->Clock().ElapsedSteps() != 9610 ||
        reloaded->Clock().CurrentSpeed() != sc2k::sim::Speed::Cheetah)
        return fail("Clock check: reopening the city did not reset its clock.");
    std::puts("SC2K live clock OK: timer, commands, modal, documents, shared views, dates, close/reload");
    std::fflush(stdout);
    return true;
}
