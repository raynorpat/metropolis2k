#include <afxwin.h>
#include "BudgetDialog.h"
#include "SimcityApp.h"
#include "resource.h"
#include "sim/Budget.h"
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
