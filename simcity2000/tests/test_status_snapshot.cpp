#include "ui/StatusSnapshot.h"
#include <cstdio>

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "StatusSnapshot line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main()
{
    using namespace sc2k::ui;
    CHECK(StatusSnapshot::Read(nullptr).Text().empty());
    StatusSnapshot city{1982, 0, 123456, -5000, {2000, -1000, 0}, false};
    CHECK(city.Text() == "Jan 1982    Population 123,456    Funds -$5,000    R +2000   C -1000   I 0");
    CHECK(city.BarHeight(0,24) == 24 && city.BarHeight(1,24) == -12 && city.BarHeight(2,24) == 0);
    city.month = 1;
    city.paused = true;
    city.population = UINT32_MAX;
    city.funds = INT32_MIN;
    city.demand = {-32768,32767,-83};
    CHECK(city.Text() == "*PAUSED*    Feb 1982    Population 4,294,967,295    Funds -$2,147,483,648    R -32768   C +32767   I -83");
    CHECK(city.BarHeight(0,24) == -24 && city.BarHeight(1,24) == 24 && city.BarHeight(2,24) == 0);
    city.month = 11;
    city.funds = 0;
    city.population = 0;
    city.paused = false;
    CHECK(city.Text().find("Dec 1982    Population 0    Funds $0") == 0);
    city.month = 12;
    CHECK(city.Text().empty());
    return 0;
}
