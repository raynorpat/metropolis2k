#pragma once

#include <afxwin.h>

// City document (Task 2: CSimcityDoc bases CDocument). The city model and file
// loader arrive in Task 5; Task 9 creates it through the document templates.
class CSimcityDoc : public CDocument
{
    DECLARE_DYNCREATE(CSimcityDoc)

public:
    CSimcityDoc() = default;
    ~CSimcityDoc() override = default;

protected:
    DECLARE_MESSAGE_MAP()
};
