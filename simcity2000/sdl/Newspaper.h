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
        auto source=Bitmap(root/(std::to_string(issue.illustration)+".BMP"));
        photo.reset();
        if (source) {
            int width=std::min(171,111*source->w/source->h);
            int height=width*source->h/source->w;
            photo.reset(SDL_CreateSurface(width,height,SDL_PIXELFORMAT_RGBA32));
            if (photo && !SDL_BlitSurfaceScaled(source.get(),nullptr,photo.get(),nullptr,SDL_SCALEMODE_LINEAR))
                photo.reset();
        }
    }
    void ReadArticle()
    {
        if (!ImGui::IsPopupOpen("##article")) ImGui::OpenPopup("##article");
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        ImGui::SetNextWindowSize({312,336});
        if (!ImGui::BeginPopupModal("##article",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground)) return;
        auto& story=issue.stories[article];
        auto p=ImGui::GetWindowPos();
        auto* draw=ImGui::GetWindowDrawList();
        for (int i=4;i>=0;--i) {
            ImVec2 a{p.x,p.y+12*i},b{p.x+264+12*i,p.y+336-12*i};
            draw->AddRectFilled(a,b,ink);
            draw->AddRectFilled({a.x+1,a.y+1},{b.x-1,b.y-1},IM_COL32(246,246,246,255));
        }
        float x=std::max(4.f,(238-ImGui::CalcTextSize(story.headline.c_str()).x)/2);
        draw->AddText(nullptr,13,{p.x+x,p.y+4},ink,story.headline.c_str(),nullptr,232);
        ImGui::SetCursorPos({240,4});
        bool close=ImGui::Button("X",{19,21}) || ImGui::IsKeyPressed(ImGuiKey_Escape);
        ImGui::SetCursorPos({12,39});
        ImGui::PushID(article);
        ImGui::BeginChild("story",{242,286},ImGuiChildFlags_None,ImGuiWindowFlags_AlwaysVerticalScrollbar);
        if (ImGui::IsWindowAppearing()) { ImGui::SetScrollY(0); ImGui::SetWindowFocus(); }
        ImGui::TextWrapped("%s",story.body.c_str());
        ImGui::EndChild();
        ImGui::PopID();
        if (close) {
            article=-1;
            expires=SDL_GetTicks()+60000;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    bool Draw(City& city)
    {
        auto p=ImGui::GetWindowPos();
        auto* d=ImGui::GetWindowDrawList();
        d->AddRectFilled(p,{p.x+539,p.y+421},IM_COL32(211,211,211,255));
        auto* font=newspaperFont?newspaperFont:ImGui::GetFont();
        ImGui::PushFont(font,13);
        auto centered=[&](const std::string& text,float y,float size){
            ImGui::PushFont(font,size);
            float left=std::max(22.f,(539-ImGui::CalcTextSize(text.c_str()).x)/2);
            d->PushClipRect({p.x+22,p.y+y},{p.x+517,p.y+y+size+2},true);
            d->AddText({p.x+left,p.y+y},ink,text.c_str());
            d->PopClipRect();
            ImGui::PopFont();
        };
        centered(issue.city+" "+String(360+issue.title),2,21);
        constexpr const char* months[]={"January","February","March","April","May","June",
                                        "July","August","September","October","November","December"};
        unsigned year=city.session.Calendar().year;
        auto date=std::string(issue.extra?"EXTRA!  ":"")+months[issue.steps/25%12]+" "+std::to_string(year);
        auto price=String(377+(issue.title%3)*5+(year<1920?0:year<1960?1:year<2000?2:year<2050?3:4));
        for (int y:{24,39}) d->AddRectFilled({p.x+8,p.y+y},{p.x+531,p.y+y+1},shade);
        d->AddText({p.x+9,p.y+25},ink,date.c_str());
        d->AddText({p.x+530-ImGui::CalcTextSize(price).x,p.y+25},ink,price);
        ImGui::SetCursorPos({10,8});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
        bool close=ImGui::Button("X",{17,16});
        ImGui::PopStyleVar();
        if (article<0 && (SDL_GetTicks()>=expires || ImGui::IsKeyPressed(ImGuiKey_Escape))) close=true;
        bool extra=issue.stories.size()==7;
        struct Slot { int x,y,w,h; };
        Slot boxes[]={{8,40,523,37},{8,77,173,extra?231:334},{357,77,173,extra?231:334},
                      {183,190,86,221},{270,190,84,221},{8,309,173,102},{357,309,173,102}};
        if (issue.stories.empty()) centered(String(366),60,15);
        for (int i=0;i<int(issue.stories.size()) && i<7;++i) {
            auto [x,y,w,h]=boxes[i];
            auto& story=issue.stories[i];
            ImGui::SetCursorPos({float(x),float(y)});
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("article",{float(w),float(h)})) article=i;
            ImGui::PopID();
            if (!i) {
                centered(story.headline,45,25);
                ImGui::SetCursorPos({183,77});
                if (ImGui::InvisibleButton("photo",{171,111})) article=0;
                if (photo) Blit(photo.get(),{p.x+(539-photo->w)/2,p.y+77},0,photo->w,photo->h);
                continue;
            }
            auto pos=ImVec2{p.x+x,p.y+y};
            if (ImGui::IsItemActive()) d->AddRectFilled(pos,{pos.x+w,pos.y+h},IM_COL32(185,185,185,255));
            std::string heading=i==5?std::string(String(347+issue.weather))+"\n":
                                i==6?std::string(String(354+issue.editorial))+"\n":"";
            heading+=story.headline;
            int top=0;
            const char* line=heading.c_str();
            auto end=line+heading.size();
            while (line<end && top<h/2) {
                auto next=font->CalcWordWrapPosition(13,line,end,float(w));
                auto stop=std::find(line,next,'\n');
                if (stop==line) { ++line; continue; }
                float left=(w-ImGui::CalcTextSize(line,stop).x)/2;
                d->AddText({pos.x+left,pos.y+top},ink,line,stop);
                line=stop;
                while (line<end && (*line==' ' || *line=='\n')) ++line;
                top+=15;
            }
            unsigned seed=story.entry+i;
            int columns=i==3 || i==4?1:2;
            for (int col=0;col<columns;++col) {
                float left=pos.x+col*w/columns+2;
                int width=w/columns-5;
                for (int row=top+3;row+3<h;row+=3) {
                    seed=1664525u*seed+1013904223u;
                    int trim=(seed>>28)==0?width/3:(seed>>24)%7;
                    int gray=55+(seed>>16)%90;
                    d->AddRectFilled({left,pos.y+row},{left+width-trim,pos.y+row+2},IM_COL32(gray,gray,gray,255));
                }
            }
        }
        if (article>=0) ReadArticle();
        ImGui::PopFont();
        return close;
    }
};
}
