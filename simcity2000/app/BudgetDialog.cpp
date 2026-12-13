#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include "DialogPlacement.h"
#include "BudgetDialog.h"
#include "SimcityApp.h"
#include "resource.h"
#include "sim/Budget.h"
#include "sim/OriginalTables.h"
#include <algorithm>
#include <vector>
#include "sim/MonthlyLedger.h"

namespace {
using sc2k::sim::BudgetDraft;
class Ordinances final : public CDialog {
    BudgetDraft& draft_;
    unsigned month_;
    // Template 119 uses different orders for checkboxes and amount fields.
    // Tables 004CEAB8, 004CEA48, 004CEA98.
    static constexpr int boxes[]={148,151,149,150,156,157,158,159,164,165,166,167,
                                  172,173,174,175,180,181,182,183};
    static constexpr int amounts[]={152,176,160,184,168};
    static constexpr int totals[]={192,193,194,195,197};

    unsigned Refresh()
    {
        const auto& s=draft_.State();
        unsigned mask=0;
        long long total=0;
        for (int group=0;group<5;++group) {
            long long sum=0;
            for (int j=0;j<4;++j) {
                const int i=group*4+j;
                int cost=0;
                if (IsDlgButtonChecked(boxes[i])) {
                    mask|=1u<<i;
                    cost=OrdinanceAmount(s,i);
                }
                sum+=cost;
                SetDlgItemInt(amounts[group]+j,cost/75,TRUE);
            }
            SetDlgItemInt(totals[group],int(sum/75),TRUE);
            total+=sum;
        }
        const auto accrued=s.accounts[3].accrual;
        SetDlgItemInt(201,accrued/900,TRUE);
        SetDlgItemInt(202,int((s.settlementLatch ? 12*total : accrued+(11-int(month_))*total)/900),TRUE);
        return mask;
    }
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        sc2k::ui::CenterGameDialog(*this);
        for (int i=0;i<20;++i) CheckDlgButton(boxes[i],(draft_.State().settings.policies>>i)&1);
        for (int id=148;id<=202;++id) {
            auto* control=GetDlgItem(id);
            if (control && (control->GetStyle()&ES_READONLY)==0) {
                char name[16]{};
                ::GetClassName(control->m_hWnd,name,16);
                if (!lstrcmpi(name,"Edit")) control->SendMessage(EM_SETREADONLY,TRUE);
            }
        }
        Refresh();
        return TRUE;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override
    {
        if (HIWORD(w)==BN_CLICKED)
            for (auto id:boxes) if (LOWORD(w)==id) { Refresh(); return TRUE; }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override
    {
        if (draft_.SetPolicies(Refresh())) CDialog::OnOK();
    }
public:
    Ordinances(BudgetDraft& draft,unsigned month,CWnd* parent)
        :CDialog(IDD_ORDINANCES,parent),draft_(draft),month_(month) {}
};

constexpr int bookIds[]={120,121,184,184,184,125,126};
constexpr int firstAccount[]={0,4,5,6,7,8,10};
constexpr const char* departments[]={"Taxes","Bonds","Police","Fire","Health","Education","Transit","Ordinances"};

class BondSummary final : public CDialog {
    const BudgetDraft& draft_;
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        sc2k::ui::CenterGameDialog(*this);
        const auto& s=draft_.State();
        SetDlgItemText(310,draft_.CanIssue()?"Available":"At limit");
        SetDlgItemInt(311,s.bondCount);
        SetDlgItemInt(312,draft_.NextRate()-1,TRUE);
        SetDlgItemInt(313,draft_.NextRate(),TRUE);
        SetDlgItemInt(314,draft_.CreditBaseValue());
        for (unsigned column=0;column<4;++column) {
            CString rates;
            for (unsigned i=column*13;i<s.bondCount && i<(column+1)*13;++i) {
                CString line;
                line.Format("%d%%\r\n",s.bondInterestRates[i]);
                rates+=line;
            }
            SetDlgItemText(315+column,rates);
        }
        return TRUE;
    }
public:
    BondSummary(const BudgetDraft& draft,CWnd* parent):CDialog(183,parent),draft_(draft) {}
};

class Advisor final : public CDialog {
    CBitmap face_;
    CStatic picture_;
    const BudgetDraft& draft_;
    int group_;
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        sc2k::ui::CenterGameDialog(*this);
        CString detail;
        const auto& s=draft_.State();
        UINT advice=294;
        const auto& a=s.accounts;
        // 00414F30 dispatches taxes, ordinances, bonds and the service departments.
        const auto pop=s.census.population;
        const auto& demand=s.census.demand;
        const auto policies=s.settings.policies;
        const auto crime=s.graphHistory[7][0];
        const auto capacity=[&](int tile,int scale,int size,int account) {
            return 1LL*s.buildingTileCounts[tile]*scale/size*a[account].rate;
        };
        switch (group_) {
        case 0: {
            const int total=demand[0]+demand[1]+demand[2];
            if (total < -666) advice=305;
            else if (unsigned(s.treasury)<pop) advice=total>666?306:307;
            break;
        }
        case 1:
            if (s.treasury < -1000) advice=295;
            else if (s.treasury<0) advice=298;
            else if (draft_.NextRate()+25000LL*s.bondCount/(1LL+draft_.CreditBaseValue())<4) advice=296;
            else if (1LL*a[0].amount+a[1].amount+a[2].amount<a[4].amount) advice=297;
            break;
        case 2: advice=crime>40?301:crime>30 && !(policies&0x800)?310:crime<20?299:300; break;
        case 3: {
            const auto served=capacity(0xd3,150,9,6);
            advice=pop>served?304:pop<served*2/3?302:303;
            break;
        }
        case 4: {
            const auto served=capacity(0xd1,250,9,7);
            advice=pop>served?316:pop<served*2/3?315:320;
            break;
        }
        case 5: {
            const auto& cohorts=s.demographics.cohorts;
            advice=capacity(0xd6,15,9,8)<1LL*cohorts[1].population+cohorts[2].population?322:
                capacity(0xd9,50,16,9)<cohorts[3].population?323:321;
            break;
        }
        case 6: {
            long long units=0,funding=0;
            for (int i=10;i<16;++i) { units+=a[i].amount; funding+=a[i].rate; }
            advice=funding<600?324:pop/100>units?325:pop/10<units?326:294;
            break;
        }
        case 7:
            if (!(policies&0x80000) && s.graphHistory[5][0]>30) advice=308;
            else if (!(policies&0x10000) && s.utilities && s.utilities->powerMetric>98) advice=309;
            else if (crime>30 && !(policies&0x800)) advice=310;
            else if (crime>30 && !(policies&0x200)) advice=311;
            else if (crime>30 && (policies&4)) advice=312;
            else if ((policies&2) && demand[0]<-666) advice=313;
            else if ((policies&1) && demand[1]<-666) advice=314;
            break;
        }
        constexpr UINT portraits[]={197,199,200,201,202,203,204,198};
        if (face_.LoadBitmap(portraits[group_])) {
            CRect area(1,2,50,51);
            MapDialogRect(area);
            picture_.Create("",WS_CHILD|WS_VISIBLE|SS_BITMAP|SS_CENTERIMAGE,area,this);
            picture_.SetBitmap(HBITMAP(face_.GetSafeHandle()));
        }
        detail.LoadString(advice);
        SetDlgItemText(212,detail);
        return TRUE;
    }
public:
    Advisor(const BudgetDraft& draft,int group,CWnd* owner):CDialog(127,owner),draft_(draft),group_(group) {}
};

class AccountBook final : public CDialog {
    BudgetDraft& draft_;
    int group_;
    struct Binding { int account,edit,scroll; };
    std::vector<Binding> bindings_;
    CStatic table_;
    CFont font_;
    void Refresh() {
        const auto& s=draft_.State();
        if (group_==1) {
            GetDlgItem(206)->EnableWindow(s.bondCount && s.treasury>=10000);
            GetDlgItem(207)->EnableWindow(draft_.CanIssue());
        }
        table_.Invalidate(FALSE);
    }
    unsigned month_;
    afx_msg void OnDrawItem(int id,LPDRAWITEMSTRUCT item) {
        if (item->hwndItem!=table_.GetSafeHwnd()) {
            CDialog::OnDrawItem(id,item);
            return;
        }
        const auto factors=sc2k::sim::OriginalSettlementFactors();
        if (!factors) return;
        const auto& s=draft_.State();
        auto* dc=CDC::FromHandle(item->hDC);
        const int saved=dc->SaveDC();
        dc->SelectObject(&font_);
        dc->SetBkMode(TRANSPARENT);
        const CRect r(item->rcItem);
        dc->FillSolidRect(r,::GetSysColor(COLOR_BTNFACE));
        constexpr const char* month[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
        const int first=firstAccount[group_];
        const int count=group_==0?3:group_==5?2:group_==6?6:1;
        const int columns=count==1 ? 5 : 8;
        int centers[8]{};
        for (int col=0;col<columns;++col) {
            CRect header;
            GetDlgItem(316+col)->GetWindowRect(header);
            table_.ScreenToClient(header);
            centers[col]=header.CenterPoint().x;
        }
        // The tax book has one heading for each pair of rate and revenue cells.
        if (group_==0) for (int col=1;col<=5;col+=2) {
            centers[col+1]=centers[col]+r.Width()/24;
            centers[col]-=r.Width()/24;
        }
        long long running=0;
        for (unsigned m=0;m<12;++m) {
            dc->SetTextColor(m<=month_ ? RGB(0,0,210) : RGB(223,0,0));
            int column=0;
            auto cell=[&](long long value,bool percent=false) {
                CString text;
                text.Format(percent ? "%lld%%" : "%lld",value);
                ++column;
                const int left=(centers[column-1]+centers[column])/2;
                const int right=column+1==columns ? r.right : (centers[column]+centers[column+1])/2;
                CRect box(left,int(m)*r.Height()/12,right,int(m+1)*r.Height()/12);
                dc->DrawText(text,box,DT_VCENTER|DT_CENTER|DT_SINGLELINE);
            };
            CRect name(4,int(m)*r.Height()/12,centers[1],int(m+1)*r.Height()/12);
            dc->DrawText(month[m],name,DT_VCENTER|DT_LEFT|DT_SINGLELINE);
            for (int i=first;i<first+count;++i) {
                const auto& account=s.accounts[i];
                const auto amount=account.amountHistory[m],rate=account.rateHistory[m];
                const int factor=(*factors)[i];
                const long long cost=factor ? 1LL*amount*rate/factor/12 : 0;
                running+=cost;
                if (group_==0) cell(rate,true);
                else if (group_!=6) { cell(amount); cell(rate,true); }
                cell(cost);
            }
            cell(running);
        }
        dc->RestoreDC(saved);
    }
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        sc2k::ui::CenterGameDialog(*this);
        auto bind=[&](int account,int edit,int scroll) {
            bindings_.push_back({account,edit,scroll});
            const int rate=draft_.State().accounts[account].rate;
            SetDlgItemInt(edit,rate);
            SendDlgItemMessage(edit,EM_SETLIMITTEXT,3);
            auto* bar=static_cast<CScrollBar*>(GetDlgItem(scroll));
            bar->SetScrollRange(0,account<3?20:100);
            bar->SetScrollPos((account<3?20:100)-rate);
        };
        if (group_==0) { bind(0,202,442); bind(1,103,443); bind(2,104,444); }
        if (group_==5) { bind(8,214,447); bind(9,216,446); }
        if (group_==6) {
            bind(10,206,443); bind(11,204,445); bind(12,104,447);
            bind(13,211,444); bind(14,208,446); bind(15,105,448);
        }
        if (group_>=2 && group_<=4) SetDlgItemText(317,departments[group_]);
        constexpr int frames[]={204,209,210,210,210,218,309};
        CRect r;
        GetDlgItem(frames[group_])->GetWindowRect(r);
        ScreenToClient(r);
        r.DeflateRect(3,3);
        font_.CreateFont(-(r.Height()/12-3),0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,"Arial");
        table_.Create("",WS_CHILD|WS_VISIBLE|SS_OWNERDRAW,r,this,4900);
        Refresh();
        return TRUE;
    }
    afx_msg void OnVScroll(UINT code,UINT pos,CScrollBar* bar) {
        if (!bar) return;
        for (const auto& b:bindings_) if (b.scroll==bar->GetDlgCtrlID()) {
            const int limit=b.account<3?20:100;
            int rate=int(GetDlgItemInt(b.edit));
            if (code==SB_LINEUP) ++rate;
            if (code==SB_LINEDOWN) --rate;
            if (code==SB_PAGEUP) rate+=5;
            if (code==SB_PAGEDOWN) rate-=5;
            if (code==SB_THUMBTRACK || code==SB_THUMBPOSITION) rate=limit-int(pos);
            rate=std::clamp(rate,0,limit);
            SetDlgItemInt(b.edit,rate);
            bar->SetScrollPos(limit-rate);
        }
    }
    DECLARE_MESSAGE_MAP()
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        const int id=LOWORD(w);
        if (group_==1 && HIWORD(w)==BN_CLICKED && id>=206 && id<=208) {
            if (id==208) BondSummary(draft_,this).DoModal();
            else {
                const auto& s=draft_.State();
                if (id==206 && !s.bondCount) return TRUE;
                CString prompt;
                prompt.Format(id==207?289u:291u,id==207?draft_.NextRate():s.bondInterestRates[0]);
                if (AfxMessageBox(prompt,MB_YESNO)==IDYES) {
                    if (id==207) draft_.Issue(); else draft_.Repay();
                    Refresh();
                }
            }
            return TRUE;
        }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override {
        for (const auto& b:bindings_) {
            BOOL valid;
            const UINT rate=GetDlgItemInt(b.edit,&valid,FALSE);
            if (!valid || rate>UINT(b.account<3?20:100)) {
                GetDlgItem(b.edit)->SetFocus();
                AfxMessageBox(b.account<3?"Enter a rate from 0 to 20.":"Enter funding from 0 to 100.");
                return;
            }
        }
        for (const auto& b:bindings_) draft_.SetRate(b.account,GetDlgItemInt(b.edit));
        CDialog::OnOK();
    }
public:
    AccountBook(BudgetDraft& draft,int group,CWnd* owner,unsigned month=11)
        :CDialog(bookIds[group],owner),draft_(draft),group_(group),month_(month) {}
};
BEGIN_MESSAGE_MAP(AccountBook,CDialog)
    ON_WM_DRAWITEM()
    ON_WM_VSCROLL()
END_MESSAGE_MAP()

bool CheckLedgerPaint(AccountBook& book)
{
    // Paint the ledger offscreen for a November issue, including forecast rows.
    auto* table=book.GetDlgItem(4900);
    if (!table) return false;
    CClientDC screen(table);
    CDC dc;
    CBitmap image;
    CRect r;
    table->GetClientRect(r);
    if (!dc.CreateCompatibleDC(&screen) || !image.CreateCompatibleBitmap(&screen,r.Width(),r.Height()))
        return false;
    auto* old=dc.SelectObject(&image);
    DRAWITEMSTRUCT item{};
    item.CtlType=ODT_STATIC;
    item.CtlID=4900;
    item.hwndItem=table->m_hWnd;
    item.hDC=dc.m_hDC;
    item.rcItem=r;
    book.SendMessage(WM_DRAWITEM,4900,reinterpret_cast<LPARAM>(&item));
    bool actual=false,forecast=false;
    for (int y=0;y<r.Height();++y) {
        if (y>=r.Height()/12 && y<11*r.Height()/12) continue;
        for (int x=0;x<r.Width()/6;++x) {
            const auto pixel=dc.GetPixel(x,y);
            if (y<r.Height()/12) actual|=GetBValue(pixel)>GetRValue(pixel)+40;
            else forecast|=GetRValue(pixel)>GetBValue(pixel)+40;
        }
    }
    dc.SelectObject(old);
    return actual && forecast;
}

// Template 102. Display order differs from the monthly book indices.
class Budget final : public CDialog {
    struct Row { int group,first,count,edit,scroll,book,advice; };
    static constexpr Row rows[]={
        {0,0,3,102,440,134,135},{7,3,1,0,0,139,141},{1,4,1,0,0,140,142},
        {2,5,1,104,441,136,137},{3,6,1,105,442,138,125},{4,7,1,106,445,126,127},
        {5,8,2,107,443,128,129},{6,10,6,108,444,130,131}
    };
    BudgetDraft& draft_;
    unsigned month_,year_;
    CString name_;
    bool cancelOnOpen_;
    CBitmap buttons_[2][3];
    static int Limit(const Row& row) { return row.group==0 ? 20 : 100; }
    int Rate(const Row& row) const {
        int sum=0;
        for (int i=row.first;i<row.first+row.count;++i) sum+=draft_.State().accounts[i].rate;
        return (sum+row.count/2)/row.count;
    }
    void SetRate(const Row& row,int value) {
        // An untouched aggregate must preserve individually edited book rates.
        if (value!=Rate(row))
            for (int i=row.first;i<row.first+row.count;++i) draft_.SetRate(i,value);
        SetDlgItemInt(row.edit,Rate(row));
        static_cast<CScrollBar*>(GetDlgItem(row.scroll))->SetScrollPos(Limit(row)-Rate(row));
    }
    bool ReadRates(bool final) {
        for (const auto& row:rows) if (row.edit) {
            BOOL valid=FALSE;
            const auto value=GetDlgItemInt(row.edit,&valid,FALSE);
            if (!valid || value>UINT(Limit(row))) {
                if (final) {
                    AfxMessageBox(row.group ? "Enter funding from 0 to 100." : "Enter a tax rate from 0 to 20.");
                    GetDlgItem(row.edit)->SetFocus();
                }
                return false;
            }
            if (value!=UINT(Rate(row))) SetRate(row,int(value));
        }
        return true;
    }
    void Refresh() {
        const auto& s=draft_.State();
        const auto factors=sc2k::sim::OriginalSettlementFactors();
        if (!factors) return;
        int n=0;
        for (const auto& row:rows) {
            if (row.edit) SetRate(row,Rate(row));
            long long accrued=0,projected=0;
            for (int i=row.first;i<row.first+row.count;++i) {
                const auto& a=s.accounts[i];
                const auto factor=(*factors)[i];
                if (!factor) continue;
                const std::uint32_t product=std::uint32_t(a.amount)*std::uint32_t(a.rate);
                const auto annual=s.settlementLatch ? product*12 : product*(11-month_)+a.accrual;
                accrued+=std::int64_t(a.accrual)/factor;
                projected+=std::int64_t(std::int32_t(annual))/factor;
            }
            SetDlgItemInt(200+n,int(accrued/12),TRUE);
            SetDlgItemInt(210+n,int(projected/12),TRUE);
            ++n;
        }
        GetDlgItem(132)->Invalidate();
        GetDlgItem(133)->Invalidate();
    }
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        sc2k::ui::CenterGameDialog(*this);
        constexpr const char* months[]={"January","February","March","April","May","June",
            "July","August","September","October","November","December"};
        CString text;
        text.Format("%s\r\n%u Budget\r\n%s %u",name_.GetString(),year_,months[month_%12],year_);
        SetDlgItemText(101,text);
        text.Format("%u\nTo Date\nExpense",year_);
        SetDlgItemText(305,text);
        text.Format("%u\nYear End\nEstimate",year_);
        SetDlgItemText(306,text);
        GetDlgItem(336)->ShowWindow(SW_HIDE);
        for (int id:{132,133}) GetDlgItem(id)->ModifyStyle(SS_TYPEMASK,SS_OWNERDRAW);
        for (int k=0;k<2;++k) for (int state=0;state<3;++state) {
            text.Format("%s%c",k ? "ADVICE" : "BOOK","UDF"[state]);
            buttons_[k][state].LoadBitmap(text);
        }
        for (const auto& row:rows) {
            if (row.edit) {
                GetDlgItem(row.edit)->ModifyStyle(ES_READONLY,ES_NUMBER);
                SendDlgItemMessage(row.edit,EM_SETREADONLY,FALSE);
                SendDlgItemMessage(row.edit,EM_SETLIMITTEXT,3);
                static_cast<CScrollBar*>(GetDlgItem(row.scroll))->SetScrollRange(0,Limit(row));
            }
            for (int id:{row.book,row.advice}) {
                CRect size(0,0,20,15);
                MapDialogRect(size);
                GetDlgItem(id)->SetWindowPos(nullptr,0,0,size.Width(),size.Height(),SWP_NOMOVE|SWP_NOZORDER);
            }
        }
        Refresh();
        if (cancelOnOpen_) { OnCancel(); return FALSE; }
        return TRUE;
    }
    static CString Money(long long value) {
        CString text;
        text.Format("%lld",value);
        for (int i=text.GetLength()-3;i>(value<0 ? 1 : 0);i-=3) text.Insert(i,',');
        return "$"+text;
    }
    afx_msg void OnDrawItem(int id,LPDRAWITEMSTRUCT item) {
        auto* dc=CDC::FromHandle(item->hDC);
        CRect r(item->rcItem);
        if (id==132 || id==133) {
            const int saved=dc->SaveDC();
            dc->SelectObject(GetFont());
            dc->FillSolidRect(r,RGB(255,255,255));
            dc->Draw3dRect(r,RGB(96,96,96),RGB(170,170,170));
            dc->SetBkMode(TRANSPARENT);
            const auto estimate=draft_.Forecast(month_);
            const auto funds=draft_.State().treasury;
            const long long values[]={estimate.accrued,estimate.projected,funds,funds+estimate.projected};
            const int h=id==132 ? r.Height() : r.Height()/3;
            for (int i=id==132 ? 3 : 0;i<(id==132 ? 4 : 3);++i) {
                const int y=(i%3)*h;
                CRect cell(1,y,i==0 ? r.Width()*2/3 : r.Width()-2,y+h);
                dc->SetTextColor(i==0 ? RGB(0,0,190) : i==1 ? RGB(210,0,0) : RGB(0,0,0));
                dc->DrawText(Money(values[i]),cell,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
            }
            dc->RestoreDC(saved);
            return;
        }
        for (const auto& row:rows) if (id==row.book || id==row.advice) {
            const int state=item->itemState&ODS_SELECTED ? 1 : item->itemState&ODS_FOCUS ? 2 : 0;
            auto& image=buttons_[id==row.advice][state];
            BITMAP bm{};
            CDC src;
            if (image.GetSafeHandle() && image.GetBitmap(&bm) && src.CreateCompatibleDC(dc)) {
                auto* old=src.SelectObject(&image);
                dc->StretchBlt(0,0,r.Width(),r.Height(),&src,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
                src.SelectObject(old);
            }
            return;
        }
        CDialog::OnDrawItem(id,item);
    }
    afx_msg void OnVScroll(UINT code,UINT pos,CScrollBar* bar) {
        if (!bar || code==SB_ENDSCROLL) return;
        for (const auto& row:rows) if (row.scroll && row.scroll==bar->GetDlgCtrlID()) {
            int value=Rate(row);
            if (code==SB_LINEUP) ++value;
            if (code==SB_LINEDOWN) --value;
            if (code==SB_PAGEUP) value+=5;
            if (code==SB_PAGEDOWN) value-=5;
            if (code==SB_THUMBTRACK || code==SB_THUMBPOSITION) value=Limit(row)-int(pos);
            SetRate(row,std::clamp(value,0,Limit(row)));
            Refresh();
            return;
        }
    }
    void OnOK() override { if (ReadRates(true)) CDialog::OnOK(); }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        const int id=LOWORD(w);
        for (const auto& row:rows) {
            if (row.edit && id==row.edit && HIWORD(w)==EN_KILLFOCUS) {
                if (ReadRates(false)) Refresh();
                return TRUE;
            }
            if (HIWORD(w)!=BN_CLICKED || (id!=row.book && id!=row.advice)) continue;
            if (!ReadRates(true)) return TRUE;
            if (id==row.advice) {
                Advisor(draft_,row.group,this).DoModal();
                theApp.PlayEffect(512);
            } else {
                auto child=draft_.Fork();
                const auto result=row.group==7 ? Ordinances(child,month_,this).DoModal() :
                    AccountBook(child,row.group,this,month_).DoModal();
                if (result==IDOK) { draft_=std::move(child); Refresh(); }
            }
            return TRUE;
        }
        return CDialog::OnCommand(w,l);
    }
    DECLARE_MESSAGE_MAP()
public:
    Budget(BudgetDraft& draft,unsigned month,const char* name,unsigned year,bool cancel=false)
        :CDialog(IDD_CITY_BUDGET),draft_(draft),month_(month),year_(year),name_(name),cancelOnOpen_(cancel) {}
};
BEGIN_MESSAGE_MAP(Budget,CDialog)
    ON_WM_DRAWITEM()
    ON_WM_VSCROLL()
END_MESSAGE_MAP()
}

// Hidden dialogs exercise the resource bindings without desktop input.
bool CheckBudgetControls(const sc2k::sim::SimulationState& state)
{
    BudgetDraft draft(state);
    for (int group=0;group<7;++group) {
        auto copy=draft.Fork();
        AccountBook book(copy,group,AfxGetMainWnd(),10);
        if (!book.Create(bookIds[group],AfxGetMainWnd())) return false;
        if (!CheckLedgerPaint(book)) return false;
        if (!group) {
            book.SetDlgItemInt(202,12);
            book.SendMessage(WM_COMMAND,IDOK);
            if (copy.State().accounts[0].rate!=12) return false;
        }
        book.DestroyWindow();
        Advisor advice(draft,group,AfxGetMainWnd());
        if (!advice.Create(127,AfxGetMainWnd()) || !advice.GetDlgItem(212)->GetWindowTextLength()) return false;
        advice.DestroyWindow();
    }
    BondSummary bonds(draft,AfxGetMainWnd());
    if (!bonds.Create(183,AfxGetMainWnd()) || bonds.GetDlgItemInt(311)!=state.bondCount) return false;
    bonds.DestroyWindow();
    Budget budget(draft,0,"DEMOCITY",1982);
    if (!budget.Create(IDD_CITY_BUDGET,AfxGetMainWnd())) return false;
    CString header;
    budget.GetDlgItemText(101,header);
    if (header.Find("DEMOCITY")<0 || header.Find("1982")<0) return false;
    for (int i=0;i<8;++i)
        if (!budget.GetDlgItem(200+i)->GetWindowTextLength() ||
            !budget.GetDlgItem(210+i)->GetWindowTextLength()) return false;
    const auto id=104;
    bool ok=budget.GetDlgItemInt(id)==UINT(state.accounts[5].rate);
    budget.SetDlgItemInt(id,55);
    budget.SendMessage(WM_COMMAND,MAKEWPARAM(id,EN_KILLFOCUS),
                       reinterpret_cast<LPARAM>(budget.GetDlgItem(id)->m_hWnd));
    ok=ok && draft.State().accounts[5].rate==55 && state.accounts[5].rate!=55;
    budget.SendMessage(WM_VSCROLL,MAKEWPARAM(SB_THUMBPOSITION,35),
                       reinterpret_cast<LPARAM>(budget.GetDlgItem(441)->m_hWnd));
    ok=ok && budget.GetDlgItemInt(id)==65 && draft.State().accounts[5].rate==65;
    for (int i=0;i<16;++i) if (i!=5 && draft.State().accounts[i].rate!=state.accounts[i].rate) ok=false;
    budget.DestroyWindow();
    Ordinances policies(draft,0,AfxGetMainWnd());
    if (!policies.Create(IDD_ORDINANCES,AfxGetMainWnd())) return false;
    ok=ok && policies.IsDlgButtonChecked(151)==((state.settings.policies>>1)&1);
    policies.GetDlgItem(151)->SendMessage(BM_CLICK);
    ok=ok && policies.GetDlgItemInt(153)==((state.settings.policies&2) ? 0u : UINT(state.accounts[0].amount/75));
    policies.DestroyWindow();
    return ok;
}

bool ShowBudget(BudgetDraft& draft,unsigned month,bool ordinances,const char* name,unsigned year)
{
    const auto result=ordinances ? Ordinances(draft,month,AfxGetMainWnd()).DoModal() :
        Budget(draft,month,name,year,theApp.CancelAnnualBudgetForSmoke()).DoModal();
    if (result==-1) AfxMessageBox("Unable to open the city budget.");
    return result==IDOK;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
