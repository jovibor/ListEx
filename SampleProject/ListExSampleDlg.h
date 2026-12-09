#pragma once
#include <optional>
#include <string>
#include <vector>
#include <afxcontrolbars.h>

import ListEx;
using namespace LISTEX;

struct VIRTLISTDATA {
	std::wstring wstr0;      //Arbitrary data...
	std::wstring wstr1;
	std::wstring wstr2;
	bool fIcon { false };    //Does this row have an icon.
	bool fColor { false };   //Does this row have color.
	bool fToolTip { false }; //Tooltip row.
	LISTEXCOLOR clr { };     //Row color.
};

class CListExSampleDlg : public CDialogEx, LISTEX::IListExVirtual {
public:
	CListExSampleDlg(CWnd* pParent = nullptr);
protected:
	void DoDataExchange(CDataExchange* pDX)override;
	auto OnDPIChanged(WPARAM wParam, LPARAM lParam) -> LRESULT;
	auto OnGetDPIScaledSize(WPARAM wParam, LPARAM lParam) -> LRESULT;
	BOOL OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult)override;
	BOOL OnInitDialog()override;
	afx_msg void OnPaint();
	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	virtual void OnOK();
	auto OnListExGetColors(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEXCOLOR> override;
	auto OnListExGetIcon(HWND hWnd, int iItem, int iSubItem) -> std::optional<int> override;
	auto OnListExGetTooltips(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEXTOOLTIPS>;
	afx_msg void OnListEditBegin(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListGetDispInfo(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListHdrIconClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListHdrRClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListLinkClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListLClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListSetData(NMHDR* pNMHDR, LRESULT* pResult);
	void SortVecData();
	DECLARE_MESSAGE_MAP();
protected:
	HICON m_hIcon;
	CListEx m_MyList;
	CMenu m_menuHdr;
	std::vector<VIRTLISTDATA> m_vecData { };
	CImageList m_stImgList;
};