#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityView.h"
#include "DialogPlacement.h"
#include "CityDialogs.h"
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
            // 00471434 buckets the building census by exclusive upper bounds.
            // Group zero is omitted from the denominator.
            constexpr struct { int end,category; } ranges[]={
                {14,10},{29,2},{112,1},{124,4},{132,5},{136,6},{140,0},{148,4},
                {158,5},{166,6},{174,0},{178,4},{188,5},{194,6},{198,0},{208,2},
                {212,9},{213,8},{214,10},{215,8},{216,10},{217,9},{218,8},{220,10},
                {221,3},{233,7},{235,1},{236,3},{238,1},{243,7},{244,0},{245,3},
                {246,8},{247,7},{248,4},{249,10},{250,7},{251,3},{255,11}
            };
            int acres[12]{},total=0,tile=13;
            const auto& counts=doc_.Session().State().buildingTileCounts;
            for (auto range:ranges) for (;tile<range.end;++tile) {
                acres[range.category]+=counts[tile];
                if (range.category) total+=counts[tile];
            }
            auto title=Label(988);
            int cursor=0;
            Field(7,6,80,IDC_QUERY_NAME,title.Tokenize("\t",cursor));
            Field(90,6,45,UINT(-1),title.Tokenize("\t",cursor));
            Field(136,6,48,UINT(-1),title.Tokenize("\t",cursor));
            for (int i=1;i<=11;++i) {
                const int y=8+i*11;
                Field(7,y,82,UINT(-1),Label(988+i));
                Field(90,y,45,UINT(-1),Number(acres[i],"-  %d"));
                Field(136,y,48,UINT(-1),Number(total?100*acres[i]/total:0,"-  %d%%"));
            }
            sc2k::ui::CenterGameDialog(*this);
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
        sc2k::ui::CenterGameDialog(*this);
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

bool CheckLandUseDialog(CSimcityDoc& doc)
{
    TileDialog report(AfxGetMainWnd(),doc,{},0,208,221);
    if (!report.Create(221,AfxGetMainWnd())) return false;
    CString title;
    report.GetDlgItemText(IDC_QUERY_NAME,title);
    int labels=0;
    for (auto* child=report.GetWindow(GW_CHILD);child;child=child->GetNextWindow()) {
        if (child->GetDlgCtrlID()!=IDOK && child->GetWindowTextLength()) ++labels;
    }
    report.DestroyWindow();
    return title=="LAND USE" && labels==36;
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

#endif // WIN32 && SIMCITY2K_WIN32_MFC
