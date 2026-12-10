#include "SimcityDoc.h"
#include "SimcityApp.h"
#include "data/CityFile.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CSimcityDoc, CDocument)

BEGIN_MESSAGE_MAP(CSimcityDoc, CDocument)
END_MESSAGE_MAP()

BOOL CSimcityDoc::OnOpenDocument(LPCTSTR path)
{
    auto loaded = sc2k::data::CityFile::Load(std::filesystem::path(path));
    if (!loaded) {
        CString message;
        message.Format("Unable to load %s\n\n%s", path, loaded.error.Format().c_str());
        theApp.ReportFailure(message);
        return FALSE;
    }
    city_ = std::move(loaded.city);
    ready_ = true;
    SetModifiedFlag(FALSE);
    return TRUE;
}

void CSimcityDoc::DeleteContents()
{
    ready_ = false;
    city_ = {};
    CDocument::DeleteContents();
}
