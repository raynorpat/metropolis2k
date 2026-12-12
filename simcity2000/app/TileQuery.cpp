#include "SimcityView.h"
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

class TileDialog : public CDialog
{
public:
    TileDialog(CWnd* parent, const sc2k::ui::TileQuery& query)
        : CDialog(IDD_TILE_QUERY, parent), query_(query) {}
protected:
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        const auto& q = query_;
        SetDlgItemText(IDC_QUERY_NAME, Label(q.nameId));
        CString text;
        text.Format("%d, %d", q.x, q.y);
        SetDlgItemText(IDC_QUERY_TILE, text);
        if (q.owner)
            text.Format("%d x %d at %d, %d", q.owner->size, q.owner->size, q.owner->x, q.owner->y);
        else text = "Unverified";
        SetDlgItemText(IDC_QUERY_OWNER, text);
        SetDlgItemText(IDC_QUERY_ZONE, Zone(q.zone));
        SetDlgItemText(IDC_QUERY_HEIGHT, q.altitude < 0 ? Number(-q.altitude,"%d feet deep")
                                                       : Number(q.altitude,"%d feet"));
        SetDlgItemText(IDC_QUERY_POWER, Label(q.powered ? 819 : 820));
        auto water = Label(q.watered ? 819 : 820);
        if (q.monthlyGallons) water = Number(q.monthlyGallons,"%d gal/month");
        if (q.storedGallons) water = Number(q.storedGallons,"%d gal stored");
        SetDlgItemText(IDC_QUERY_WATER, water);
        SetDlgItemText(IDC_QUERY_VALUE, Number(q.landValue,"$%d per acre"));
        SetDlgItemText(IDC_QUERY_CRIME, Rating(q.crime));
        SetDlgItemText(IDC_QUERY_POLLUTION, Rating(q.pollution));
        SetDlgItemText(IDC_QUERY_TRAFFIC, Number(q.carsPerMinute,"%d cars/minute"));
        SetDlgItemText(IDC_QUERY_POLICE, Number(q.police));
        SetDlgItemText(IDC_QUERY_FIRE, Number(q.fire));
        SetDlgItemText(IDC_QUERY_DENSITY, Number(q.population));
        return TRUE;
    }
private:
    sc2k::ui::TileQuery query_;
};
}

void CSimcityView::OnQueryTile()
{
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    if (!doc || !doc->Ready() || !lastPick_ || dragging_) return;
    const auto query = sc2k::ui::QueryTile(doc->City(), doc->Session().State(),
        sc2k::sim::BuildingCatalog{}, lastPick_->x, lastPick_->y);
    if (!query) return;
    TileDialog dialog(this, *query);
    if (dialog.DoModal() == -1) AfxMessageBox("Unable to open the tile query.", MB_ICONERROR);
}
