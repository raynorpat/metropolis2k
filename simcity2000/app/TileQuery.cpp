#include "SimcityView.h"
#include "SimcityApp.h"
#include "SimcityDoc.h"
#include "resource.h"
#include "ui/QueryTile.h"

namespace {
CString Label(UINT id)
{
    CString text;
    if (!text.LoadString(id)) return "Unknown";
    return text;
}

CString Number(std::optional<int> value, const char* format = "%d")
{
    if (!value) return "N/A";
    CString text;
    text.Format(format, *value);
    return text;
}

CString Rating(std::optional<int> value)
{
    if (!value) return "N/A";
    return Label(sc2k::ui::RatingId(*value)) + Number(value, " (%d)");
}

CString Zone(int zone)
{
    static constexpr UINT names[] = {777,769,769,770,770,771,771,772,773,774,774,773};
    if (zone >= 12) return "Unknown";
    auto name = Label(names[zone]);
    if (zone >= 1 && zone <= 6) name += " (" + Label(zone % 2 ? 775 : 776) + ")";
    return name;
}

class TileDialog final : public CDialog
{
    CSimcityDoc& doc_;
    sc2k::ui::TileQuery query_;
    unsigned tag_,type_;
    int key_;
    std::vector<std::unique_ptr<CStatic>> fields_;
    void Field(int x,int y,int width,UINT id,const CString& value,int height=10) {
        auto control=std::make_unique<CStatic>();
        CRect bounds(x,y,x+width,y+height);
        MapDialogRect(bounds);
        control->Create(value,WS_CHILD|WS_VISIBLE|SS_NOPREFIX,bounds,this,id);
        control->SetFont(GetFont());
        fields_.push_back(std::move(control));
    }
public:
    TileDialog(CWnd* parent,CSimcityDoc& doc,const sc2k::ui::TileQuery& query,
               unsigned tag,unsigned type,int key)
        :CDialog(key,parent),doc_(doc),query_(query),tag_(tag),type_(type),key_(key) {}
private:
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        SetWindowText("Query Tile");
        const auto& q=query_;
        CString where;
        where.Format("%d, %d",q.x,q.y);
        if (key_==221) {
            const auto* record=doc_.City().xmic->data()+8*(tag_-51);
            CString detail;
            detail.Format("City Hall\r\nCapacity   %u\r\nFounded   %u\r\nPopulation   %u",
                256*record[2]+record[3],256*record[4]+record[5],doc_.Session().State().census.population);
            Field(10,10,160,IDC_QUERY_NAME,Label(q.nameId));
            Field(10,32,160,IDC_QUERY_OWNER,detail,96);
            return TRUE;
        }
        if (key_==154) {
            const auto& name=doc_.Session().State().labels[tag_];
            SetDlgItemText(152,CString(reinterpret_cast<const char*>(name.data()),24));
            SendDlgItemMessage(152,EM_SETLIMITTEXT,24);
            SendDlgItemMessage(152,EM_SETREADONLY,TRUE);
            GetDlgItem(120)->EnableWindow(type_==208 || type_==245);
        } else Field(6,5,100,IDC_QUERY_NAME,Label(q.nameId));
        Field(110,6,75,IDC_QUERY_TILE,where);
        Field(6,22,180,IDC_QUERY_ZONE,Zone(q.zone));
        Field(6,34,90,IDC_QUERY_HEIGHT,Number(q.altitude,"%d feet"));
        Field(98,34,88,IDC_QUERY_VALUE,Number(q.landValue,"$%d/acre"));
        Field(6,46,44,UINT(-1),"Power");
        Field(50,46,45,IDC_QUERY_POWER,Label(q.powered?819:820));
        Field(98,46,35,UINT(-1),"Water");
        Field(133,46,52,IDC_QUERY_WATER,Label(q.watered?819:820));
        Field(6,58,44,UINT(-1),"Crime");
        Field(50,58,135,IDC_QUERY_CRIME,Rating(q.crime));
        Field(6,70,44,UINT(-1),"Pollution");
        Field(50,70,135,IDC_QUERY_POLLUTION,Rating(q.pollution));
        Field(6,82,90,IDC_QUERY_TRAFFIC,Number(q.carsPerMinute,"%d cars/min"));
        Field(98,82,88,IDC_QUERY_DENSITY,Number(q.population,"Density %d"));
        Field(6,94,90,IDC_QUERY_POLICE,Number(q.police,"Police %d"));
        Field(98,94,88,IDC_QUERY_FIRE,Number(q.fire,"Fire %d"));
        if (key_==142 && q.owner) {
            CString owner;
            owner.Format("%d x %d at %d, %d",q.owner->size,q.owner->size,q.owner->x,q.owner->y);
            Field(6,107,180,IDC_QUERY_OWNER,owner);
        }
        CenterWindow();
        return TRUE;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        if (key_==154 && LOWORD(w)==3) {
            SendDlgItemMessage(152,EM_SETREADONLY,FALSE);
            GetDlgItem(152)->SetFocus();
            SendDlgItemMessage(152,EM_SETSEL,0,-1);
            return TRUE;
        }
        if (key_==154 && LOWORD(w)==120) {
            if (type_==208) TileDialog(this,doc_,query_,tag_,type_,221).DoModal();
            if (type_==245) for (UINT id=3000;id<=3003;++id) {
                const auto message=theApp.text.GetText(id);
                if (message) MessageBox(CString(message.text.data(),int(message.text.size())));
            }
            return TRUE;
        }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override {
        if (key_==154 && SendDlgItemMessage(152,EM_GETMODIFY)) {
            CString name;
            GetDlgItemText(152,name);
            if (!doc_.SetLabel(query_.x,query_.y,tag_,name)) return;
        }
        CDialog::OnOK();
    }
};
}

void CSimcityView::OnQueryTile()
{
    auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    if (!doc || !doc->Ready() || !lastPick_ || dragging_) return;
    const auto query = sc2k::ui::QueryTile(doc->City(), doc->Session().State(),
        sc2k::sim::BuildingCatalog{}, lastPick_->x, lastPick_->y);
    if (!query) return;
    const auto& city=doc->City();
    const int tag=city.xtxt?(*city.xtxt)[query->x*128+query->y]:0;
    const int type=tag>=51 && tag<=200 && city.xmic?(*city.xmic)[(tag-51)*8]:0;
    TileDialog dialog(this,*doc,*query,tag,type,type?154:142);
    if (dialog.DoModal() == -1) AfxMessageBox("Unable to open the tile query.", MB_ICONERROR);
}
