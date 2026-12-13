#include "SimcityDoc.h"
#include "CityDialogs.h"
#include "SimcityApp.h"
#include <algorithm>

namespace {
using namespace sc2k::sim;
CString Name(const CSimcityDoc& doc,unsigned tag)
{
    const auto& bytes=doc.Session().State().labels[tag];
    return CString(reinterpret_cast<const char*>(bytes.data()),int(std::find(bytes.begin(),bytes.end(),0)-bytes.begin()));
}

class NameDialog final : public CDialog {
public:
    NameDialog(CSimcityDoc& doc,int x,int y,bool team)
        :CDialog(team?190:162),doc_(doc),x_(x),y_(y),team_(team),
         tag_((*doc.City().xtxt)[x*128+y]) {}
    bool saved=false;
private:
    CSimcityDoc& doc_;
    int x_,y_;
    bool team_;
    unsigned tag_;
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        SendDlgItemMessage(152,EM_SETLIMITTEXT,24);
        if (!team_) {
            if (tag_) SetDlgItemText(152,Name(doc_,tag_));
            GetDlgItem(3)->EnableWindow(tag_!=0);
        } else {
            const auto& records=*doc_.City().xmic;
            bool taken[5]{};
            for (unsigned i=0;i<150;++i) {
                const auto* r=records.data()+8*i;
                if (r[0]==0xd7 && r[7]>=251 && i+51!=tag_) taken[r[7]-251]=true;
            }
            for (int i=0;i<5;++i) if (!taken[i] && !(doc_.Session().State().feedback.sectorMask&(1u<<i))) {
                CString sport;
                sport.LoadString(786+i);
                const auto row=SendDlgItemMessage(327,CB_ADDSTRING,0,LPARAM(sport.GetString()));
                SendDlgItemMessage(327,CB_SETITEMDATA,row,i);
            }
        }
        if (team_ && !SendDlgItemMessage(327,CB_GETCOUNT)) PostMessage(WM_COMMAND,IDCANCEL);
        CenterWindow();
        return TRUE;
    }
    int Sport() {
        const auto row=SendDlgItemMessage(327,CB_GETCURSEL);
        return row==CB_ERR?-1:int(SendDlgItemMessage(327,CB_GETITEMDATA,row));
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        if (!team_ && LOWORD(w)==3 && HIWORD(w)==BN_CLICKED) {
            SetDlgItemText(152,"");
            OnOK();
            return TRUE;
        }
        if (team_ && LOWORD(w)==327 && HIWORD(w)==CBN_SELCHANGE && Sport()>=0) {
            SetDlgItemText(152,Name(doc_,251+Sport()));
            return TRUE;
        }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override {
        CString text;
        GetDlgItemText(152,text);
        const int team=team_?Sport():-1;
        if (team_ && team<0) { theApp.PlayEffect(501); AfxMessageBox(400); return; }
        saved=doc_.SetLabel(x_,y_,tag_,text,team);
        if (!saved) { AfxMessageBox(263); return; }
        CDialog::OnOK();
    }
};

class BridgeDialog final : public CDialog {
    static constexpr int info[]={120,126,128,121,130,132,134};
    static constexpr int buy[]={123,127,129,124,131,133,135};
    int prices_[7]{};
    int length_=0;
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        for (int i=0;i<7;++i) {
            CString name,price;
            name.LoadString(247+i);
            price.Format("$%d",prices_[i]);
            SetDlgItemText(285+i,name);
            SetDlgItemText(buy[i],prices_[i]?price.GetString():"--");
            GetDlgItem(buy[i])->EnableWindow(prices_[i]!=0);
            GetDlgItem(info[i])->EnableWindow(prices_[i]!=0);
        }
        CenterWindow();
        return TRUE;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        for (int i=0;i<7;++i) if (prices_[i]) {
            if (LOWORD(w)==buy[i]) { choice=i; EndDialog(IDOK); return TRUE; }
            if (LOWORD(w)==info[i]) {
                CString title,details;
                title.LoadString(247+i);
                details.Format("%d tiles at $%d per tile\nTotal $%d",length_,prices_[i]/length_,prices_[i]);
                MessageBox(details,title);
                return TRUE;
            }
        }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override {}
public:
    int choice=-1;
    BridgeDialog(int length,int type):CDialog(153),length_(length) {
        constexpr int cost[]={10,75,25,50,75};
        prices_[type]=cost[type]*length;
        if (type==2 && length>=5 && length<=11) prices_[3]=50*length;
        if (type==2 && length>=7) prices_[4]=75*length;
    }
};
}

void EditSign(CSimcityDoc& doc,int x,int y)
{
    if (!doc.City().xtxt) return;
    if ((*doc.City().xtxt)[x*128+y]>50) { AfxMessageBox(264); return; }
    NameDialog(doc,x,y,false).DoModal();
}

void NameTeam(CSimcityDoc& doc,int x,int y)
{
    if (!doc.City().xtxt || !doc.City().xmic) return;
    const int tag=(*doc.City().xtxt)[x*128+y];
    if (tag>=51 && tag<=200) NameDialog(doc,x,y,true).DoModal();
}

bool ChooseBridge(CSimcityDoc& doc,sc2k::sim::TransportDrag& drag)
{
    const auto route=PlanTransport(doc.City(),doc.Session().State(),drag);
    if (!route || !route->bridge) return true;
    BridgeDialog dialog(int(route->tiles.size()),route->bridgeType);
    if (dialog.DoModal()!=IDOK || dialog.choice<0) return false;
    drag.bridgeType=dialog.choice;
    return true;
}

bool CheckCityDialogs(CSimcityDoc& doc)
{
    if (!doc.City().xtxt) return false;
    const auto& tags=*doc.City().xtxt;
    const auto pos=std::find(tags.begin(),tags.end(),0);
    if (pos==tags.end()) return false;
    const int i=int(pos-tags.begin());
    NameDialog sign(doc,i/128,i%128,false);
    if (!sign.Create(162,AfxGetMainWnd())) return false;
    sign.SetDlgItemText(152,"Test");
    sign.SendMessage(WM_COMMAND,IDOK);
    sign.DestroyWindow();
    const auto slot=tags[i];
    if (!sign.saved || !slot || Name(doc,slot)!="Test") return false;
    NameDialog remove(doc,i/128,i%128,false);
    if (!remove.Create(162,AfxGetMainWnd())) return false;
    remove.SendMessage(WM_COMMAND,3);
    remove.DestroyWindow();
    if (!remove.saved || tags[i]) return false;
    BridgeDialog bridge(7,2);
    if (!bridge.Create(153,AfxGetMainWnd())) return false;
    const bool ok=bridge.GetDlgItem(131)->IsWindowEnabled() && !bridge.GetDlgItem(133)->IsWindowEnabled();
    bridge.DestroyWindow();
    return ok;
}
