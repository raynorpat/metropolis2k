#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "DialogPlacement.h"
#include "NewspaperDialog.h"
#include "resource.h"
#include <algorithm>

namespace {
constexpr UINT_PTR expiry=0x8094;
constexpr UINT firstStory=4400;
constexpr COLORREF paper=RGB(211,211,211);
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
        CRect bounds;
        GetClientRect(bounds);
        CRect units(0,0,7,7);
        MapDialogRect(units);
        step_=units.Width();
        CRgn outline;
        outline.CreateRectRgn(0,0,0,0);
        for (int i=0;i<=4;++i) {
            CRgn sheet;
            sheet.CreateRectRgn(0,i*step_,bounds.right-(4-i)*step_,bounds.bottom-i*step_);
            outline.CombineRgn(&outline,&sheet,RGN_OR);
        }
        if (SetWindowRgn(HRGN(outline.GetSafeHandle()),FALSE)) outline.Detach();
        sc2k::ui::CenterGameDialog(*this);
        SetWindowText(story_.headline.c_str());
        GetDlgItem(IDC_STORY)->ModifyStyleEx(WS_EX_CLIENTEDGE,0,SWP_FRAMECHANGED);
        SetDlgItemText(IDC_STORY,story_.body.c_str());
        // Keep keyboard scrolling enabled without the dialog manager selecting all.
        GetDlgItem(IDC_STORY)->SetFocus();
        SendDlgItemMessage(IDC_STORY,EM_SETSEL,0,0);
        if (theApp.SmokeTest()) {
            GetParent()->SendMessage(WM_TIMER,expiry);
            AfxGetMainWnd()->SendMessage(WM_TIMER,1);
            CString text;
            GetDlgItemText(IDC_STORY,text);
            tested=!text.IsEmpty() && text==story_.body.c_str() &&
                SendDlgItemMessage(IDC_STORY,EM_GETSEL)==0 &&
                SendDlgItemMessage(IDC_STORY,EM_GETFIRSTVISIBLELINE)==0;
            EndDialog(IDCANCEL);
        }
        return FALSE;
    }
    afx_msg void OnPaint() {
        CPaintDC dc(this);
        CRect r;
        GetClientRect(r);
        for (int i=4;i>=0;--i) {
            CRect sheet(0,i*step_,r.right-(4-i)*step_,r.bottom-i*step_);
            dc.FillSolidRect(sheet,RGB(246,246,246));
            dc.Draw3dRect(sheet,RGB(0,0,0),RGB(0,0,0));
        }
        dc.SetBkMode(TRANSPARENT);
        dc.SelectObject(GetFont());
        CRect title(3,1,135,19);
        MapDialogRect(title);
        dc.DrawText(story_.headline.c_str(),title,DT_CENTER|DT_WORDBREAK|DT_END_ELLIPSIS|DT_NOPREFIX);
    }
    afx_msg HBRUSH OnCtlColor(CDC* dc,CWnd* child,UINT type) {
        if (child->GetDlgCtrlID()!=IDC_STORY) return CDialog::OnCtlColor(dc,child,type);
        dc->SetBkColor(RGB(246,246,246));
        return HBRUSH(page_.GetSafeHandle());
    }
    int step_=0;
    CBrush page_{RGB(246,246,246)};
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(ArticleDialog,CDialog)
    ON_WM_PAINT()
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

class PaperDialog final : public CDialog {
public:
    PaperDialog(const sc2k::ui::Newspaper& issue,unsigned year) : CDialog(187),issue_(issue),year_(year) {}
    bool tested=false;
private:
    const sc2k::ui::Newspaper& issue_;
    unsigned year_;
    CButton buttons_[7];
    CFont masthead_,headline_,body_;
    CBitmap photo_;
    bool reading_=false,armed_=false;
    void Arm() { armed_=SetTimer(expiry,60000,nullptr)!=0; }
    void Disarm() { if (armed_) KillTimer(expiry); armed_=false; }
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        sc2k::ui::CenterGameDialog(*this);
        auto* close=GetDlgItem(IDOK);
        close->ModifyStyle(BS_TYPEMASK,BS_PUSHBUTTON);
        close->SetWindowText("X");
        masthead_.CreatePointFont(155,"Times New Roman");
        headline_.CreatePointFont(185,"Times New Roman");
        body_.CreatePointFont(90,"Times New Roman");
        const auto path=theApp.DataDirectory()/(std::to_string(issue_.illustration)+".BMP");
        if (auto image=::LoadImageW(nullptr,path.c_str(),IMAGE_BITMAP,0,0,LR_LOADFROMFILE))
            photo_.Attach(image);
        // Six columns. The lead spans the page above its central photograph.
        const bool extras=issue_.stories.size()==7;
        const CRect slots[]={
            {5,24,353,47},{5,47,120,extras?190:253},{238,47,353,extras?190:253},
            {122,116,179,253},{180,116,236,253},{5,190,120,253},{238,190,353,253}
        };
        for (unsigned i=0;i<issue_.stories.size();++i) {
            CRect r=slots[i];
            MapDialogRect(&r);
            if (!buttons_[i].Create(issue_.stories[i].headline.c_str(),
                WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,r,this,firstStory+i)) {
                EndDialog(-1);
                return TRUE;
            }
        }
        Arm();
        if (theApp.SmokeTest()) {
            CRect bounds;
            GetWindowRect(bounds);
            const bool started=armed_ && bounds.TopLeft()==sc2k::ui::DialogOrigin(*this);
            buttons_[0].SendMessage(BM_CLICK);
            tested=tested && started && armed_ && !reading_;
            if (armed_) SendMessage(WM_TIMER,expiry);
            else EndDialog(IDCANCEL);
        }
        return TRUE;
    }
    afx_msg void OnLButtonDown(UINT flags,CPoint point) {
        CRect photo(122,47,236,115);
        MapDialogRect(photo);
        if (photo.PtInRect(point)) OnRead(firstStory);
        else CDialog::OnLButtonDown(flags,point);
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
        CRect banner(18,1,340,15),strip(5,14,353,24),photo(122,47,236,115);
        MapDialogRect(banner);
        MapDialogRect(strip);
        MapDialogRect(photo);
        auto* old=dc.SelectObject(&masthead_);
        const UINT line=DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS;
        dc.DrawText(title,banner,DT_CENTER|line);
        dc.SelectObject(&body_);
        static const char* months[]={"January","February","March","April","May","June",
            "July","August","September","October","November","December"};
        CString date,price;
        date.Format("%s%s %u",issue_.extra ? "EXTRA!  " : "",months[issue_.steps/25%12],year_);
        price.LoadString(377+(issue_.title%3)*5+
            (year_<1920 ? 0 : year_<1960 ? 1 : year_<2000 ? 2 : year_<2050 ? 3 : 4));
        dc.FillSolidRect(strip.left,strip.top,strip.Width(),1,RGB(50,50,50));
        dc.FillSolidRect(strip.left,strip.bottom-1,strip.Width(),1,RGB(50,50,50));
        dc.DrawText(date,strip,DT_LEFT|line);
        dc.DrawText(price,strip,DT_RIGHT|line);
        dc.SelectObject(old);
        CDC source;
        BITMAP bitmap{};
        if (photo_.GetSafeHandle() && photo_.GetBitmap(&bitmap) && source.CreateCompatibleDC(&dc)) {
            auto* previous=source.SelectObject(&photo_);
            const int width=(std::min)(photo.Width(),int(photo.Height()*bitmap.bmWidth/bitmap.bmHeight));
            const int height=width*bitmap.bmHeight/bitmap.bmWidth;
            dc.SetStretchBltMode(HALFTONE);
            dc.StretchBlt(photo.CenterPoint().x-width/2,photo.top,width,height,
                          &source,0,0,bitmap.bmWidth,bitmap.bmHeight,SRCCOPY);
            source.SelectObject(previous);
        }
    }
    afx_msg void OnDrawItem(int id,LPDRAWITEMSTRUCT item)
    {
        const unsigned index=id-firstStory;
        if (index>=issue_.stories.size()) { CDialog::OnDrawItem(id,item); return; }
        const auto& story=issue_.stories[index];
        auto* dc=CDC::FromHandle(item->hDC);
        const int saved=dc->SaveDC();
        CRect box(item->rcItem);
        dc->FillSolidRect(box,(item->itemState&ODS_SELECTED) ? RGB(185,185,185) : paper);
        dc->SetBkMode(TRANSPARENT);
        dc->SelectObject(index ? &body_ : &headline_);
        CString title;
        if (index==5) title.LoadString(347+issue_.weather);
        if (index==6) title.LoadString(354+issue_.editorial);
        if (!title.IsEmpty()) title+="\n";
        title+=story.headline.c_str();
        const UINT flags=DT_CENTER|DT_NOPREFIX|DT_END_ELLIPSIS;
        if (!index) dc->DrawText(title,box,flags|DT_VCENTER|DT_SINGLELINE);
        else {
            CRect caption=box;
            caption.bottom=box.top+box.Height()/2;
            const int height=dc->DrawText(title,caption,flags|DT_WORDBREAK);
            const int columns=index<=2 || index>=5 ? 2 : 1;
            const int pitch=(std::max)(3,int(dc->GetTextExtent("M").cy/4));
            unsigned seed=story.entry+index;
            for (int col=0;col<columns;++col) {
                const int left=col*box.Width()/columns+2,width=box.Width()/columns-5;
                for (int y=(std::min)(height,caption.Height())+3;y+pitch<box.bottom;y+=pitch) {
                    seed=1664525u*seed+1013904223u;
                    const int trim=(seed>>28)==0 ? width/3 : (seed>>24)%7;
                    const int gray=55+int((seed>>16)%90);
                    dc->FillSolidRect(left,y,width-trim,pitch-1,RGB(gray,gray,gray));
                }
            }
        }
        if (item->itemState&ODS_FOCUS && (SendMessage(WM_QUERYUISTATE)&UISF_HIDEFOCUS)==0)
            dc->DrawFocusRect(box);
        dc->RestoreDC(saved);
    }
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(PaperDialog,CDialog)
    ON_WM_LBUTTONDOWN()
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

#endif // WIN32 && SIMCITY2K_WIN32_MFC
