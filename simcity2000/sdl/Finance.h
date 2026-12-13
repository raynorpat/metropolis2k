#pragma once
#include "Classic.h"
#include "City.h"
#include "sim/Budget.h"
#include "sim/MonthlyLedger.h"

namespace sc2k::sdl {
struct Finance {
    std::unique_ptr<sim::BudgetDraft> draft;
    Surface buttons[2][3]={
        {ControlBitmap("BOOKU.bmp"),ControlBitmap("BOOKD.bmp"),ControlBitmap("BOOKF.bmp")},
        {ControlBitmap("ADVICEU.bmp"),ControlBitmap("ADVICED.bmp"),ControlBitmap("ADVICEF.bmp")}
    };

    bool Review(int kind)
    {
        const char* label=kind?"Advice":"Book";
        auto p=ImGui::GetCursorScreenPos();
        bool hit=ImGui::InvisibleButton(label,{32,25},ImGuiButtonFlags_EnableNav);
        auto& image=buttons[kind][ImGui::IsItemActive()?1:ImGui::IsItemFocused()?2:0];
        if (image) Blit(image.get(),p,0,image->w,image->h);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s",label);
        return hit;
    }

    Surface portrait{nullptr,SDL_DestroySurface};
    int book=-1,adviser=-1,callbackMonth=-1;
    bool standalone=false;
    static constexpr int start[]={0,3,4,5,6,7,8,10,16};

    void Advise(int row)
    {
        adviser=row==0?0:row==1?7:row-1;
        constexpr int portraits[]={197,199,200,201,202,203,204,198};
        portrait=ControlBitmap((std::to_string(portraits[adviser])+".bmp").c_str());
    }

    void Open(City& city,bool ordinances)
    {
        draft=std::make_unique<sim::BudgetDraft>(city.session.State());
        callbackMonth=-1;
        standalone=ordinances;
        book=ordinances?1:-1;
        adviser=-1;
    }

    const char* Advice(int group)
    {
        const auto& s=draft->State();
        unsigned advice=294;
        const auto& a=s.accounts;
        // 00414F30 dispatches taxes, ordinances, bonds and the service departments.
        const auto pop=s.census.population;
        const auto& demand=s.census.demand;
        const auto policies=s.settings.policies;
        const auto crime=s.graphHistory[7][0];
        const auto capacity=[&](int tile,int scale,int size,int account) {
            return 1LL*s.buildingTileCounts[tile]*scale/size*a[account].rate;
        };
        switch (group) {
        case 0: {
            const int total=demand[0]+demand[1]+demand[2];
            if (total < -666) advice=305;
            else if (unsigned(s.treasury)<pop) advice=total>666?306:307;
            break;
        }
        case 1:
            if (s.treasury < -1000) advice=295;
            else if (s.treasury<0) advice=298;
            else if (draft->NextRate()+25000LL*s.bondCount/(1LL+draft->CreditBaseValue())<4) advice=296;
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
        return String(advice);
    }

    static void Amount(long long amount,float width=54)
    {
        auto pos=ImGui::GetCursorScreenPos();
        Edge(pos,width,20,true);
        auto str=std::to_string(amount);
        ImGui::GetWindowDrawList()->AddText({pos.x+width-4-ImGui::CalcTextSize(str.c_str()).x,pos.y+3},ink,str.c_str());
        ImGui::Dummy({width,20});
    }

    void Ordinances(int month)
    {
        constexpr const char* groups[]={"Finance","Safety & Health","Education","Promotional","Other"};
        constexpr const char* options[]={"1% Sales Tax","1% Income Tax","Legalized Gambling","Parking Fines",
            "Volunteer Fire Dept.","Public Smoking Ban","Free Clinics","Junior Sports",
            "Pro-Reading Campaign","Anti-Drug Campaign","CPR Training","Neighborhood Watch",
            "Tourist Advertising","Business Advertising","City Beautification","Annual Carnival",
            "Energy Conservation","Nuclear Free Zone","Homeless Shelter","Pollution Controls"};
        const auto& s=draft->State();
        unsigned mask=s.settings.policies&0xfffff;
        long long total=0,sums[5]{};
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{2,1});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{4,1});
        if (ImGui::BeginTable("policies",2,ImGuiTableFlags_SizingStretchSame)) {
            for (int g=0;g<5;++g) {
                ImGui::TableNextColumn();
                auto box=ImGui::GetCursorScreenPos();
                auto* draw=ImGui::GetWindowDrawList();
                Edge({box.x,box.y+7},226,102,true);
                draw->AddRectFilled({box.x+7,box.y},{box.x+14+ImGui::CalcTextSize(groups[g]).x,box.y+14},face);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX()+10);
                ImGui::TextUnformatted(groups[g]);
                ImGui::Spacing();
                for (int i=g*4;i<g*4+4;++i) {
                    ImGui::PushID(i);
                    ImGui::AlignTextToFramePadding();
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX()+6);
                    ImGui::TextUnformatted(options[i]);
                    ImGui::SameLine(146);
                    if (ImGui::CheckboxFlags("##policy",&mask,1u<<i)) draft->SetPolicies(mask);
                    ImGui::SameLine(167);
                    int cost=(mask&(1u<<i))?sim::OrdinanceAmount(s,i):0;
                    sums[g]+=cost;
                    Amount(cost/75,50);
                    ImGui::PopID();
                }
                total+=sums[g];
            }
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Estimated Annual Cost");
            for (int g=0;g<5;++g) {
                ImGui::TextUnformatted(groups[g]); ImGui::SameLine(131);
                Amount(sums[g]/75,81);
            }
            ImGui::EndTable();
        }
        ImGui::PopStyleVar(2);
        long long accrued=s.accounts[3].accrual;
        ImGui::TextUnformatted("YTD Total $"); ImGui::SameLine();
        Amount(accrued/900,80); ImGui::SameLine(230);
        ImGui::TextUnformatted("Estimated Total $"); ImGui::SameLine();
        Amount((s.settlementLatch?12*total:accrued+(11-month)*total)/900,80);
    }

    void Rate(int& value,int limit)
    {
        auto p=ImGui::GetCursorScreenPos();
        ImGui::SetNextItemWidth(36);
        ImGui::InputInt("##amount",&value,0,0);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
        for (int i=0;i<2;++i) {
            ImGui::SetCursorScreenPos({p.x+37,p.y+i*11});
            if (ImGui::InvisibleButton(i?"down":"up",{15,11})) value+=i?-1:1;
            auto a=ImGui::GetItemRectMin();
            Edge(a,15,11,ImGui::IsItemActive());
            float h=i?3:7;
            ImGui::GetWindowDrawList()->AddTriangleFilled({a.x+4,a.y+h},{a.x+11,a.y+h},{a.x+7,a.y+10-h},ink);
        }
        ImGui::PopStyleVar();
        value=std::clamp(value,0,limit);
        ImGui::SetCursorScreenPos({p.x+55,p.y+3});
        ImGui::TextUnformatted("%");
    }

    std::unique_ptr<sim::BudgetDraft> beforeBook;
    int bondAction=0;

    void BondControls()
    {
        const auto& s=draft->State();
        constexpr const char* labels[]={"Show Bonds","Issue Bond","Repay Bond"};
        for (int i=0;i<3;++i) {
            ImGui::BeginDisabled((i==1 && !draft->CanIssue()) || (i==2 && (!s.bondCount || s.treasury<10000)));
            auto pos=ImGui::GetCursorScreenPos();
            bool hit=ImGui::Button(labels[i],{95,26});
            Edge(pos,95,26,ImGui::IsItemActive());
            if (hit) {
                bondAction=i;
                ImGui::OpenPopup("Bonds");
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
        }
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        if (ImGui::BeginPopupModal("Bonds",nullptr,ImGuiWindowFlags_AlwaysAutoResize)) {
            if (!bondAction) {
                ImGui::Text("Outstanding bonds  %u     Bank rate  %d%%",unsigned(s.bondCount),draft->NextRate()-1);
                ImGui::Text("City value  $%u     Next bond  %d%%",draft->CreditBaseValue(),draft->NextRate());
                for (unsigned i=0;i<s.bondCount && i<s.bondInterestRates.size();++i)
                    ImGui::Text("%u     $10,000     %d%%",i+1,int(s.bondInterestRates[i]));
            } else {
                bool issue=bondAction==1;
                ImGui::Text(issue?"Current Rates are %d%%":"Oldest Bond Rate is %d%%",
                            issue?draft->NextRate():int(s.bondInterestRates[0]));
                ImGui::TextUnformatted(issue?"Do You Want to Issue the Bond?":"Do You Want to Repay the Bond?");
                if (ImGui::Button("Yes")) {
                    if (issue) draft->Issue(); else draft->Repay();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
            }
            if (ImGui::Button(bondAction?"No":"OK") || ImGui::IsKeyPressed(ImGuiKey_Escape))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }

    void Ledger(int month)
    {
        const auto factors=sim::OriginalSettlementFactors();
        if (!factors) return;
        constexpr const char* accounts[]={"Residents","Commerce","Industry","Ordinances","Bond",
            "Police","Fire","Health","Schools","Colleges","Road","Hwy","Brdg.","Rail","Sub.","Tunnel"};
        constexpr const char* months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
        int first=start[book],count=start[book+1]-first;
        int columns=count==1?5:8;
        auto p=ImGui::GetCursorScreenPos();
        auto w=ImGui::GetContentRegionAvail().x;
        float row=book==7?21:19;
        ImGui::Dummy({w,31+12*row});
        Edge({p.x,p.y+25},w,12*row+4,true);
        auto cell=[&](float col,float y,const std::string& text,ImU32 color=ink) {
            float x=(col+.5f)*w/columns-ImGui::CalcTextSize(text.c_str()).x/2;
            ImGui::GetWindowDrawList()->AddText({p.x+x,p.y+y},color,text.c_str());
        };
        ImGui::PushFont(ledgerFont,14);
        cell(0,4,"Month");
        cell(columns-1,4,"Total");
        for (int i=0;i<count;++i) {
            int stride=book==0?2:book==7?1:3;
            cell(1+i*stride+(book==0?.5f:0.f),4,accounts[first+i]);
            if (stride==3) { cell(2+i*3,4,"Rate%"); cell(3+i*3,4,"Cost$"); }
        }
        ImGui::PopFont();
        ImGui::PushFont(ledgerFont,book==7?17:15);
        long long running=0;
        auto& state=draft->State();
        for (int m=0;m<12;++m) {
            ImU32 color=m<=month?IM_COL32(0,0,210,255):IM_COL32(223,0,0,255);
            int column=0;
            auto add=[&](const std::string& value){cell(column++,29+m*row,value,color);};
            add(months[m]);
            for (int i=first;i<first+count;++i) {
                const auto& a=state.accounts[i];
                auto amount=a.amountHistory[m],rate=a.rateHistory[m];
                int factor=(*factors)[i];
                long long cost=factor?1LL*amount*rate/factor/12:0;
                running+=cost;
                if (book!=0 && book!=7) add(std::to_string(amount));
                if (book!=7) add(std::to_string(rate)+"%");
                add(std::to_string(cost));
            }
            add(std::to_string(running));
        }
        ImGui::PopFont();
        if (book==2) BondControls();
        else if (count>1) {
            constexpr const char* controls[]={"Res","Com","Ind","","","","","","School","College",
                                              "Road","Hiway","Bridge","Rail","Sub","Tunnel"};
            auto base=ImGui::GetCursorScreenPos();
            for (int i=0;i<count;++i) {
                int account=first+i;
                ImGui::PushID(account);
                ImVec2 pos{base.x+(i%3)*130,base.y+(i/3)*32};
                ImGui::SetCursorScreenPos(pos);
                ImGui::TextUnformatted(controls[account]);
                ImGui::SetCursorScreenPos({pos.x+50,pos.y});
                int rate=state.accounts[account].rate;
                Rate(rate,account<3?20:100);
                if (rate!=state.accounts[account].rate) draft->SetRate(account,rate);
                ImGui::PopID();
            }
            ImGui::SetCursorScreenPos({base.x+w-64,base.y});
        }
    }

    void OpenBook(int row)
    {
        beforeBook=std::make_unique<sim::BudgetDraft>(draft->Fork());
        book=row;
    }

    void BookDialog(int month)
    {
        if (!ImGui::IsPopupOpen("##book")) ImGui::OpenPopup("##book");
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        float width=book==0?494:book==1?486:book==6?530:book==7?474:396;
        ImGui::SetNextWindowSize({width,0});
        if (ImGui::BeginPopupModal("##book",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize)) {
            bool bonds=ImGui::IsPopupOpen("Bonds");
            if (book==1) Ordinances(month); else Ledger(month);
            auto pos=ImGui::GetCursorScreenPos();
            bool accept=ImGui::Button("OK",{60,26});
            Edge(pos,60,26,ImGui::IsItemActive());
            if (accept) {
                beforeBook.reset();
                book=-1;
                ImGui::CloseCurrentPopup();
            } else if (!bonds && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                draft=std::move(beforeBook);
                book=-1;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    void Draw(City& city)
    {
        const auto& s=draft->State();
        auto date=city.session.Calendar();
        if (callbackMonth>=0) date.month=unsigned(callbackMonth);
        if (standalone) { Ordinances(date.month); return; }
        auto factors=sim::OriginalSettlementFactors();
        if (!factors) return;
        constexpr const char* labels[]={"Property","City Ordinances","Bond","Police","Fire","Health & Welfare","Education","Transit"};
        constexpr const char* months[]={"January","February","March","April","May","June","July","August",
                                         "September","October","November","December"};
        auto p=ImGui::GetCursorScreenPos();
        auto at=[&](float x,float y){ ImGui::SetCursorScreenPos({p.x+x,p.y+y}); };
        Edge(p,151,52,true);
        at(4,4);
        ImGui::Text("%s\n%u Budget\n%s %u",city.session.City().name.c_str(),date.year,months[date.month%12],date.year);
        at(183,12); ImGui::Text("%u\nTo Date\nExpense",date.year);
        at(244,12); ImGui::Text("%u\nYear End\nEstimate",date.year);
        for (int row=0;row<8;++row) {
            ImGui::PushID(row);
            float y=62+32*row;
            at(0,y+4); ImGui::TextUnformatted(labels[row]);
            int count=start[row+1]-start[row];
            if (row!=1 && row!=2) {
                int rate=0;
                for (int i=start[row];i<start[row+1];++i) rate+=s.accounts[i].rate;
                rate=(rate+count/2)/count;
                int previous=rate;
                at(108,y);
                Rate(rate,row?100:20);
                if (previous!=rate)
                    for (int i=start[row];i<start[row+1];++i) draft->SetRate(i,rate);
            }
            long long accrued=0,projected=0;
            for (int i=start[row];i<start[row+1];++i) {
                const auto& a=s.accounts[i];
                const auto factor=(*factors)[i];
                if (!factor) continue;
                const std::uint32_t product=std::uint32_t(a.amount)*std::uint32_t(a.rate);
                const auto annual=s.settlementLatch ? product*12 : product*(11-date.month)+a.accrual;
                accrued+=std::int64_t(a.accrual)/factor;
                projected+=std::int64_t(std::int32_t(annual))/factor;
            }
            at(183,y); Amount(accrued/12);
            at(244,y); Amount(projected/12);
            at(306,y); if (Review(0)) OpenBook(row);
            at(340,y); if (Review(1)) Advise(row);
            ImGui::PopID();
        }
        at(0,320);
        if (adviser>=0) {
            if (!ImGui::IsPopupOpen("##advisor")) ImGui::OpenPopup("##advisor");
            ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
            ImGui::SetNextWindowSize({296,0});
            if (ImGui::BeginPopupModal("##advisor",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize)) {
                const char* message=Advice(adviser);
                ImGui::BeginGroup();
                if (portrait) {
                    auto pos=ImGui::GetCursorScreenPos();
                    ImGui::GetWindowDrawList()->AddRectFilled(pos,{pos.x+98,pos.y+98},ink);
                    Blit(portrait.get(),{pos.x+(98-portrait->w)/2,pos.y+(98-portrait->h)/2},0,portrait->w,portrait->h);
                    ImGui::Dummy({98,98});
                }
                if (ImGui::Button("OK",{98,26}) || ImGui::IsKeyPressed(ImGuiKey_Enter) ||
                    ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                    adviser=-1;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndGroup();
                ImGui::SameLine();
                ImGui::TextWrapped("%s",message);
                ImGui::EndPopup();
            }
        }
        auto estimate=draft->Forecast(date.month);
        auto money=[](long long value) {
            auto text=std::to_string(value);
            for (int i=int(text.size())-3;i>(value<0);i-=3) text.insert(i,",");
            return "$"+text;
        };
        long long funds=s.treasury;
        const long long values[]={estimate.accrued,estimate.projected,funds,funds+estimate.projected};
        const char* summary[]={"Year to Date Cashflow $","Estimated Cashflow $","Current Funds $","End of Year Funds $"};
        auto* draw=ImGui::GetWindowDrawList();
        for (int i=0;i<4;++i) {
            float y=320+16*i+(i==3?7:0);
            draw->AddText({p.x+154-ImGui::CalcTextSize(summary[i]).x,p.y+y+2},ink,summary[i]);
            auto amount=money(values[i]);
            draw->AddRectFilled({p.x+160,p.y+y},{p.x+301,p.y+y+16},white);
            draw->AddText({p.x+297-ImGui::CalcTextSize(amount.c_str()).x,p.y+y+2},
                          i==0?navy:i==1?IM_COL32(210,0,0,255):ink,amount.c_str());
        }
        Edge({p.x+160,p.y+320},141,48,true);
        Edge({p.x+160,p.y+375},141,16,true);
        ImGui::Dummy({374,72});
        if (book>=0) BookDialog(date.month);
    }
};
}
