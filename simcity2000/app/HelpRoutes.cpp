#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "MainFrame.h"
#include "DialogPlacement.h"
#include "SimcityApp.h"
#include <fstream>

namespace {
class VersionDialog final : public CDialog {
    CString text_;
    CStatic body_;
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        CRect content(8,8,254,111),ok(111,116,151,131);
        MapDialogRect(content);
        MapDialogRect(ok);
        GetDlgItem(IDOK)->MoveWindow(ok);
        body_.Create(text_,WS_CHILD|WS_VISIBLE|SS_CENTER|SS_NOPREFIX,content,this);
        body_.SetFont(GetFont());
        sc2k::ui::CenterGameDialog(*this);
        if (theApp.SmokeTest()) PostMessage(WM_COMMAND,IDOK);
        return TRUE;
    }
public:
    VersionDialog(CWnd* owner,const char* text):CDialog(219,owner),text_(text) {}
};

class AboutDialog final : public CDialog {
public:
    explicit AboutDialog(CMainFrame& owner):CDialog(100,&owner),owner_(owner) {}
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        const auto file=theApp.DataDirectory()/"ABOUT.BMP";
        image_.Attach(::LoadImageW(nullptr,file.c_str(),IMAGE_BITMAP,0,0,LR_LOADFROMFILE));
        sc2k::ui::CenterGameDialog(*this);
        theApp.CueMusic(sc2k::audio::MusicEvent::About);
        SetTimer(0x8097,50,nullptr);
        if (theApp.SmokeTest()) {
            owner_.SendMessage(WM_COMMAND,57664);
            PostMessage(WM_COMMAND,IDOK);
        }
        return TRUE;
    }
    bool Loaded() const { return image_.GetSafeHandle()!=nullptr; }
protected:
    afx_msg void OnTimer(UINT_PTR id) {
        // 00478401 waits for 101 idle ticks before replaying the About theme.
        if (id==0x8097 && !theApp.MusicPlaying() && ++idleTicks_>100) {
            idleTicks_=0;
            theApp.CueMusic(sc2k::audio::MusicEvent::About);
        }
        CDialog::OnTimer(id);
    }
    afx_msg void OnPaint() {
        CPaintDC dc(this);
        CRect area;
        GetClientRect(&area);
        CRect button;
        GetDlgItem(IDOK)->GetWindowRect(&button);
        ScreenToClient(&button);
        area.bottom=button.top;
        BITMAP bitmap{};
        CDC memory;
        if (!Loaded() || !image_.GetBitmap(&bitmap) || !memory.CreateCompatibleDC(&dc)) {
            dc.DrawText("SimCity 2000",area,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            return;
        }
        auto* prior=memory.SelectObject(&image_);
        dc.StretchBlt(0,0,area.Width(),area.Height(),&memory,0,0,bitmap.bmWidth,bitmap.bmHeight,SRCCOPY);
        memory.SelectObject(prior);
    }
    DECLARE_MESSAGE_MAP()
private:
    CMainFrame& owner_;
    CBitmap image_;
    unsigned idleTicks_=0;
};
BEGIN_MESSAGE_MAP(AboutDialog,CDialog)
    ON_WM_PAINT()
    ON_WM_TIMER()
END_MESSAGE_MAP()
}

void CMainFrame::OnHelpRoute(UINT id)
{
    // 00407AAE (Using Help) and 0040B5C0 (Ctrl+T) immediately return.
    if (helpBusy_ || id==57667 || id==32790) return;
    helpBusy_=true;
    struct Guard { bool& busy; ~Guard(){ busy=false; } } guard{helpBusy_};
    if (id==57664) {
        AboutDialog dialog(*this);
        const auto result=dialog.DoModal();
        if (result==-1 || (theApp.SmokeTest() && !dialog.Loaded())) return;
    } else if (id==32908) {
        std::ifstream file(theApp.DataDirectory()/"VERSION.INF");
        std::string text,line;
        while (text.size()<4096 && std::getline(file,line)) text+=line+"\r\n";
        if (text.empty()) return;
        if (VersionDialog(this,text.c_str()).DoModal()==-1) return;
    } else {
        const auto path=theApp.DataDirectory()/"SC2USA.HLP";
        if (theApp.SmokeTest()) {
            if (!std::ifstream(path,std::ios::binary)) return;
        } else if (!::WinHelpW(m_hWnd,path.c_str(),HELP_FINDER,0)) {
            MessageBox("Cannot open SC2USA.HLP. This help file requires a Windows Help viewer.",
                       "SimCity 2000 Help",MB_ICONINFORMATION);
        }
    }
    ++helpVisits;
}

void CMainFrame::ObserveDebugKey(UINT key)
{
    // 00408561 case 5 indexes the stored letters in order 0,8,7,...,1.
    constexpr char sequence[]="PRISCILLA";
    debugPrefix_=key==sequence[debugPrefix_]?debugPrefix_+1:unsigned(key=='P');
    if (sequence[debugPrefix_]) return;
    debugPrefix_=0;
    auto* bar=GetMenu();
    if (!bar || ::GetMenuState(bar->GetSafeHmenu(),32909,MF_BYCOMMAND)!=UINT(-1)) return;
    CMenu source;
    if (!source.LoadMenu(223)) return;
    auto* popup=source.GetSubMenu(0);
    if (!popup) return;
    const auto handle=popup->GetSafeHmenu();
    if (!source.RemoveMenu(0,MF_BYPOSITION)) return;
    if (!bar->InsertMenu(bar->GetMenuItemCount()-1,MF_BYPOSITION|MF_POPUP,
                         reinterpret_cast<UINT_PTR>(handle),"Debug"))
        ::DestroyMenu(handle);
    else DrawMenuBar();
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
