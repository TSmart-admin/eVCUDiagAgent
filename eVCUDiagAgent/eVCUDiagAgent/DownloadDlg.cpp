// DownloadDlg.cpp : implementation file
//

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "eVCUDiagAgentDlg.h"
#include "afxdialogex.h"
#include "DownloadDlg.h"
#include "util.h"


// CDownloadDlg dialog

IMPLEMENT_DYNAMIC(CDownloadDlg, CDialogEx)

CDownloadDlg::CDownloadDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_DOWNLOAD_DLG, pParent),
	m_pMainDlg(nullptr),
	m_dwTxId(_E_Default_CanTxId),
	m_dwRxId(_E_Default_CanRxId),
	m_dwStationId(_E_Default_CCP_StationID)
	, m_strTxId(_T(""))
	, m_strRxId(_T(""))
	, m_strStationId(_T("")),
	m_bLoadResult(false)
	, m_bUseCustomDownloadBlock(FALSE)
{

}

CDownloadDlg::~CDownloadDlg()
{
}

void CDownloadDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_PROGRESS_DOWNLOAD, m_progressDownload);
	DDX_Text(pDX, IDC_EDIT_TX_ID, m_strTxId);
	DDX_Text(pDX, IDC_EDIT_RX_ID, m_strRxId);
	DDX_Text(pDX, IDC_EDIT_STATION_ID, m_strStationId);
	DDX_Control(pDX, IDC_STATIC_PROGRESS_TEXT, m_progressText);
	DDX_Control(pDX, IDC_STATIC_STAT_TEXT, m_statText);
	DDX_Control(pDX, IDC_EDIT_MTA_BLOCK_SIZE, m_editMtaBlockSize);
	DDX_Control(pDX, IDC_EDIT_FLASH_FLUSH_BOUNDARY, m_editFlashFlushBoundary);
	DDX_Control(pDX, IDC_CHECK_CUSTOM_DOWNLOAD_BLOCK, m_checkCustomDownloadBlock);
	DDX_Check(pDX, IDC_CHECK_CUSTOM_DOWNLOAD_BLOCK, m_bUseCustomDownloadBlock);
}


BEGIN_MESSAGE_MAP(CDownloadDlg, CDialogEx)
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_BUTTON_LOAD, &CDownloadDlg::OnBnClickedButtonLoad)
	ON_BN_CLICKED(IDC_BUTTON_RELOAD, &CDownloadDlg::OnBnClickedButtonReload)
	ON_BN_CLICKED(IDC_BUTTON_DOWNLOAD, &CDownloadDlg::OnBnClickedButtonDownload)
	ON_NOTIFY(NM_CUSTOMDRAW, IDC_PROGRESS_DOWNLOAD, &CDownloadDlg::OnNMCustomdrawProgressDownload)
	ON_EN_CHANGE(IDC_EDIT_TX_ID, &CDownloadDlg::OnEnChangeEditTxId)
	ON_EN_CHANGE(IDC_EDIT_RX_ID, &CDownloadDlg::OnEnChangeEditRxId)
	ON_EN_CHANGE(IDC_EDIT_STATION_ID, &CDownloadDlg::OnEnChangeEditRxId2)
	ON_STN_CLICKED(IDC_STATIC_PROGRESS_TEXT, &CDownloadDlg::OnStnClickedStaticProgressText)
//blee@260629 1V04
	ON_BN_CLICKED(IDC_BUTTON_STOP, &CDownloadDlg::OnBnClickedButtonStop)
	ON_BN_CLICKED(IDOK, &CDownloadDlg::OnBnClickedOk)
	ON_STN_CLICKED(IDC_STATIC_STAT_TEXT, &CDownloadDlg::OnStnClickedStaticStatText)
	ON_EN_CHANGE(IDC_EDIT_MTA_BLOCK_SIZE, &CDownloadDlg::OnEnChangeEditMtaBlockSize)
	ON_EN_CHANGE(IDC_EDIT_FLASH_FLUSH_BOUNDARY, &CDownloadDlg::OnEnChangeEditFlashFlushBoundary)
	ON_BN_CLICKED(IDC_CHECK_CUSTOM_DOWNLOAD_BLOCK, &CDownloadDlg::OnBnClickedCheckCustomDownloadBlock)
//End of (blee@260629 1V04)
END_MESSAGE_MAP()


// CDownloadDlg message handlers

void CDownloadDlg::PostNcDestroy()
{
	// TODO: Add your specialized code here and/or call the base class
	if (m_pMainDlg)
		m_pMainDlg->m_pDownloadDlg = nullptr;

	CDialogEx::PostNcDestroy();
	delete this;
}

void CDownloadDlg::OnClose()
{
	// TODO: Add your message handler code here and/or call default
//	if (m_pMainDlg)
//		m_pMainDlg->m_pDownloadDlg = nullptr;

//blee@260629 1V04
	if (m_pMainDlg->m_xCcp.m_pxTimerResponseTimeout) 
		m_pMainDlg->m_xCcp.m_pxTimerResponseTimeout->Stop();

	if (m_pMainDlg->m_xCcp.m_pxTimerTriggerSendNextCommandInQueue) 
		m_pMainDlg->m_xCcp.m_pxTimerTriggerSendNextCommandInQueue->Stop();

	m_pMainDlg->m_xCcp.ClearCommandQueue();
//End of (blee@260629 1V04)

	DestroyWindow();
//	CDialogEx::OnClose();
}

void CDownloadDlg::OnBnClickedButtonLoad()
{
	// TODO: Add your control notification handler code here
	CString filePath;
	CFileDialog dlg(TRUE, nullptr, nullptr, OFN_FILEMUSTEXIST, 
		_T("Firmware Files (*.hex;*.s19;*.srec)|*.hex;*.s19;*.srec|" 
			"HEX Files (*.hex)|*.hex|" 
			"SREC Files (*.s19;*.srec)|*.s19;*.srec||"));

	if (dlg.DoModal() != IDOK)
		return;

//blee@260629 1V04
	GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(FALSE);
	GetDlgItem(IDC_BUTTON_STOP)->EnableWindow(FALSE);
//End of (blee@260629 1V04)

	filePath = dlg.GetPathName();

//blee@260629 1V04
//DEL	CString ext = filePath.Mid(filePath.ReverseFind('.') + 1);
//DEL	ext.MakeLower();
//DEL	CString loadPath = filePath;
//DEL	CString tempHex = L"temp_converted.hex";
//DEL	if (ext == L"s19" || ext == L"srec")
//DEL	{
//DEL		if (!ToolUtil::ConvertSrecToHex(filePath, tempHex))
//DEL		{
//DEL			if (m_pMainDlg) m_pMainDlg->Printf("HEX conversion failed\r\n");
//DEL			return;
//DEL		}
//DEL		loadPath = tempHex;
//DEL	}
//DEL
//DEL	if ((m_bLoadResult = prvLoadHexFile(loadPath)) == false)
//DEL	{
//DEL		if (m_pMainDlg) m_pMainDlg->Printf("Error reading HEX file.\r\n");
//DEL		ToolUtil::DeleteFileSafe(tempHex);
//DEL		return;
//DEL	}
//DEL
//DEL	SetDlgItemText(IDC_EDIT_PATH, filePath);
//DEL	if (m_pMainDlg) m_pMainDlg->Printf("Firmware Load OK.\r\n");
//DEL	ToolUtil::DeleteFileSafe(tempHex);

	if ((m_bLoadResult = LoadFirmwareToBinaryImage(filePath, m_xFlashImage, m_dwImageBase, m_dwImageSize)) == false)
	{
		if (m_pMainDlg)
			m_pMainDlg->Printf("Firmware 파일을 읽는 데 실패했습니다.\r\n");
		return;
	}

	SetDlgItemText(IDC_EDIT_PATH, filePath);

	if (m_pMainDlg)
	{
		CString msg;
		msg.Format(L"Firmware Load OK. Base=0x%08X, Size=0x%08X (%u bytes)\r\n", m_dwImageBase, m_dwImageSize, m_dwImageSize);
		m_pMainDlg->Printf("%s", msg.GetString());
	}

	GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(TRUE);
	GetDlgItem(IDC_BUTTON_STOP)->EnableWindow(TRUE);
//End of (blee@260629 1V04)
}

void CDownloadDlg::OnBnClickedButtonReload()
{
	// TODO: Add your control notification handler code here
	CString filePath;

	GetDlgItemText(IDC_EDIT_PATH, filePath);

//blee@260629 1V04
//DEL	if (filePath != _T("")) 
//DEL	{
//DEL		CString ext = filePath.Mid(filePath.ReverseFind('.') + 1);
//DEL		ext.MakeLower();
//DEL		CString loadPath = filePath;
//DEL		CString tempHex = L"temp_converted.hex";
//DEL		if (ext == L"s19" || ext == L"srec")
//DEL		{
//DEL			if (!ToolUtil::ConvertSrecToHex(filePath, tempHex))
//DEL			{
//DEL				if (m_pMainDlg) m_pMainDlg->Printf("HEX conversion failed\r\n");
//DEL				return;
//DEL			}
//DEL			loadPath = tempHex;
//DEL		}
//DEL
//DEL		if ((m_bLoadResult = prvLoadHexFile(loadPath)) == false)
//DEL		{
//DEL			if (m_pMainDlg) m_pMainDlg->Printf("Error reading HEX file.\r\n");
//DEL			ToolUtil::DeleteFileSafe(tempHex);
//DEL			return;
//DEL		}
//DEL		else
//DEL		{
//DEL			if (m_pMainDlg) m_pMainDlg->Printf("HEX reload OK.\r\n");
//DEL		}
//DEL		ToolUtil::DeleteFileSafe(tempHex);
//DEL	}

	if (filePath == _T(""))
		return;

	GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(FALSE);
	GetDlgItem(IDC_BUTTON_STOP)->EnableWindow(FALSE);

	if ((m_bLoadResult = LoadFirmwareToBinaryImage(filePath, m_xFlashImage, m_dwImageBase, m_dwImageSize)) == false)
	{
		if (m_pMainDlg)
			m_pMainDlg->Printf("Firmware 파일을 읽는 데 실패했습니다.\r\n");
		return;
	}

	if (m_pMainDlg)
	{
		CString msg;
		msg.Format(_T("Firmware Reload OK. Base=0x%08X, Size=0x%08X (%u bytes)\r\n"), m_dwImageBase, m_dwImageSize, m_dwImageSize);
		m_pMainDlg->Printf("%s", msg.GetString());
	}

	GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(TRUE);
	GetDlgItem(IDC_BUTTON_STOP)->EnableWindow(TRUE);
//End of (blee@260629 1V04)
}

void CDownloadDlg::OnBnClickedButtonDownload()
{
	// TODO: Add your control notification handler code here

	CString filePath;

	GetDlgItemText(IDC_EDIT_PATH, filePath);

	if (filePath == _T(""))
	{
		AfxMessageBox(L"Please select the download HEX file first.", MB_ICONWARNING);
		return;
	}

	if (m_bLoadResult == false)
	{
		AfxMessageBox(L"File read failed.", MB_ICONWARNING);
		return;
	}

	UpdateData();

	uint32_t txId = std::stoul(std::wstring(m_strTxId), nullptr, 16);
	uint32_t rxId = std::stoul(std::wstring(m_strRxId), nullptr, 16);
	uint32_t stationId = std::stoul(std::wstring(m_strStationId), nullptr, 16);

	m_strTxId.Format(L"0x%03X", txId);
	m_strRxId.Format(L"0x%03X", rxId);
	m_strStationId.Format(L"0x%04X", stationId);

	UpdateData(FALSE);

	if (m_pMainDlg)
	{
		m_pMainDlg->WriteProfileStringValue(L"CAN", L"TxId_DOWN", m_strTxId);
		m_pMainDlg->WriteProfileStringValue(L"CAN", L"RxId_DOWN", m_strRxId);
		m_pMainDlg->WriteProfileStringValue(L"CAN", L"Station_DOWN", m_strStationId);

		m_pMainDlg->m_strTxId = m_strTxId;
		m_pMainDlg->m_strRxId = m_strRxId;
		m_pMainDlg->m_strStationId = m_strStationId;
		m_pMainDlg->CheckCanIdSet();

		if (m_pMainDlg->m_lDevice_type == -1)
		{
			AfxMessageBox(L"Please check the device.", MB_ICONWARNING);
			return;
		}

		m_pMainDlg->m_xCcp.ClearCommandQueue();

//blee@260629 1V04
//DEL		m_pMainDlg->m_xCcp.Disconnct();
//DEL		m_pMainDlg->m_xCcp.Connect();
//DEL		m_pMainDlg->m_xCcp.ExchangeId();
//DEL		prvbuildDownloadQueueFromHex();
//DEL		m_pMainDlg->m_xCcp.Disconnct();
		{
			uint32_t downloadMtaBlockSize = FW_DOWNLOAD_ALIGN;
			uint32_t downloadFlashFlushBoundary = FW_DOWNLOAD_FLUSH_SIZE;
			const BOOL useCustom = (m_checkCustomDownloadBlock.GetCheck() == BST_CHECKED);

			if (useCustom)
			{
				if (!ParseUint32FromEdit(m_editMtaBlockSize, downloadMtaBlockSize))
				{
					AfxMessageBox(_T("MTA Block Size 입력값이 잘못되었습니다."));
					return;
				}

				if (!ParseUint32FromEdit(m_editFlashFlushBoundary, downloadFlashFlushBoundary))
				{
					AfxMessageBox(_T("Flash Flush Boundary 입력값이 잘못되었습니다."));
					return;
				}

				if (downloadMtaBlockSize == 0)
				{
					AfxMessageBox(_T("MTA Block Size는 0이 될 수 없습니다."));
					return;
				}

				if (downloadFlashFlushBoundary == 0)
				{
					AfxMessageBox(_T("Flash Flush Boundary는 0이 될 수 없습니다."));
					return;
				}

				if ((downloadFlashFlushBoundary % downloadMtaBlockSize) != 0)
				{
					AfxMessageBox(_T("Flash Flush Boundary는 MTA Block Size의 배수여야 합니다."));
					return;
				}
			}

			const bool changed = (m_downloadMtaBlockSize != downloadMtaBlockSize) || (m_downloadFlashFlushBoundary != downloadFlashFlushBoundary);

			m_downloadMtaBlockSize = downloadMtaBlockSize;
			m_downloadFlashFlushBoundary = downloadFlashFlushBoundary;

			if (changed)
			{
				SaveDownloadBlockSettings();
			}

#ifdef DEBUG_PACKET
			WRITE_PAK_LOG((&m_pMainDlg->m_xLog), "[%010u] ", ::GetTickCount());
			WRITE_PAK_LOG((&m_pMainDlg->m_xLog), "Start Download\r\n");
#endif

			m_pMainDlg->m_xCcp.ResetCtr(0);
			m_pMainDlg->m_xCcp.Disconnct();
			m_pMainDlg->m_xCcp.Connect();
			prvbuildDownloadQueueFromHex();
			m_pMainDlg->m_xCcp.Disconnct();
		}
//End of (blee@260629 1V04)

		m_pMainDlg->m_xCcp.EnableCommandQueue(true);
		m_pMainDlg->m_xCcp.SendNextCommandInQueue();

//blee@260629 1V04
		UpdateStatText(_T(STRING_DOWNLOAD_INIT));
		GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(FALSE);
//End of (blee@260629 1V04)
	}
}

uint32_t convertFlashAddr(uint32_t physAddr) {
	if ((physAddr & 0xF0000000) == 0x80000000) {
		return physAddr | 0x20000000;
	}
	return physAddr;
}

//blee@260629 1V04
void CDownloadDlg::prvbuildDownloadQueueFromHex()
{
	if (m_pMainDlg)
	{
		BuildIncaStyleDownloadQueue();

		m_pMainDlg->m_totalBytes = 0;

		uint32_t calibDownloadEnd = GetAlignedDownloadEnd(FW_CALIB_ADDR, FW_CALIB_END_ADDR, FW_DOWNLOAD_ALIGN);
		uint32_t calibEraseSize = calibDownloadEnd - FW_CALIB_ADDR + 1;
		uint32_t appDownloadEnd = GetAlignedDownloadEnd(FW_APP_ADDR, FW_APP_END_ADDR, FW_DOWNLOAD_ALIGN);
		uint32_t appEraseSize = appDownloadEnd - FW_APP_ADDR + 1;

		for (const auto& job : {
			FlashDownloadJob{ _T("Program_Calibration_Download"),   FW_CALIB_ADDR, calibEraseSize, FW_CALIB_ADDR, calibDownloadEnd },
			FlashDownloadJob{ _T("Program_Cal_Ptr_Table_Download"), FW_CAL_TBL_ADDR, FW_CAL_TBL_SIZE, FW_CAL_TBL_ADDR, FW_CAL_TBL_END_ADDR },
			FlashDownloadJob{ _T("Program_Application_Download"),   FW_APP_ADDR, appEraseSize, FW_APP_ADDR, appDownloadEnd },
			})
		{
			if (job.downloadEnd >= job.downloadStart)
				m_pMainDlg->m_totalBytes += static_cast<int>(job.downloadEnd - job.downloadStart + 1);
		}

		m_pMainDlg->m_bytesSent = 0;

		m_progressDownload.SetRange(0, 100);
		m_progressDownload.SetPos(0);
		m_progressText.SetWindowText(L"0 %");
		UpdateStatText(_T(STRING_DOWNLOAD_READY));
	}
}

void CDownloadDlg::UpdateProgress(int percent)
{
	CString str;
	str.Format(_T("%d %%"), percent);
	m_progressText.SetWindowText(str);
	m_progressDownload.SetPos(percent);

//blee@260629 1V04
	if (percent < 100)
	{
		CString curStat;
		m_statText.GetWindowText(curStat);

		if (curStat != _T(STRING_DOWNLOADING))
			UpdateStatText(_T(STRING_DOWNLOADING));
	}
	else if (percent == 100)
	{
		UpdateStatText(_T(STRING_DOWNLOAD_COMPLETE));
		GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(TRUE);
	}
//End of (blee@260629 1V04)
}

//blee@260629 1V04
void CDownloadDlg::UpdateStatText(const CString& text)
{
	if (::IsWindow(m_statText.GetSafeHwnd()))
	{
		m_statText.SetWindowText(text);

		if (text == _T(STRING_DOWNLOAD_COMPLETE) || text == STRING_RESPONSE_TIMEOUT)
		{
			GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(TRUE);
		}
	}
}

void CDownloadDlg::BuildIncaStyleDownloadQueue()
{
	uint32_t calibDownloadEnd = GetAlignedDownloadEnd(FW_CALIB_ADDR, FW_CALIB_END_ADDR, FW_DOWNLOAD_ALIGN);
	uint32_t calibEraseSize = calibDownloadEnd - FW_CALIB_ADDR + 1;

	uint32_t appDownloadEnd = GetAlignedDownloadEnd(FW_APP_ADDR, FW_APP_END_ADDR, FW_DOWNLOAD_ALIGN);
	uint32_t appEraseSize = appDownloadEnd - FW_APP_ADDR + 1;

	const FlashDownloadJob calJob =
	{
		_T("Program_Calibration_Download"),
		FW_CALIB_ADDR,
		calibEraseSize,//FW_CALIB_SIZE,
		FW_CALIB_ADDR,
		calibDownloadEnd,//FW_CALIB_END_ADDR,
		true
	};

	const FlashDownloadJob tableJob =
	{
		_T("Program_Cal_Ptr_Table_Download"),
		FW_CAL_TBL_ADDR,
		FW_CAL_TBL_SIZE,
		FW_CAL_TBL_ADDR,
		FW_CAL_TBL_END_ADDR,
		true
	};

	const FlashDownloadJob appJob =
	{
		_T("Program_Application_Download"),
		FW_APP_ADDR,
		appEraseSize,//FW_APP_SIZE,
		FW_APP_ADDR,
		appDownloadEnd,     // download는 실제 SREC 끝 + 4KB align
		true
	};

	// 어플리케이션 동작 중 리셋 유도
	m_pMainDlg->m_xCcp.GetCCPVer();
	m_pMainDlg->m_xCcp.ExchangeId(_T("ProF"));
	m_pMainDlg->m_xCcp.SetMTA(0, 0x00, appJob.eraseAddress);
	m_pMainDlg->m_xCcp.ClearMemory(appJob.eraseSize);

	QueueIncaJob(calJob);
	QueueIncaJob(tableJob);
	QueueIncaJob(appJob);
}

std::vector<CDownloadDlg::FirmwareChunk> CDownloadDlg::BuildChunksForRange(uint32_t start, uint32_t end)
{
	std::map<uint32_t, uint8_t> bytes;

	for (const auto& rec : m_xFirmwareRecords)
	{
		for (uint32_t i = 0; i < rec.data.size(); ++i)
		{
			uint32_t addr = rec.address + i;

			if (addr < start || addr > end)
				continue;

			bytes[addr] = rec.data[i];
		}
	}

	std::vector<FirmwareChunk> chunks;

	if (bytes.empty())
		return chunks;

	auto it = bytes.begin();

	FirmwareChunk chunk;
	chunk.address = it->first;
	chunk.data.push_back(it->second);

	uint32_t prev = it->first;
	++it;

	for (; it != bytes.end(); ++it)
	{
		uint32_t addr = it->first;
		uint8_t value = it->second;

		if (addr == prev + 1)
		{
			chunk.data.push_back(value);
		}
		else
		{
			chunks.push_back(std::move(chunk));

			chunk = FirmwareChunk{};
			chunk.address = addr;
			chunk.data.push_back(value);
		}

		prev = addr;
	}

	chunks.push_back(std::move(chunk));
	return chunks;
}

bool CDownloadDlg::BuildLinearImageForRange(uint32_t start, uint32_t end, std::vector<uint8_t>& outImage)
{
	if (end < start)
		return false;

	const uint32_t size = end - start + 1;

	outImage.clear();
	outImage.resize(size, 0xFF);

	bool hasData = false;

	for (const auto& rec : m_xFirmwareRecords)
	{
		for (uint32_t i = 0; i < rec.data.size(); ++i)
		{
			uint32_t addr = rec.address + i;

			if (addr < start || addr > end)
				continue;

			outImage[addr - start] = rec.data[i];
			hasData = true;
		}
	}

	return hasData;
}

void CDownloadDlg::QueueIncaJob(const FlashDownloadJob& job)
{
	if (!m_pMainDlg)
		return;

	CString log;
	log.Format(_T("%s: erase 0x%08X size 0x%08X, range 0x%08X~0x%08X\r\n"),
		job.name.GetString(),
		job.eraseAddress,
		job.eraseSize,
		job.downloadStart,
		job.downloadEnd);

	m_pMainDlg->Printf("%s", log.GetString());

	m_pMainDlg->m_xCcp.GetCCPVer();
	m_pMainDlg->m_xCcp.ExchangeId(_T("ProF"));

	m_pMainDlg->m_xCcp.SetMTA(0, 0x00, job.eraseAddress);
	m_pMainDlg->m_xCcp.ClearMemory(job.eraseSize);

	if (job.useLinear4kMta)
	{
		std::vector<uint8_t> image;

		if (BuildLinearImageForRange(job.downloadStart, job.downloadEnd, image))
		{
			QueueProgramLinear(job.downloadStart, image);
		}
		else
		{
			CString msg;
			msg.Format(_T("%s: no data in range\r\n"), job.name.GetString());
			m_pMainDlg->Printf("%s", msg.GetString());
		}
	}
	else
	{
		auto chunks = BuildChunksForRange(job.downloadStart, job.downloadEnd);

		for (const auto& chunk : chunks)
		{
			m_pMainDlg->m_xCcp.SetMTA(0, 0x00, chunk.address);

			size_t offset = 0;

			while (offset + 6 <= chunk.data.size())
			{
				std::vector<uint8_t> data6(chunk.data.begin() + offset, chunk.data.begin() + offset + 6);
				m_pMainDlg->m_xCcp.Program6(data6);
				offset += 6;
			}

			if (offset < chunk.data.size())
			{
				std::vector<uint8_t> tail(chunk.data.begin() + offset, chunk.data.end());
				m_pMainDlg->m_xCcp.Program(tail);
			}
		}
	}

	m_pMainDlg->m_xCcp.ProgramFlash();  // PROGRAM size 0
}

void CDownloadDlg::QueueProgramLinear(uint32_t baseAddress, const std::vector<uint8_t>& image)
{
	size_t kMtaBlockSize = m_downloadMtaBlockSize; // 1KB
	uint32_t kFlashFlushBoundary = m_downloadFlashFlushBoundary; // 64KB

	size_t blockOffset = 0;

	while (blockOffset < image.size())
	{
		const size_t remain = image.size() - blockOffset;
		const size_t blockSize = std::min(kMtaBlockSize, remain);
		const uint32_t blockAddress = baseAddress + static_cast<uint32_t>(blockOffset);

		// INCA pattern:
		// 64KB boundary로 넘어가는 SET_MTA 직전에 PROGRAM size 0
		if (blockOffset != 0 && (blockAddress % kFlashFlushBoundary) == 0)
		{
			m_pMainDlg->m_xCcp.ProgramFlash();  // PROGRAM size 0
		}

		m_pMainDlg->m_xCcp.SetMTA(0, 0x00, blockAddress);

		size_t offset = 0;

		while (offset + 6 <= blockSize)
		{
			const size_t absoluteOffset = blockOffset + offset;

			std::vector<uint8_t> data6(image.begin() + absoluteOffset, image.begin() + absoluteOffset + 6);

			m_pMainDlg->m_xCcp.Program6(data6);

			offset += 6;
		}

		if (offset < blockSize)
		{
			const size_t absoluteOffset = blockOffset + offset;

			std::vector<uint8_t> tail(image.begin() + absoluteOffset, image.begin() + blockOffset + blockSize);

			m_pMainDlg->m_xCcp.Program(tail);
		}

		blockOffset += blockSize;
	}
}

uint32_t CDownloadDlg::FindMaxAddressInRange(uint32_t start, uint32_t end, bool& found)
{
	found = false;
	uint32_t maxAddr = 0;

	for (const auto& rec : m_xFirmwareRecords)
	{
		for (uint32_t i = 0; i < rec.data.size(); ++i)
		{
			uint32_t addr = rec.address + i;

			if (addr < start || addr > end)
				continue;

			if (!found || addr > maxAddr)
			{
				maxAddr = addr;
				found = true;
			}
		}
	}

	return maxAddr;
}

uint32_t CDownloadDlg::GetAlignedDownloadEnd(uint32_t start, uint32_t limitEnd, uint32_t align)
{
	bool found = false;
	uint32_t maxAddr = FindMaxAddressInRange(start, limitEnd, found);

	if (!found)
		return start - 1;   // 해당 range에 데이터 없음

	uint32_t alignedEnd = AlignUp(maxAddr + 1, align) - 1;

	if (alignedEnd > limitEnd)
		alignedEnd = limitEnd;

	return alignedEnd;
}

bool CDownloadDlg::BuildImageFromRecords(const std::vector<FirmwareDataRecord>& records, std::vector<uint8_t>& outImage, uint32_t& outBaseAddr, uint32_t& outImageSize)
{
	uint32_t minAddr = UINT32_MAX;
	uint32_t maxAddr = 0;

	for (const auto& rec : records)
	{
		for (uint32_t i = 0; i < rec.data.size(); ++i)
		{
			uint32_t addr = rec.address + i;
			uint32_t allowedEnd = FW_PFLASH_END;

			if (addr < FW_PFLASH_BASE || addr > allowedEnd)
				continue;

			minAddr = std::min(minAddr, addr);
			maxAddr = std::max(maxAddr, addr);
		}
	}

	if (minAddr == UINT32_MAX)
		return false;

	uint32_t imageBase = AlignDown(minAddr, FW_DOWNLOAD_ALIGN);
	uint32_t imageEndExclusive = AlignUp(maxAddr + 1, FW_DOWNLOAD_ALIGN);

	if (imageBase < FW_PFLASH_BASE)
		imageBase = FW_PFLASH_BASE;

	if (imageEndExclusive > FW_PFLASH_END + 1)
		imageEndExclusive = FW_PFLASH_END + 1;

	uint32_t imageSize = imageEndExclusive - imageBase;

	outImage.assign(imageSize, 0xFF);

	for (const auto& rec : records)
	{
		for (uint32_t i = 0; i < rec.data.size(); ++i)
		{
			uint32_t addr = rec.address + i;

			if (addr < imageBase)
				continue;

			if (addr >= imageBase + imageSize)
				continue;

			outImage[addr - imageBase] = rec.data[i];
		}
	}

	outBaseAddr = imageBase;
	outImageSize = imageSize;

	return true;
}

bool CDownloadDlg::ParseIntelHex(const CString& filePath, std::vector<FirmwareDataRecord>& outRecords)
{
	CT2A pathA(filePath);
	std::ifstream file(pathA);

	if (!file.is_open())
		return false;

	outRecords.clear();

	uint32_t upperBase = 0;
	std::string line;

	while (std::getline(file, line))
	{
		if (line.empty())
			continue;

		if (line[0] != ':')
			continue;

		uint8_t length = static_cast<uint8_t>(
			std::stoul(line.substr(1, 2), nullptr, 16));

		uint16_t offset = static_cast<uint16_t>(
			std::stoul(line.substr(3, 4), nullptr, 16));

		uint8_t type = static_cast<uint8_t>(
			std::stoul(line.substr(7, 2), nullptr, 16));

		if (type == 0x00)
		{
			FirmwareDataRecord rec;
			rec.address = upperBase + offset;
			rec.data.reserve(length);

			for (uint8_t i = 0; i < length; ++i)
			{
				uint8_t value = static_cast<uint8_t>(std::stoul(line.substr(9 + i * 2, 2), nullptr, 16));
				rec.data.push_back(value);
			}

			outRecords.push_back(std::move(rec));
		}
		else if (type == 0x01)
		{
			break;
		}
		else if (type == 0x02)
		{
			uint16_t segment = static_cast<uint16_t>(std::stoul(line.substr(9, 4), nullptr, 16));
			upperBase = static_cast<uint32_t>(segment) << 4;
		}
		else if (type == 0x04)
		{
			uint16_t upper = static_cast<uint16_t>(std::stoul(line.substr(9, 4), nullptr, 16));
			upperBase = static_cast<uint32_t>(upper) << 16;
		}
	}

	return !outRecords.empty();
}

bool CDownloadDlg::ParseSrec(const CString& filePath, std::vector<FirmwareDataRecord>& outRecords)
{
	CT2A pathA(filePath);
	std::ifstream file(pathA);

	if (!file.is_open())
		return false;

	outRecords.clear();

	std::string line;

	while (std::getline(file, line))
	{
		if (line.size() < 4)
			continue;

		if (line[0] != 'S')
			continue;

		char type = line[1];

		int addrBytes = 0;

		if (type == '1')
			addrBytes = 2;
		else if (type == '2')
			addrBytes = 3;
		else if (type == '3')
			addrBytes = 4;
		else
			continue; // S0, S5, S6, S7, S8, S9 무시

		uint8_t count = static_cast<uint8_t>(std::stoul(line.substr(2, 2), nullptr, 16));

		if (count < addrBytes + 1)
			return false;

		uint32_t address = 0;

		size_t pos = 4;

		for (int i = 0; i < addrBytes; ++i)
		{
			uint8_t b = static_cast<uint8_t>(std::stoul(line.substr(pos, 2), nullptr, 16));

			address = (address << 8) | b;
			pos += 2;
		}

		int dataLen = count - addrBytes - 1; // checksum 1 byte 제외

		FirmwareDataRecord rec;
		rec.address = address;
		rec.data.reserve(dataLen);

		for (int i = 0; i < dataLen; ++i)
		{
			uint8_t value = static_cast<uint8_t>(std::stoul(line.substr(pos, 2), nullptr, 16));

			rec.data.push_back(value);
			pos += 2;
		}

		outRecords.push_back(std::move(rec));
	}

	return !outRecords.empty();
}

bool CDownloadDlg::LoadFirmwareToBinaryImage(const CString& filePath, std::vector<uint8_t>& outImage, uint32_t& outBaseAddr, uint32_t& outImageSize)
{
	CString ext = filePath.Mid(filePath.ReverseFind('.') + 1);
	ext.MakeLower();

	std::vector<FirmwareDataRecord> records;

	bool ok = false;

	if (ext == L"hex")
	{
		ok = ParseIntelHex(filePath, records);
	}
	else if (ext == L"s19" || ext == L"srec" || ext == L"mot")
	{
		ok = ParseSrec(filePath, records);
	}
	else
	{
		return false;
	}

	if (!ok)
		return false;

	m_xFirmwareRecords = records;

	return BuildImageFromRecords(records, outImage, outBaseAddr, outImageSize);
}

void CDownloadDlg::SaveDownloadBlockSettings()
{
	AfxGetApp()->WriteProfileInt(_T("Download"), _T("MtaBlockSize"), static_cast<int>(m_downloadMtaBlockSize));
	AfxGetApp()->WriteProfileInt(_T("Download"), _T("FlashFlushBoundary"), static_cast<int>(m_downloadFlashFlushBoundary));
}

void CDownloadDlg::LoadDownloadBlockSettings()
{
	m_downloadMtaBlockSize = static_cast<uint32_t>(AfxGetApp()->GetProfileInt(_T("Download"), _T("MtaBlockSize"), FW_DOWNLOAD_ALIGN));
	m_downloadFlashFlushBoundary = static_cast<uint32_t>(AfxGetApp()->GetProfileInt(_T("Download"), _T("FlashFlushBoundary"), FW_DOWNLOAD_FLUSH_SIZE));
}

void CDownloadDlg::OnNMCustomdrawProgressDownload(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMCUSTOMDRAW pNMCD = reinterpret_cast<LPNMCUSTOMDRAW>(pNMHDR);
	// TODO: Add your control notification handler code here
	*pResult = 0;
}

void CDownloadDlg::OnEnChangeEditTxId()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CDownloadDlg::OnEnChangeEditRxId()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CDownloadDlg::OnEnChangeEditRxId2()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

BOOL CDownloadDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// TODO:  Add extra initialization here

	if (m_pMainDlg)
	{
		m_dwTxId = m_pMainDlg->ReadProfileUInt(L"CAN", L"TxId_DOWN", L"0x6B1");
		m_dwRxId = m_pMainDlg->ReadProfileUInt(L"CAN", L"RxId_DOWN", L"0x6C1");
		m_dwStationId = m_pMainDlg->ReadProfileUInt(L"CAN", L"Station_DOWN", L"0x0000");

		if (m_pMainDlg->m_lDevice_type == (int)m_pMainDlg->m_xCanComm.DeviceType::Kvaser)
		{
			SetDlgItemText(IDC_STATIC_DEVICE, L"Kvaser");
		}
		else if (m_pMainDlg->m_lDevice_type == (int)m_pMainDlg->m_xCanComm.DeviceType::xTM32_CDC)
		{
			SetDlgItemText(IDC_STATIC_DEVICE, L"CDC");
		}
		else
		{
			SetDlgItemText(IDC_STATIC_DEVICE, L"Unknown");
		}

		CString strTemp;
		strTemp.Format(L"%d", m_pMainDlg->m_lDevice_ch);
		SetDlgItemText(IDC_STATIC_CHANNEL, ToolUtil::FormatWithComma(strTemp));
		strTemp.Format(L"%d", m_pMainDlg->m_lDevice_speed);
		SetDlgItemText(IDC_STATIC_SPEED, ToolUtil::FormatWithComma(strTemp));
	}
	else
	{
		SetDlgItemText(IDC_STATIC_DEVICE, L"Unknown");
		SetDlgItemText(IDC_STATIC_CHANNEL, L"Unknown");
		SetDlgItemText(IDC_STATIC_SPEED, L"Unknown");
	}

	m_strTxId.Format(L"0x%03X", m_dwTxId);
	m_strRxId.Format(L"0x%03X", m_dwRxId);
	m_strStationId.Format(L"0x%04X", m_dwStationId);
	UpdateData(FALSE);

	m_progressText.SetWindowText(L"0 %");

//blee@260629 1V04
	{
		CString strText;
		COLORREF clrStart, clrEnd;

		GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(FALSE);
		GetDlgItem(IDC_BUTTON_STOP)->EnableWindow(FALSE);

		m_checkCustomDownloadBlock.SetCheck(m_bUseCustomDownloadBlock ? BST_CHECKED : BST_UNCHECKED);
	
		LoadDownloadBlockSettings();

		strText.Format(_T("0x%X"), m_downloadMtaBlockSize);
		m_editMtaBlockSize.SetWindowText(strText);

		strText.Format(_T("0x%X"), m_downloadFlashFlushBoundary);
		m_editFlashFlushBoundary.SetWindowText(strText);

		m_editMtaBlockSize.EnableWindow(m_bUseCustomDownloadBlock);
		m_editFlashFlushBoundary.EnableWindow(m_bUseCustomDownloadBlock);

		m_progressDownload.GetGradientColors(clrStart, clrEnd);
		m_progressDownload.SetBkColor(RGB(232, 232, 208));
		if (clrStart == clrEnd)
		{
			clrStart = RGB(255, 212, 130);
			clrEnd = RGB(127, 0, 0);
		}
		m_progressDownload.SetGradientColorsX(2, clrStart, clrEnd);
		m_progressDownload.SetTextFormat(_T("%d%%"), PBS_SHOW_POSITION);  // also can use SetShowPercent()
		m_progressDownload.SetPos(0);

		UpdateStatText(_T(""));
	}

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

void CDownloadDlg::OnStnClickedStaticProgressText()
{
	// TODO: Add your control notification handler code here
}

//blee@260629 1V04
void CDownloadDlg::OnBnClickedButtonStop()
{
	// TODO: Add your control notification handler code here
	if (m_pMainDlg->m_xCcp.m_pxTimerResponseTimeout) m_pMainDlg->m_xCcp.m_pxTimerResponseTimeout->Stop();
	if (m_pMainDlg->m_xCcp.m_pxTimerTriggerSendNextCommandInQueue) m_pMainDlg->m_xCcp.m_pxTimerTriggerSendNextCommandInQueue->Stop();
	m_pMainDlg->m_xCcp.ClearCommandQueue();

	GetDlgItem(IDC_BUTTON_DOWNLOAD)->EnableWindow(TRUE);
}

void CDownloadDlg::OnBnClickedOk()
{
	// TODO: Add your control notification handler code here
	if (m_pMainDlg->m_xCcp.m_pxTimerResponseTimeout) m_pMainDlg->m_xCcp.m_pxTimerResponseTimeout->Stop();
	if (m_pMainDlg->m_xCcp.m_pxTimerTriggerSendNextCommandInQueue) m_pMainDlg->m_xCcp.m_pxTimerTriggerSendNextCommandInQueue->Stop();
	m_pMainDlg->m_xCcp.ClearCommandQueue();

	CDialogEx::OnOK();
}

void CDownloadDlg::OnStnClickedStaticStatText()
{
	// TODO: Add your control notification handler code here
}

void CDownloadDlg::OnEnChangeEditMtaBlockSize()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CDownloadDlg::OnEnChangeEditFlashFlushBoundary()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CDownloadDlg::OnBnClickedCheckCustomDownloadBlock()
{
	// TODO: Add your control notification handler code here
	const BOOL checked = (m_checkCustomDownloadBlock.GetCheck() == BST_CHECKED);
	m_editMtaBlockSize.EnableWindow(checked);
	m_editFlashFlushBoundary.EnableWindow(checked);
}
//End of (blee@260629 1V04)