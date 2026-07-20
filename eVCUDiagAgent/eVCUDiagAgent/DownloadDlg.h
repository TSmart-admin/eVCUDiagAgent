#pragma once
#include "afxdialogex.h"

#include <afxmt.h> // MFC mutex support
#include <memory> // For std::shared_ptr
#include <vector>
#include <map>
#include <atlconv.h>
#include <string>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <cstdint>
#include <algorithm>
#include <array>

//blee@260629 1V04
#include "ProgressCtrlx.h"

//blee@260629 1V04
#define FW_PFLASH_BASE       0x00000000UL
#define FW_PFLASH_END        0x0017FFFFUL

#define FW_DOWNLOAD_ALIGN		0x400UL
#define FW_DOWNLOAD_FLUSH_SIZE	0x10000UL

#define FW_CALIB_ADDR	0x00170000UL
#define FW_CALIB_SIZE	0x0000E000UL//0x00008000UL
#define FW_CALIB_END_ADDR	(FW_CALIB_ADDR + FW_CALIB_SIZE - 1)

#define FW_CAL_TBL_ADDR	0x00160000UL
#define FW_CAL_TBL_SIZE	0x00008000UL
#define FW_CAL_TBL_END_ADDR	(FW_CAL_TBL_ADDR + FW_CAL_TBL_SIZE - 1)

#define FW_APP_ADDR		0x00010000UL
#define FW_APP_SIZE		0x00060000UL
#define FW_APP_END_ADDR		(FW_APP_ADDR + FW_APP_SIZE - 1)
//End of (blee@260629 1V04)

// CDownloadDlg dialog

class CeVCUDiagAgentDlg;   // forward declaration

class CDownloadDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CDownloadDlg)

public:
	CDownloadDlg(CWnd* pParent = nullptr);   // standard constructor
	virtual ~CDownloadDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DOWNLOAD_DLG };
#endif

public:
	CeVCUDiagAgentDlg* m_pMainDlg;
	void UpdateProgress(int percent);

//blee@260629 1V04
	void UpdateStatText(const CString& text);

private:
	struct HexRecord 
	{
		char type; //'D' - data, 'A' - address
		uint32_t address;
		uint8_t data[256];
		uint8_t length;
	};

	std::vector<HexRecord> m_xParsedHexRecord;
	DWORD m_dwInitAddrVal;
	BOOL m_bIsInitAddr;
	bool m_bLoadResult;

//blee@260629 1V04
	uint32_t m_downloadMtaBlockSize = FW_DOWNLOAD_ALIGN;        
	uint32_t m_downloadFlashFlushBoundary = FW_DOWNLOAD_FLUSH_SIZE; 
//End of (blee@260629 1V04)

private:
//blee@260629 1V04
//DEL	bool prvLoadHexFile(const CString& filePath);
	void prvbuildDownloadQueueFromHex();

//blee@260629 1V04
	struct FirmwareDataRecord
	{
		uint32_t address = 0;
		std::vector<uint8_t> data;
	};

	struct FlashDownloadJob
	{
		CString  name;
		uint32_t eraseAddress;
		uint32_t eraseSize;
		uint32_t downloadStart;
		uint32_t downloadEnd;
		bool  useLinear4kMta;
	};

	struct FirmwareChunk
	{
		uint32_t address = 0;
		std::vector<uint8_t> data;
	};

	std::vector<FirmwareDataRecord> m_xFirmwareRecords;
	std::vector<uint8_t> m_xFlashImage;
	uint32_t m_dwImageBase = 0;
	uint32_t m_dwImageSize = 0;

	std::vector<FirmwareChunk> BuildChunksForRange(uint32_t start, uint32_t end);
	bool BuildLinearImageForRange(uint32_t start, uint32_t end, std::vector<uint8_t>& outImage);
	void BuildIncaStyleDownloadQueue();
	void QueueIncaJob(const FlashDownloadJob& job);
	void QueueProgramLinear(uint32_t baseAddress, const std::vector<uint8_t>& image);

	uint32_t FindMaxAddressInRange(uint32_t start, uint32_t end, bool& found);
	uint32_t GetAlignedDownloadEnd(uint32_t start, uint32_t limitEnd, uint32_t align);

	bool BuildImageFromRecords(const std::vector<FirmwareDataRecord>& records, std::vector<uint8_t>& outImage, uint32_t& outBaseAddr, uint32_t& outImageSize);
	bool ParseIntelHex(const CString& filePath, std::vector<FirmwareDataRecord>& outRecords);
	bool ParseSrec(const CString& filePath, std::vector<FirmwareDataRecord>& outRecords);
	bool LoadFirmwareToBinaryImage(const CString& filePath, std::vector<uint8_t>& outImage, uint32_t& outBaseAddr, uint32_t& outImageSize);

	void SaveDownloadBlockSettings();
	void LoadDownloadBlockSettings();

	uint32_t AlignUp(uint32_t value, uint32_t align) { return (value + align - 1) & ~(align - 1); }
	uint32_t AlignDown(uint32_t value, uint32_t align) { return value & ~(align - 1); }

	bool ParseUint32FromEdit(CEdit& edit, uint32_t& outValue)
	{
		CString text;
		edit.GetWindowText(text);
		text.Trim();

		if (text.IsEmpty())
			return false;

		wchar_t* endPtr = nullptr;

		unsigned long value = 0;

		if (text.GetLength() > 2 &&
			text[0] == L'0' &&
			(text[1] == L'x' || text[1] == L'X'))
		{
			value = wcstoul(text, &endPtr, 16);
		}
		else
		{
			value = wcstoul(text, &endPtr, 10);
		}

		if (endPtr == text.GetString() || *endPtr != L'\0')
			return false;

		outValue = static_cast<uint32_t>(value);
		return true;
	}
//End of (blee@260629 1V04)

protected:
	DWORD m_dwTxId;
	DWORD m_dwRxId;
	DWORD m_dwStationId;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
	virtual void PostNcDestroy();
public:
	afx_msg void OnClose();
	afx_msg void OnBnClickedButtonLoad();
	afx_msg void OnBnClickedButtonReload();
	afx_msg void OnBnClickedButtonDownload();
//blee@260629 1V04
//del	CProgressCtrl m_progressDownload;
	CProgressCtrlX m_progressDownload;
	afx_msg void OnNMCustomdrawProgressDownload(NMHDR* pNMHDR, LRESULT* pResult);
	CString m_strTxId;
	afx_msg void OnEnChangeEditTxId();
	CString m_strRxId;
	afx_msg void OnEnChangeEditRxId();
	CString m_strStationId;
	afx_msg void OnEnChangeEditRxId2();
	virtual BOOL OnInitDialog();
	CStatic m_progressText;
	afx_msg void OnStnClickedStaticProgressText();
//blee@260629 1V04
	afx_msg void OnBnClickedButtonStop();
	afx_msg void OnBnClickedOk();
	CStatic m_statText;
	afx_msg void OnStnClickedStaticStatText();
	CEdit m_editMtaBlockSize;
	afx_msg void OnEnChangeEditMtaBlockSize();
	CEdit m_editFlashFlushBoundary;
	afx_msg void OnEnChangeEditFlashFlushBoundary();
	CButton m_checkCustomDownloadBlock;
	afx_msg void OnBnClickedCheckCustomDownloadBlock();
	BOOL m_bUseCustomDownloadBlock;
//End of (blee@260629 1V04)
};
