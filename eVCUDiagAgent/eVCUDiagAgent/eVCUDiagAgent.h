
// eVCUDiagAgent.h : main header file for the PROJECT_NAME application
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'pch.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols

#define _E_VERSION_	"1.03"

#define _E_Default_CanTxId	0x6B1
#define _E_Default_CanRxId	0x6C1
#define _E_Default_CCP_StationID	0x0000

// CeVCUDiagAgentApp:
// See eVCUDiagAgent.cpp for the implementation of this class
//

class CeVCUDiagAgentApp : public CWinApp
{
public:
	CeVCUDiagAgentApp();

// Overrides
public:
	virtual BOOL InitInstance();

// Implementation

	DECLARE_MESSAGE_MAP()
};

extern CeVCUDiagAgentApp theApp;
