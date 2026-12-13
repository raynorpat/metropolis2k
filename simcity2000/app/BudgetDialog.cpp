#include <afxwin.h>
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

class Budget final : public CDialog {
    BudgetDraft& draft_;
    unsigned month_;
    bool cancelOnOpen_;
    static constexpr int accounts[]={0,1,2,5,6,7,8,9,10,11,12,13,14,15};

    void Refresh()
    {
        const auto& s=draft_.State();
        CString text;
        const auto estimate=draft_.Forecast(month_);
        text.Format("Funds  $%d\r\nTo date  $%lld\r\nEstimate  $%lld\r\nYear end  $%lld",
            s.treasury,estimate.accrued,estimate.projected,estimate.projected+s.treasury);
        SetDlgItemText(IDC_BUDGET_TOTALS,text);
        text.Format("%u outstanding    Next rate %d%%",s.bondCount,draft_.NextRate());
        SetDlgItemText(IDC_BONDS,text);
        auto* list=GetDlgItem(IDC_BOND_LIST);
        list->SendMessage(LB_RESETCONTENT);
        for (unsigned i=0;i<s.bondCount;++i) {
            text.Format("%u.   $10,000   %d%%",i+1,s.bondInterestRates[i]);
            list->SendMessage(LB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.GetString()));
        }
        GetDlgItem(IDC_REPAY)->EnableWindow(s.bondCount>0);
    }
    bool ReadRates(bool final)
    {
        for (int i:accounts) {
            const int id=IDC_RATE_BASE+i;
            BOOL valid=FALSE;
            const auto rate=GetDlgItemInt(id,&valid,FALSE);
            if (!valid || !draft_.SetRate(i,int(rate))) {
                if (final) {
                    AfxMessageBox(i<3 ? "Enter a tax rate from 0 to 20." : "Enter funding from 0 to 100.");
                    GetDlgItem(id)->SetFocus();
                }
                return false;
            }
            if (i==2 && int(rate)!=draft_.State().accounts[i].rate)
                SetDlgItemInt(id,draft_.State().accounts[i].rate);
        }
        return true;
    }
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        for (int i:accounts) {
            GetDlgItem(IDC_RATE_BASE+i)->SendMessage(EM_SETLIMITTEXT,3);
            SetDlgItemInt(IDC_RATE_BASE+i,draft_.State().accounts[i].rate,TRUE);
        }
        Refresh();
        for (auto name:departments) SendDlgItemMessage(4240,CB_ADDSTRING,0,LPARAM(name));
        SendDlgItemMessage(4240,CB_SETCURSEL,0);
        if (cancelOnOpen_) {
            OnCancel();
            return FALSE;
        }
        return TRUE;
    }
    void OnOK() override { if (ReadRates(true)) CDialog::OnOK(); }
    BOOL OnCommand(WPARAM w,LPARAM l) override
    {
        const auto id=LOWORD(w);
        if (HIWORD(w)==EN_KILLFOCUS && id>=IDC_RATE_BASE && id<IDC_RATE_BASE+16) {
            if (ReadRates(false)) Refresh();
            return TRUE;
        }
        if (HIWORD(w)==BN_CLICKED && (id==4241 || id==4242)) {
            const int group=int(SendDlgItemMessage(4240,CB_GETCURSEL));
            if (group<0 || group>=8 || !ReadRates(true)) return TRUE;
            if (id==4242) {
                Advisor(draft_,group,this).DoModal();
                theApp.PlayEffect(512);
            }
            else if (group==7) Ordinances(draft_,month_,this).DoModal();
            else {
                auto child=draft_.Fork();
                if (AccountBook(child,group,this,month_).DoModal()==IDOK) {
                    draft_=std::move(child);
                    for (int i:accounts) SetDlgItemInt(IDC_RATE_BASE+i,draft_.State().accounts[i].rate);
                    Refresh();
                }
            }
            return TRUE;
        }
        if (HIWORD(w)!=BN_CLICKED || id<IDC_ISSUE || id>IDC_POLICIES)
            return CDialog::OnCommand(w,l);
        const auto& s=draft_.State();
        if (id==IDC_POLICIES) {
            Ordinances(draft_,month_,this).DoModal();
        } else {
            if (id==IDC_ISSUE && s.bondCount>=50) { AfxMessageBox(288); return TRUE; }
            if (id==IDC_ISSUE && !draft_.CanIssue()) { AfxMessageBox(293); return TRUE; }
            if (id==IDC_REPAY && (!s.bondCount || s.treasury<10000)) { AfxMessageBox(290); return TRUE; }
            CString prompt;
            prompt.Format(id==IDC_ISSUE ? 289u : 291u,id==IDC_ISSUE ? draft_.NextRate() : s.bondInterestRates[0]);
            if (AfxMessageBox(prompt,MB_YESNO|MB_ICONQUESTION)!=IDYES) return TRUE;
            if (id==IDC_ISSUE && !draft_.Issue()) AfxMessageBox(293);
            if (id==IDC_REPAY) draft_.Repay();
        }
        Refresh();
        return TRUE;
    }
public:
    Budget(BudgetDraft& draft,unsigned month,bool cancelOnOpen=false)
        :CDialog(IDD_CITY_BUDGET),draft_(draft),month_(month),cancelOnOpen_(cancelOnOpen) {}
};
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
    Budget budget(draft,0);
    if (!budget.Create(IDD_CITY_BUDGET,AfxGetMainWnd())) return false;
    const auto id=IDC_RATE_BASE+5;
    bool ok=budget.GetDlgItemInt(id)==UINT(state.accounts[5].rate);
    budget.SetDlgItemInt(id,55);
    budget.SendMessage(WM_COMMAND,MAKEWPARAM(id,EN_KILLFOCUS),
                       reinterpret_cast<LPARAM>(budget.GetDlgItem(id)->m_hWnd));
    ok=ok && draft.State().accounts[5].rate==55 && state.accounts[5].rate!=55;
    budget.DestroyWindow();
    Ordinances policies(draft,0,AfxGetMainWnd());
    if (!policies.Create(IDD_ORDINANCES,AfxGetMainWnd())) return false;
    ok=ok && policies.IsDlgButtonChecked(151)==((state.settings.policies>>1)&1);
    policies.GetDlgItem(151)->SendMessage(BM_CLICK);
    ok=ok && policies.GetDlgItemInt(153)==((state.settings.policies&2) ? 0u : UINT(state.accounts[0].amount/75));
    policies.DestroyWindow();
    return ok;
}

bool ShowBudget(BudgetDraft& draft,unsigned month,bool ordinances)
{
    const auto result=ordinances ? Ordinances(draft,month,AfxGetMainWnd()).DoModal() :
        Budget(draft,month,theApp.CancelAnnualBudgetForSmoke()).DoModal();
    if (result==-1) AfxMessageBox("Unable to open the city budget.");
    return result==IDOK;
}
