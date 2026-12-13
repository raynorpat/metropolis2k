#pragma once
#include "Classic.h"
#include "City.h"
#include "ui/Newspaper.h"

namespace sc2k::sdl {
struct Newspaper {
    ui::NewspaperBank bank;
    ui::Newspaper issue;
    Surface photo{nullptr,SDL_DestroySurface};
    int article=-1;
    std::uint64_t expires=0;
    void Load(const std::filesystem::path& root)
    {
        bank.Load(data::TextBank::Load(root/"DATA_USA.IDX",root/"DATA_USA.DAT"));
    }
    void Publish(City& city,unsigned index,const std::filesystem::path& root)
    {
        auto& s=city.session;
        Show(bank.Issue(s.State(),s.City().name,s.Calendar().steps,index),root);
    }
    void Show(const ui::Newspaper& next,const std::filesystem::path& root)
    {
        article=-1;
        expires=SDL_GetTicks()+60000;
        issue=next;
        photo=Bitmap(root/(std::to_string(issue.illustration)+".BMP"));
    }
    void Draw(City& city)
    {
        if (issue.stories.empty()) { ImGui::TextUnformatted(String(366)); return; }
        if (article>=0) {
            auto& story=issue.stories[article];
            ImGui::SeparatorText(story.headline.c_str());
            ImGui::PushStyleColor(ImGuiCol_ChildBg,white);
            ImGui::BeginChild("story",{0,300},ImGuiChildFlags_Borders);
            ImGui::TextWrapped("%s",story.body.c_str());
            ImGui::EndChild();
            ImGui::PopStyleColor();
            if (ImGui::Button("Front page")) { article=-1; expires=SDL_GetTicks()+60000; }
            return;
        }
        auto title=issue.city+" "+String(360+issue.title);
        ImGui::PushFont(nullptr,22);
        ImGui::SetCursorPosX((ImGui::GetWindowWidth()-ImGui::CalcTextSize(title.c_str()).x)*.5f);
        ImGui::TextUnformatted(title.c_str());
        ImGui::PopFont();
        ImGui::Separator();
        ImGui::TextUnformatted(ui::StatusSnapshot::Read(&city.session).Date().c_str());
        unsigned year=city.session.Calendar().year;
        ImGui::SameLine(440);
        ImGui::TextUnformatted(String(377+(issue.title%3)*5+
            (year<1920?0:year<1960?1:year<2000?2:year<2050?3:4)));
        ImGui::Separator();
        auto* d=ImGui::GetWindowDrawList();
        auto p=ImGui::GetCursorScreenPos();
        for (int i=0;i<int(issue.stories.size()) && i<7;++i) {
            // Template 187 has a full-width lead, a central image and two
            // half-column articles below the image. Extras shorten both wings.
            const bool extra=issue.stories.size()==7;
            struct Slot { int x,y,w,h; };
            const Slot boxes[]={{0,0,545,34},{0,35,177,extra?195:291},{368,35,177,extra?195:291},
                {183,152,87,174},{275,152,87,174},{0,234,177,92},{368,234,177,92}};
            auto [x,top,w,h]=boxes[i];
            ImVec2 pos{p.x+x,p.y+top};
            auto& story=issue.stories[i];
            ImGui::SetCursorScreenPos(pos);
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("article",{float(w),float(h)})) article=i;
            ImGui::PopID();
            auto color=ImGui::IsItemHovered()?navy:ink;
            std::string heading=i==5?std::string(String(347+issue.weather))+"\n":
                                i==6?std::string(String(354+issue.editorial))+"\n":"";
            heading+=story.headline;
            if (!i) pos.x+=std::max(0.f,(w-ImGui::CalcTextSize(heading.c_str()).x)/2);
            d->AddText(nullptr,13,pos,color,heading.c_str(),nullptr,float(w));
            int y=int(ImGui::CalcTextSize(heading.c_str(),nullptr,false,float(w)).y)+4;
            if (!i && photo) {
                auto scaled=Surface(SDL_CreateSurface(176,112,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);
                if (scaled && SDL_BlitSurfaceScaled(photo.get(),nullptr,scaled.get(),nullptr,SDL_SCALEMODE_NEAREST))
                    Blit(scaled.get(),{p.x+184,p.y+35},0,176,112);
                y+=117;
            }
            if (!i) continue;
            for (;y<h-2;y+=4) d->AddRectFilled({pos.x,pos.y+y},{pos.x+w-1-(y%7)*3,pos.y+y+2},IM_COL32(114,114,114,255));
        }
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy({545,326});
    }
};
}
