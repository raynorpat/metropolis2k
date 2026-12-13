#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

class CSimcityDoc;
namespace sc2k::sim { struct TransportDrag; }
void EditSign(CSimcityDoc&,int,int);
void NameTeam(CSimcityDoc&,int,int);
bool ConfirmTransport(CSimcityDoc&,sc2k::sim::TransportDrag&);
bool CheckLandUseDialog(CSimcityDoc&);
bool CheckCityDialogs(CSimcityDoc&);

#endif // WIN32 && SIMCITY2K_WIN32_MFC
