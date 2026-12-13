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
    static constexpr const char* names[]={"Property Taxes","City Ordinances","Bond Payments",
        "Police Department","Fire Department","Health & Welfare","Education","Transit Authority"};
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

    void Ordinances()
    {
        constexpr const char* groups[]={"Finance","Safety & Health","Education","Promotion","Other"};
        constexpr const char* options[]={"1% Sales Tax","1% Income Tax","Legalized Gambling","Parking Fines",
            "Volunteer Fire Dept.","Public Smoking Ban","Free Clinics","Junior Sports",
            "Pro-Reading Campaign","Anti-Drug Campaign","CPR Training","Neighborhood Watch",
            "Tourist Advertising","Business Advertising","City Beautification","Annual Carnival",
            "Energy Conservation","Nuclear Free Zone","Homeless Shelter","Pollution Controls"};
        const auto& s=draft->State();
        unsigned mask=s.settings.policies&0xfffff;
        if (ImGui::BeginTable("policies",2,ImGuiTableFlags_Borders|ImGuiTableFlags_SizingStretchSame)) {
            for (int g=0;g<5;++g) {
                ImGui::TableNextColumn();
                ImGui::SeparatorText(groups[g]);
                for (int i=g*4;i<g*4+4;++i) {
                    if (ImGui::CheckboxFlags(options[i],&mask,1u<<i)) draft->SetPolicies(mask);
                    ImGui::SameLine(217);
                    ImGui::Text("%d",(mask&(1u<<i))?sim::OrdinanceAmount(s,i)/75:0);
                }
            }
            ImGui::EndTable();
        }
    }

    void Ledger()
    {
        const auto& s=draft->State();
        constexpr const char* accounts[]={"Residents","Commerce","Industry","Ordinances","Bonds",
            "Police","Fire","Health","Schools","Colleges","Road","Highway","Bridge","Rail","Subway","Tunnel"};
        if (book==2) {
            ImGui::Text("Outstanding bonds  %u     Bank rate  %d%%     Next bond  %d%%",unsigned(s.bondCount),
                        draft->NextRate()-1,draft->NextRate());
            ImGui::Text("City value  $%u",draft->CreditBaseValue());
            ImGui::BeginDisabled(!draft->CanIssue());
            if (ImGui::Button("Issue Bond")) draft->Issue();
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(!s.bondCount);
            if (ImGui::Button("Repay Bond")) draft->Repay();
            ImGui::EndDisabled();
            if (ImGui::TreeNode("Show Bonds")) {
                for (unsigned i=0;i<s.bondCount && i<s.bondInterestRates.size();++i)
                    ImGui::Text("%u     $10,000     %d%%",i+1,int(s.bondInterestRates[i]));
                ImGui::TreePop();
            }
        } else {
            for (int i=start[book];i<start[book+1];++i) {
                int rate=s.accounts[i].rate;
                if (ImGui::SliderInt(accounts[i],&rate,0,i<3?20:100,"%d%%")) draft->SetRate(i,rate);
            }
        }
        if (ImGui::BeginTable("month",1+start[book+1]-start[book],ImGuiTableFlags_Borders|ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableSetupColumn("Month");
            for (int i=start[book];i<start[book+1];++i) ImGui::TableSetupColumn(accounts[i]);
            ImGui::TableHeadersRow();
            for (int m=0;m<12;++m) {
                ImGui::TableNextColumn(); ImGui::Text("%02d",m+1);
                for (int i=start[book];i<start[book+1];++i) {
                    auto& a=s.accounts[i];
                    ImGui::TableNextColumn();
                    ImGui::Text("%d",int(a.amountHistory[m]));
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Rate %d",int(a.rateHistory[m]));
                }
            }
            ImGui::EndTable();
        }
    }

    void Draw(City& city)
    {
        const auto& s=draft->State();
        auto date=city.session.Calendar();
        if (callbackMonth>=0) date.month=unsigned(callbackMonth);
        ImGui::Text("%s      %u Budget      %s",city.session.City().name.c_str(),date.year,
                    ui::StatusSnapshot::Read(&city.session).Date().c_str());
        if (book>=0) {
            ImGui::SeparatorText(names[book]);
            if (book==1) Ordinances(); else Ledger();
            if (!standalone && ImGui::Button("Back to Budget")) book=-1;
            return;
        }
        auto factors=sim::OriginalSettlementFactors();
        if (!factors) return;
        if (ImGui::BeginTable("budget",5,ImGuiTableFlags_Borders|ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableSetupColumn("Department",ImGuiTableColumnFlags_WidthFixed,143);
            ImGui::TableSetupColumn("Rate",ImGuiTableColumnFlags_WidthFixed,130);
            ImGui::TableSetupColumn("To Date");
            ImGui::TableSetupColumn("Year End");
            ImGui::TableSetupColumn("Review",ImGuiTableColumnFlags_WidthFixed,78);
            ImGui::TableHeadersRow();
            for (int row=0;row<8;++row) {
                ImGui::PushID(row);
                ImGui::TableNextColumn(); ImGui::TextUnformatted(names[row]);
                ImGui::TableNextColumn();
                int count=start[row+1]-start[row];
                if (row!=1 && row!=2) {
                    int rate=0;
                    for (int i=start[row];i<start[row+1];++i) rate+=s.accounts[i].rate;
                    rate=(rate+count/2)/count;
                    ImGui::SetNextItemWidth(-1);
                    if (ImGui::SliderInt("##rate",&rate,0,row?100:20,"%d%%"))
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
                ImGui::TableNextColumn(); ImGui::Text("$%lld",accrued/12);
                ImGui::TableNextColumn(); ImGui::Text("$%lld",projected/12);
                ImGui::TableNextColumn();
                if (Review(0)) book=row;
                ImGui::SameLine();
                if (Review(1)) Advise(row);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if (adviser>=0) {
            if (!ImGui::IsPopupOpen("##advisor")) ImGui::OpenPopup("##advisor");
            ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
            ImGui::SetNextWindowSize({310,0});
            if (ImGui::BeginPopupModal("##advisor",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize)) {
                const char* message=Advice(adviser);
                ImGui::BeginGroup();
                if (portrait) {
                    Blit(portrait.get(),ImGui::GetCursorScreenPos(),0,portrait->w,portrait->h);
                    ImGui::Dummy({float(portrait->w),float(portrait->h)});
                }
                if (ImGui::Button("OK",{90,24}) || ImGui::IsKeyPressed(ImGuiKey_Enter) ||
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
        const char* labels[]={"To Date","Year End Estimate","Current Funds","End of Year Funds"};
        auto origin=ImGui::GetCursorScreenPos();
        auto* draw=ImGui::GetWindowDrawList();
        draw->AddRectFilled(origin,{origin.x+635,origin.y+42},white);
        Edge(origin,635,42,true);
        for (int i=0;i<4;++i) {
            float x=origin.x+6+(i/2)*316,y=origin.y+5+(i%2)*18;
            auto amount=money(values[i]);
            draw->AddText({x,y},ink,labels[i]);
            draw->AddText({x+300-ImGui::CalcTextSize(amount.c_str()).x,y},
                          i==0?navy:i==1?IM_COL32(210,0,0,255):ink,amount.c_str());
        }
        ImGui::Dummy({635,42});
    }
};
}
