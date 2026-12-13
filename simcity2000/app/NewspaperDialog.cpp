#include "SimcityApp.h"
#include "NewspaperDialog.h"
#include "resource.h"

namespace {
constexpr UINT_PTR expiry=0x8094;
constexpr UINT firstStory=4400;
constexpr COLORREF paper=RGB(249,246,232);
using sc2k::ui::Story;

class ArticleDialog final : public CDialog {
public:
    ArticleDialog(const Story& story,CWnd* parent) : CDialog(IDD_ARTICLE,parent),story_(story) {}
    bool tested=false;
private:
    const Story& story_;
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        SetWindowText(story_.headline.c_str());
        SetDlgItemText(IDC_STORY,story_.body.c_str());
        if (theApp.SmokeTest()) {
            GetParent()->SendMessage(WM_TIMER,expiry);
            AfxGetMainWnd()->SendMessage(WM_TIMER,1);
            CString text;
            GetDlgItemText(IDC_STORY,text);
            tested=!text.IsEmpty() && text==story_.body.c_str();
            EndDialog(IDCANCEL);
        }
        return TRUE;
    }
};

class PaperDialog final : public CDialog {
public:
    PaperDialog(const sc2k::ui::Newspaper& issue,unsigned year) : CDialog(187),issue_(issue),year_(year) {}
    bool tested=false;
private:
    const sc2k::ui::Newspaper& issue_;
    unsigned year_;
    CButton buttons_[7];
    CFont masthead_,headline_,body_;
    bool reading_=false,armed_=false;
    void Arm() { armed_=SetTimer(expiry,60000,nullptr)!=0; }
    void Disarm() { if (armed_) KillTimer(expiry); armed_=false; }
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        CenterWindow();
        auto* close=GetDlgItem(IDOK);
        close->ModifyStyle(BS_TYPEMASK,BS_PUSHBUTTON);
        close->SetWindowText("X");
        masthead_.CreatePointFont(240,"Times New Roman");
        LOGFONT font{};
        body_.CreatePointFont(100,"Times New Roman");
        body_.GetLogFont(&font);
        font.lfWeight=FW_BOLD;
        font.lfHeight=font.lfHeight*13/10;
        headline_.CreateFontIndirect(&font);
        const int rows=issue_.stories.size()==7 ? 3 : 2;
        for (int i=0;i<=rows*2;++i) {
            CRect r(6,41,352,93);
            if (i) {
                const int col=(i-1)%2,row=(i-1)/2;
                r.SetRect(6+col*174,94+row*159/rows,178+col*174,93+(row+1)*159/rows);
            }
            MapDialogRect(&r);
            if (!buttons_[i].Create(issue_.stories[i].headline.c_str(),
                WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,r,this,firstStory+i)) {
                EndDialog(-1);
                return TRUE;
            }
        }
        Arm();
        if (theApp.SmokeTest()) {
            const bool started=armed_;
            buttons_[0].SendMessage(BM_CLICK);
            tested=tested && started && armed_ && !reading_;
            if (armed_) SendMessage(WM_TIMER,expiry);
            else EndDialog(IDCANCEL);
        }
        return TRUE;
    }
    afx_msg void OnRead(UINT id)
    {
        const unsigned index=id-firstStory;
        if (reading_ || index>=issue_.stories.size()) return;
        reading_=true;
        Disarm();
        ArticleDialog article(issue_.stories[index],this);
        const auto result=article.DoModal();
        tested=result==IDCANCEL && article.tested && !armed_;
        reading_=false;
        if (GetSafeHwnd()) Arm();
    }
    afx_msg void OnTimer(UINT_PTR id)
    {
        if (id==expiry && armed_ && !reading_) EndDialog(IDOK);
        else if (id!=expiry) CDialog::OnTimer(id);
    }
    afx_msg void OnDestroy()
    {
        Disarm();
        CDialog::OnDestroy();
    }
    afx_msg void OnPaint()
    {
        CPaintDC dc(this);
        CRect page;
        GetClientRect(page);
        dc.FillSolidRect(page,paper);
        dc.SetBkMode(TRANSPARENT);
        CString title;
        title.LoadString(360+issue_.title);
        title=CString(issue_.city.c_str())+" "+title;
        CRect banner(18,1,340,28);
        MapDialogRect(&banner);
        auto* old=dc.SelectObject(&masthead_);
        dc.DrawText(title,banner,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        dc.SelectObject(&body_);
        static const char* months[]={"January","February","March","April","May","June",
            "July","August","September","October","November","December"};
        CString date;
        date.Format("%s%s %u     |     Select a headline to read the full story",
            issue_.extra ? "EXTRA!     " : "",months[issue_.steps/25%12],year_);
        CRect strip(6,28,352,40);
        MapDialogRect(&strip);
        dc.FillSolidRect(strip.left,strip.top,strip.Width(),2,RGB(30,30,30));
        dc.FillSolidRect(strip.left,strip.bottom-1,strip.Width(),1,RGB(30,30,30));
        dc.DrawText(date,strip,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        dc.SelectObject(old);
    }
    afx_msg void OnDrawItem(int id,LPDRAWITEMSTRUCT item)
    {
        const unsigned index=id-firstStory;
        if (index>=issue_.stories.size()) { CDialog::OnDrawItem(id,item); return; }
        const auto& story=issue_.stories[index];
        auto* dc=CDC::FromHandle(item->hDC);
        const int saved=dc->SaveDC();
        CRect box(item->rcItem);
        dc->FillSolidRect(box,(item->itemState&ODS_SELECTED) ? RGB(222,218,201) : paper);
        dc->Draw3dRect(box,RGB(145,140,126),RGB(145,140,126));
        if (item->itemState&ODS_FOCUS) dc->DrawFocusRect(box);
        box.DeflateRect(7,4);
        dc->SetBkMode(TRANSPARENT);
        dc->SelectObject(&headline_);
        CString title;
        if (index==5) title.LoadString(347+issue_.weather);
        if (index==6) title.LoadString(354+issue_.editorial);
        if (!title.IsEmpty()) title+="  |  ";
        title+=story.headline.c_str();
        const UINT flags=DT_WORDBREAK|DT_NOPREFIX|DT_END_ELLIPSIS;
        const int height=dc->DrawText(title,box,flags);
        box.top+=height+3;
        dc->SelectObject(&body_);
        CString body(story.body.c_str());
        body.TrimLeft();
        if (box.Height()>0) dc->DrawText(body,box,flags);
        dc->RestoreDC(saved);
    }
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(PaperDialog,CDialog)
    ON_WM_PAINT()
    ON_WM_DRAWITEM()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_COMMAND_RANGE(firstStory,firstStory+6,&PaperDialog::OnRead)
END_MESSAGE_MAP()
}

void ShowNewspaper(const sc2k::ui::Newspaper& issue,unsigned year)
{
    if (issue.stories.empty()) { AfxMessageBox(366); return; }
    PaperDialog dialog(issue,year);
    const auto result=dialog.DoModal();
    if (result==-1) theApp.ReportFailure("Unable to open newspaper.");
    if (result==IDOK && dialog.tested) ++theApp.smokePapers;
}
