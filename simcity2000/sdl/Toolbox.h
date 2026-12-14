#pragma once
#include "Classic.h"
#include "Map.h"
#include "ui/PaletteRouting.h"
#include "ui/StatusSnapshot.h"

namespace sc2k::sdl {
struct Toolbox {
    Surface icons=Bitmap(SC2K_TOOL_BITMAP);
    ui::PaletteRouting routing;
    int flyout=-1;
    std::optional<sim::FacilityKind> plant, arco;
    using Kind=sim::FacilityKind;

    void Select(int slot,int command,City& city,Map& map)
    {
        if (!routing.Select(slot,command)) return;
        Audio::Effect(505);
        map.message.clear();
        map.action=slot;
        map.tool={};
        if (slot>=15) return;
        auto& nav=city.view;
        if (auto below=routing.Underground()) {
            nav.SetDataLayer(render::DataLayer::Off);
            nav.SetUnderground(*below);
            map.Invalidate();
        }
        using E=sim::EditTool;
        using T=sim::TransportTool;
        switch (command) {
        case 32831: map.tool=E::Clear; break;
        case 32832: map.tool=E::Level; break;
        case 32833: map.tool=E::Raise; break;
        case 32834: map.tool=E::Lower; break;
        case 32835: map.tool=0; break;
        case 32836: map.tool=E::Trees; break;
        case 32837: map.tool=E::Water; break;
        case 32838: map.tool=T::PowerLine; break;
        case 32839: if (plant) map.tool=*plant; break;
        case 32840: map.tool=T::Pipe; break;
        case 32849: if (arco) map.tool=*arco; break;
        case 32850: case 32851: case 32852: map.action=command; break;
        case 32853: map.tool=T::Road; break;
        case 32854: map.tool=T::Highway; break;
        case 32855: map.tool=T::Tunnel; break;
        case 32856: map.tool=T::Ramp; break;
        case 32858: map.tool=T::Rail; break;
        case 32859: map.tool=T::Subway; break;
        case 32862: map.tool=T::Link; break;
        case 32863: map.tool=9; break;
        case 32864: map.tool=8; break;
        default:
            if (command>=32865 && command<=32870) map.tool=command-32864;
            else if (auto f=sim::FacilityChoice(slot,command-routing.CommandAt(slot,0))) map.tool=*f;
        }
    }

    int Draw(City& city,Map& map,const bool* opened)
    {
        if (!icons) throw std::runtime_error("Missing toolbox bitmap");
        auto masks=city.session.State().availability.masks;
        masks[2]=city.session.Disasters().Mask();
        routing.SetMasks(masks);
        const auto& v=city.view.Viewport();
        routing.ZoomLimits(v.zoom!=render::Zoom::Small,v.zoom!=render::Zoom::Large);
        if (routing.Selected()<0) Select(21,0,city,map);
        auto p=ImGui::GetCursorScreenPos();
        auto* d=ImGui::GetWindowDrawList();
        d->AddRectFilled(p,{p.x+96,p.y+393},IM_COL32(192,192,192,255));
        Edge(p,96,393);
        for (int y:{3,6,9}) Edge({p.x+5,p.y+y},85,2,true);
        constexpr int names[]={8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,28,29,
                               30,31,33,32,34,35,37,235,36,38,39,40,41,42,43,44,45};
        int result=-1,request=-1;
        for (int i=0;i<34;++i) {
            auto r=routing.Layout().Bounds(i), icon=routing.Icon(i);
            ImVec2 pos={p.x+r.left,p.y+r.top};
            ImGui::SetCursorScreenPos(pos);
            ImGui::PushID(i);
            const bool enabled=routing.Layout().Enabled(i);
            const float w=r.right-r.left,h=r.bottom-r.top;
            bool click=ImGui::InvisibleButton("tool",{w,h});
            bool active=ImGui::IsItemActive();
            bool down=active || routing.Selected()==i || (i>=22 && i<=26 && opened[i-22]) ||
                      (i>=28 && i<=31 && map.visible[i-28]) || (i==32 && v.BelowGround());
            int iw=icon.right-icon.left,ih=icon.bottom;
            Blit(icons.get(),{pos.x+int((w-iw)/2)+down,pos.y+int((h-ih)/2)+down},icon.left,iw,ih,!enabled);
            Edge(pos,w,h,down);
            if (enabled && routing.Count(i))
                for (int n=1;n<=4;++n)
                    d->AddRectFilled({pos.x+w-2-n,pos.y+h-6+n},{pos.x+w-2,pos.y+h-5+n},shade);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s%s",String(names[i]),enabled?"":" (unavailable)");
            if (enabled && routing.Count(i) && (ImGui::IsItemClicked(1) ||
                (active && ImGui::GetIO().MouseDownDuration[0]>.4f))) request=i;
            else if (enabled && click) result=i;
            ImGui::PopID();
        }
        auto status=ui::StatusSnapshot::Read(&city.session);
        constexpr ImU32 colors[]={IM_COL32(0,255,0,255),IM_COL32(0,0,255,255),IM_COL32(233,233,74,255)};
        for (int i=0;i<3;++i) {
            int height=status.BarHeight(i,24);
            float x=p.x+70+7*i,y=p.y+(height>0?280-height:297);
            d->AddRectFilled({x,y},{x+4,y+std::abs(height)},colors[i]);
        }
        Edge({p.x+66,p.y+281},26,16,true);
        d->AddText({p.x+68,p.y+282},ink,"RCI");
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy({96,393});
        if (request>=0 && !ImGui::IsPopupOpen("Choices")) {
            flyout=request;
            ImGui::OpenPopup("Choices");
        }
        if (ImGui::BeginPopup("Choices")) {
            for (int i=0;i<routing.Count(flyout);++i) {
                int cmd=routing.CommandAt(flyout,i);
                if (ImGui::MenuItem(Choice(cmd),nullptr,routing.Command(flyout)==cmd,routing.Available(flyout,i)))
                    result=cmd;
            }
            ImGui::EndPopup();
        }
        if (result>=0 && result<15) result=routing.Command(result);
        if (result>=32831) {
            int slot=0;
            while (slot<15 && !(result>=routing.CommandAt(slot,0) &&
                    result<routing.CommandAt(slot,0)+routing.Count(slot))) ++slot;
            if (result==32839 || result==32849) return result;
            Select(slot,result,city,map);
        } else if (result==15 || result==16 || result==21) Select(result,0,city,map);
        return result;
    }
};
}
