#pragma once
class CSimcityDoc;
namespace sc2k::sim { struct TransportDrag; }
void EditSign(CSimcityDoc&,int,int);
void NameTeam(CSimcityDoc&,int,int);
bool ConfirmTransport(CSimcityDoc&,sc2k::sim::TransportDrag&);
bool CheckLandUseDialog(CSimcityDoc&);
bool CheckCityDialogs(CSimcityDoc&);
