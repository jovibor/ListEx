## Introduction
**CListEx** is an advanced owner-draw **List Control** class written in pure Win32 API (C++20 module).

![](docs/img/listex_mainwnd.jpg)

## Table of Contents
* [Features](#features)
* [Installation](#installation)
* [Creating](#creating)
  * [Manually](#manually)
  * [In a Dialog](#in-a-dialog)
* [Virtual Data Provider (IListExVirtual)](#virtual-data-provider-ilistexvirtual)
* [Sorting](#sorting)
* [Editing Cells](#editing-cells)
* [Data Alignment](#data-alignment)
* [Public Structures & Enums](#public-structures--enums)
  * [EListExSortMode](#elistexsortmode)
  * [LISTEXCOLOR](#listexcolor)
  * [LISTEXTOOLTIPS](#listextooltips)
  * [LISTEXDATAINFO](#listexdatainfo)
  * [LISTEXLINKINFO](#listexlinkinfo)
  * [LISTEXCOLORS](#listexcolors)
  * [LISTEXCREATE](#listexcreate)
  * [LISTEXHDRICON](#listexhdricon)
* [Public Methods](#public-methods)
  * [Create](#create)
  * [CreateDialogCtrl](#createdialogctrl)
  * [InsertColumn](#insertcolumn)
  * [InsertItem](#insertitem)
  * [HideColumn](#hidecolumn)
  * [SetColors](#setcolors)
  * [SetColumnDataAlign](#setcolumndataalign)
  * [SetColumnEditable](#setcolumneditable)
  * [SetColumnSortMode](#setcolumnsortmode)
  * [SetHeaderColor](#setheadercolor)
  * [SetHeaderIcon](#setheadericon)
  * [SetHeaderHeight](#setheaderheight)
  * [SetSortable](#setsortable)
  * [SetVirtual](#setvirtual)
  * [SortColumn](#sortcolumn)
  * [ResetSort](#resetsort)
* [Notification Messages](#notification-messages)
  * [LISTEX_MSG_EDITBEGIN](#listex_msg_editbegin)
  * [LISTEX_MSG_HDRICONCLICK](#listex_msg_hdriconclick)
  * [LISTEX_MSG_HDRRBTNDOWN](#listex_msg_hdrrbtndown)
  * [LISTEX_MSG_HDRRBTNUP](#listex_msg_hdrrbtnup)
  * [LISTEX_MSG_LINKCLICK](#listex_msg_linkclick)
  * [LISTEX_MSG_SETDATA](#listex_msg_setdata)
* [Example](#example)

---

## Features
* [Editable cells](#editing-cells) in any column, not only the first
* Embedded [hyperlinks](#listex_msg_linkclick) in cell text
* Custom [tooltips, icons, and cell colors](#virtual-data-provider-ilistexvirtual) via `IListExVirtual`
* Extensive color customization via the [`LISTEXCOLORS`](#listexcolors) structure
* Customizable header height, font, and per-column colors
* Independent text alignment for column headers and cell data
* Clickable [header icons](#listex_msg_hdriconclick)
* [Hiding and showing](#hidecolumn) individual columns dynamically
* Built-in lexicographical, numeric, or custom [column sorting](#sorting)
* High-latency scrollbar tooltip mode for virtual (`LVS_OWNERDATA`) lists
* Dynamic list font zooming with **Ctrl+MouseWheel**
* High-DPI aware out of the box

---

## Installation
1. Add `ListEx.ixx` to your C++20 (or later) project.
2. Import the `ListEx` module and declare a `CListEx` member variable (ensure its lifetime matches or exceeds the control window):
```cpp
import ListEx;

LISTEX::CListEx m_myList;
```

---

## Creating

### Manually
[`Create`](#create) is the main method to create a **CListEx** control, taking a [`LISTEXCREATE`](#listexcreate) structure as its argument. `CListEx` automatically subclasses the parent window to handle owner-draw (`WM_DRAWITEM` and `WM_MEASUREITEM`) messages internally - no message forwarding from the parent window is required.
```cpp
LISTEX::LISTEXCREATE lc {
    .hWndParent = hWndParent,
    .rect       = { 0, 0, 500, 300 },
    .uID        = IDC_MY_LIST
};
m_myList.Create(lc);
```

### In a Dialog
To use **CListEx** with a standard **List Control** placed on a Dialog template:
1. Drag a standard **List Control** from the toolbox onto your dialog template.
2. Declare a `LISTEX::CListEx` member variable in your dialog class.
3. In your `WM_INITDIALOG` / `OnInitDialog` handler, attach it with [`CreateDialogCtrl`](#createdialogctrl):
```cpp
m_myList.CreateDialogCtrl(IDC_MY_LIST, hDlg);
```

---

## Virtual Data Provider (IListExVirtual)
To supply dynamic per-cell colors, icons, or tooltips without `WM_NOTIFY` message overhead, inherit from `LISTEX::IListExVirtual` and pass a pointer via `LISTEXCREATE::pVirtual` (or [`SetVirtual`](#setvirtual)). All methods have default implementations returning `std::nullopt`, so you only need to override the ones you use:

```cpp
class CMyView : public LISTEX::IListExVirtual {
public:
    auto OnListExGetColors(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEX::LISTEXCOLOR> override {
        if (iSubItem == 1) {
            return LISTEX::LISTEXCOLOR { .clrBk = RGB(0, 220, 220), .clrText = RGB(0, 0, 0) };
        }
        return std::nullopt;
    }

    auto OnListExGetIcon(HWND hWnd, int iItem, int iSubItem) -> std::optional<int> override {
        if (iSubItem == 0) {
            return 1; //Index in the LVSIL_SMALL image list.
        }
        return std::nullopt;
    }

    auto OnListExGetTooltips(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEX::LISTEXTOOLTIPS> override {
        return LISTEX::LISTEXTOOLTIPS { .wsvText = L"Cell tooltip text...", .wsvCaption = L"Tooltip caption" };
    }
};
```
*(Note: Ensure any string backing `LISTEXTOOLTIPS::wsvText` and `wsvCaption` remains valid for the duration of the `OnListExGetTooltips` call, as `CListEx` copies both views immediately.)*

---

## Sorting
To enable sorting, set `LISTEXCREATE::fSortable = true` (or call [`SetSortable`](#setsortable)). Clicking a column header sorts the list by that column. By default, **CListEx** performs lexicographical sorting (`EListExSortMode::SORT_LEX`), and also supports numeric/hex sorting (`EListExSortMode::SORT_NUMERIC`) or a custom comparison callback.

---

## Editing Cells
By default, **CListEx** is read-only. To allow in-place cell editing, call [`SetColumnEditable`](#setcolumneditable) for each column you want to make editable. Set `LISTEXCREATE::fEditSingleClick = true` to trigger editing on a single click instead of a double-click.

---

## Data Alignment
Unlike a standard Win32 ListView - which forces the header and cell data to share the same alignment - **CListEx** lets you set them independently via the `iDataAlign` parameter in [`InsertColumn`](#insertcolumn) or by calling [`SetColumnDataAlign`](#setcolumndataalign).

---

## Public Structures & Enums

### EListExSortMode
```cpp
enum class EListExSortMode : std::uint8_t {
    SORT_LEX, SORT_NUMERIC
};
```
Defines the built-in sorting behavior for columns (`SORT_LEX` for lexicographical string comparison; `SORT_NUMERIC` for 64-bit integer/hex comparison via `StrToInt64ExW`).

### LISTEXCOLOR
```cpp
struct LISTEXCOLOR {
    COLORREF clrBk { CLR_INVALID };   //Background color.
    COLORREF clrText { CLR_INVALID }; //Text color.
};
using PLISTEXCOLOR = const LISTEXCOLOR*;
```
Represents background and text colors for an individual cell. Leave either member as `CLR_INVALID` to fall back to the list's default row/text color.

### LISTEXTOOLTIPS
```cpp
struct LISTEXTOOLTIPS {
    std::wstring_view wsvText;
    std::wstring_view wsvCaption;
};
```
Returned by `IListExVirtual::OnListExGetTooltips` to specify the tooltip body (`wsvText`) and optional title (`wsvCaption`) for a cell.

### LISTEXDATAINFO
```cpp
struct LISTEXDATAINFO {
    NMHDR        hdr { };
    std::wstring wstrData;            //Text that is set, or initial text in LISTEX_MSG_EDITBEGIN.
    HWND         hWndEdit { };        //Handle of the in-place edit box control.
    int          iItem { };
    int          iSubItem { };
    bool         fAllowEdit { true }; //Allow cell editing or not, in case of LISTEX_MSG_EDITBEGIN.
};
using PLISTEXDATAINFO = LISTEXDATAINFO*;
```
Passed via `lParam` in [`LISTEX_MSG_EDITBEGIN`](#listex_msg_editbegin) and [`LISTEX_MSG_SETDATA`](#listex_msg_setdata) notifications.

### LISTEXLINKINFO
```cpp
struct LISTEXLINKINFO {
    NMHDR        hdr { };
    std::wstring wstrLinkText; //Link URL/target text from <link="...">.
    POINT        ptClick { };  //Client coordinates where the link was clicked.
    int          iItem { };
    int          iSubItem { };
};
using PLISTEXLINKINFO = LISTEXLINKINFO*;
```
Passed via `lParam` in [`LISTEX_MSG_LINKCLICK`](#listex_msg_linkclick) notifications when a user clicks an embedded hyperlink.

### LISTEXCOLORS
```cpp
struct LISTEXCOLORS {
    COLORREF clrListText { GetSysColor(COLOR_WINDOWTEXT) };                //List text color.
    COLORREF clrListTextLink { RGB(0, 0, 200) };                           //List hyperlink text color.
    COLORREF clrListTextSel { GetSysColor(COLOR_HIGHLIGHTTEXT) };          //Selected item text color.
    COLORREF clrListTextLinkSel { RGB(250, 250, 250) };                    //Hyperlink text color in selected cell.
    COLORREF clrListBkOdd { GetSysColor(COLOR_WINDOW) };                   //Background color of odd rows.
    COLORREF clrListBkEven { GetSysColor(COLOR_WINDOW) };                  //Background color of even rows.
    COLORREF clrListBkSel { GetSysColor(COLOR_HIGHLIGHT) };                //Selected item background color.
    COLORREF clrListGrid { RGB(220, 220, 220) };                           //List grid line color.
    COLORREF clrTooltipText { CLR_INVALID };                               //Tooltip text color (CLR_INVALID for theme default).
    COLORREF clrTooltipBk { CLR_INVALID };                                 //Tooltip background color (CLR_INVALID for theme default).
    COLORREF clrHdrText { GetSysColor(COLOR_WINDOWTEXT) };                 //Header text color.
    COLORREF clrHdrBk { GetSysColor(COLOR_WINDOW) };                       //Header background color.
    COLORREF clrHdrHglInact { GetSysColor(COLOR_GRADIENTINACTIVECAPTION) };//Header hover highlight color.
    COLORREF clrHdrHglAct { GetSysColor(COLOR_GRADIENTACTIVECAPTION) };    //Header pressed highlight color.
    COLORREF clrNWABk { GetSysColor(COLOR_WINDOW) };                       //Background color of non-working area.
};
using PCLISTEXCOLORS = const LISTEXCOLORS*;
```
Configures all color attributes for the list body, selection, grid lines, tooltips, and header control.

### LISTEXCREATE
```cpp
struct LISTEXCREATE {
    HWND            hWndParent { };          //Parent window.
    PCLISTEXCOLORS  pColors { };             //CListEx colors (nullptr for defaults).
    IListExVirtual* pVirtual { };            //Virtual interface pointer.
    const LOGFONTW* pLFList { };             //CListEx LOGFONT (nullptr for system UI font).
    const LOGFONTW* pLFHdr { };              //Header LOGFONT (nullptr for system UI font).
    RECT            rect { };                //Initial window rect.
    POINT           ptTTOffset { .x { 3 }, .y { -20 } }; //Tooltip offset from cursor (ignored for TTS_BALLOON).
    UINT            uID { };                 //CListEx control ID.
    DWORD           dwStyle { };             //Window styles.
    DWORD           dwExStyle { };           //Extended window styles.
    DWORD           dwTTStyleCell { };       //Cell tooltip window styles.
    DWORD           dwTTStyleLink { };       //Link tooltip window styles.
    DWORD           dwTTDelayTime { };       //Tooltip delay before showing, in ms.
    DWORD           dwTTShowTime { 5000 };   //Tooltip display duration, in ms.
    DWORD           dwGridWidth { 1 };       //Width of list grid lines in logical pixels (0 to disable).
    DWORD           dwHdrHeight { };         //Header height in logical pixels (0 for automatic).
    float           flSizeFontList { 9.F };  //List font size in logical points.
    float           flSizeFontHdr { 9.F };   //Header font size in logical points.
    bool            fDialogCtrl { false };   //True when attaching to an existing dialog control.
    bool            fSortable { false };     //Enable column sorting on header click.
    bool            fLinks { false };        //Enable embedded <link="..."> parsing and interaction.
    bool            fLinkUnderline { true }; //Draw hyperlinks underlined.
    bool            fLinkTooltip { true };   //Show tooltips when hovering over hyperlinks.
    bool            fLinkCursor { true };    //Show hand cursor when hovering over hyperlinks.
    bool            fHighLatency { false };  //Defer redraw while dragging scrollbar thumb in virtual mode.
    bool            fEditSingleClick { false }; //Trigger cell editing on single click instead of double-click.
};
```
Initialization parameters passed to [`Create`](#create).

### LISTEXHDRICON
```cpp
struct LISTEXHDRICON {
    POINT pt { };              //Top-left offset of the icon within the header item rect.
    int   iIndex { -1 };       //Icon index in the header's image list (-1 for none).
    bool  fClickable { true }; //Send LISTEX_MSG_HDRICONCLICK when clicked.
};
```
Configures an icon displayed inside a column header via [`SetHeaderIcon`](#setheadericon).

---

## Public Methods

### Create
```cpp
bool Create(const LISTEXCREATE& lc);
```
Creates (or subclasses, when `lc.fDialogCtrl == true`) the list control, initializes fonts, tooltips, and header subclassing, and hooks `WM_DRAWITEM`/`WM_MEASUREITEM` on the parent window. Returns `true` on success.

### CreateDialogCtrl
```cpp
void CreateDialogCtrl(UINT uCtrlID, HWND hWndParent);
```
Convenience wrapper around [`Create`](#create) for attaching `CListEx` to an existing ListView control (`uCtrlID`) inside a dialog (`hWndParent`).

### InsertColumn
```cpp
auto InsertColumn(int iColumn, LPCWSTR pwszName, int iFormat = LVCFMT_LEFT, int iWidth = -1,
    int iSubItem = -1, int iDataAlign = LVCFMT_LEFT, bool fEditable = false) -> int;
auto InsertColumn(int iColumn, const LVCOLUMNW* pColumn, int iDataAlign, bool fEditable = false) -> int;
auto InsertColumn(int iColumn, const LVCOLUMNW* pColumn) -> int;
```
Inserts a new column at `iColumn` and returns its index (or `-1` on failure). The extended overloads allow setting the cell data alignment (`iDataAlign`) independently of the header alignment (`iFormat`), as well as initial editability (`fEditable`).

### InsertItem
```cpp
auto InsertItem(int iItem, LPCWSTR pwszName) -> int;
auto InsertItem(int iItem, LPCWSTR pwszName, int iImage) -> int;
auto InsertItem(UINT uMask, int iItem, LPCWSTR pwszName, UINT uState, UINT uStateMask, int iImage, LPARAM lParam) -> int;
auto InsertItem(const LVITEMW* pItem) -> int;
```
Inserts a new row at `iItem` and returns its index (or `-1` on failure).

### HideColumn
```cpp
void HideColumn(int iColumn, bool fHide);
```
Hides (`true`) or restores (`false`) `iColumn` while preserving its logical width across DPI changes and column drag-reordering. Use `IsColumnHidden` and `GetHiddenColumnCount` to query hidden state.

### SetColors
```cpp
void SetColors(const LISTEXCOLORS& lcs);
```
Applies a new [`LISTEXCOLORS`](#listexcolors) palette to the list body, grid lines, tooltips, and header, then redraws the control.

### SetColumnDataAlign
```cpp
void SetColumnDataAlign(int iColumn, int iAlign);
```
Sets cell text alignment (`LVCFMT_LEFT`, `LVCFMT_CENTER`, or `LVCFMT_RIGHT`) for `iColumn` independently of the header text alignment. Use `GetColumnDataAlign` to query the current alignment.

### SetColumnEditable
```cpp
void SetColumnEditable(int iColumn, bool fEditable);
```
Enables or disables in-place cell editing for `iColumn`. Use `IsColumnEditable` to query editability.

### SetColumnSortMode
```cpp
void SetColumnSortMode(int iColumn, bool fSortable, EListExSortMode eSortMode = EListExSortMode::SORT_LEX);
```
Configures per-column sortability and overrides the default [`EListExSortMode`](#elistexsortmode) for `iColumn`. Use `IsColumnSortable` and `GetColumnSortMode` to query these settings.

### SetHeaderColor
```cpp
void SetHeaderColor(int iColumn, LISTEXCOLOR clr);
```
Sets custom background and text colors for a specific header column using [`LISTEXCOLOR`](#listexcolor).

### SetHeaderIcon
```cpp
void SetHeaderIcon(int iColumn, const LISTEXHDRICON& hi);
```
Sets an icon from the header's image list (`SetHeaderImageList`) on `iColumn`:
```cpp
m_myList.SetHeaderIcon(0, { .pt = { 4, 4 }, .iIndex = 0, .fClickable = true });
```
To remove an icon from a column, pass `.iIndex = -1`. When `fClickable` is `true`, clicking the icon sends [`LISTEX_MSG_HDRICONCLICK`](#listex_msg_hdriconclick).

### SetHeaderHeight
```cpp
void SetHeaderHeight(DWORD dwHeight);
```
Sets the header height in pixels and updates the list layout. Use `GetHeaderHeight` to query the current height.

### SetSortable
```cpp
void SetSortable(bool fSortable, PFNLVCOMPARE pfnCompare = nullptr, EListExSortMode eSortMode = EListExSortMode::SORT_LEX);
```
* `fSortable`: Enables or disables header-click sorting. Use `IsSortable` to query whether sorting is currently enabled.
* `pfnCompare`: Optional custom comparison callback with signature `int CALLBACK CompareFunc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)`. When `nullptr`, **CListEx** uses its built-in comparator (`DefCompareFunc`).
* `eSortMode`: Default sorting mode (`SORT_LEX` or `SORT_NUMERIC`).

### SetVirtual
```cpp
void SetVirtual(IListExVirtual* pVirtual);
```
Attaches or detaches (`nullptr`) an [`IListExVirtual`](#virtual-data-provider-ilistexvirtual) provider and redraws the control.

### SortColumn
```cpp
void SortColumn(int iColumn, bool fAscending);
```
Programmatically sorts `iColumn` in the specified direction (`fAscending`) and updates the header sort arrow. Use `GetSortColumn` and `GetSortAscending` to query the current sort state.

### ResetSort
```cpp
void ResetSort();
```
Clears the active sort column and removes the sort arrow indicator from the header.

---

## Notification Messages
**CListEx** notifies its parent window via `WM_NOTIFY`, where `lParam` points to an `NMHDR`-derived structure and `NMHDR::code` is one of the `LISTEX_MSG_*` constants below.

### LISTEX_MSG_EDITBEGIN
Sent when an in-place edit box is about to open (`lParam` is [`PLISTEXDATAINFO`](#listexdatainfo)). Set `fAllowEdit = false` to cancel editing, or assign a new string to `wstrData` to customize the initial text shown in `hWndEdit`.
```cpp
const auto pLDI = reinterpret_cast<LISTEX::PLISTEXDATAINFO>(lParam);
pLDI->fAllowEdit = false; //Prevent edit box from opening.
```

### LISTEX_MSG_HDRICONCLICK
Sent when a clickable header icon is clicked (`lParam` is `LPNMHEADERW`, where `iItem` is the clicked column index).
```cpp
const auto pNMH = reinterpret_cast<LPNMHEADERW>(lParam);
if (pNMH->hdr.code == LISTEX::LISTEX_MSG_HDRICONCLICK && pNMH->hdr.idFrom == IDC_MY_LIST) {
    int iColumn = pNMH->iItem;
}
```

### LISTEX_MSG_HDRRBTNDOWN
Sent when the right mouse button is pressed over the header (`lParam` is `LPNMHEADERW`, where `iItem` is the clicked column index, or `-1` if outside columns).

### LISTEX_MSG_HDRRBTNUP
Sent when the right mouse button is released over the header (`lParam` is `LPNMHEADERW`, where `iItem` is the clicked column index, or `-1` if outside columns).

### LISTEX_MSG_LINKCLICK
Sent when a hyperlink inside a cell is clicked (`lParam` is [`PLISTEXLINKINFO`](#listexlinkinfo)). Requires `LISTEXCREATE::fLinks = true`.

Hyperlink markup syntax:
```cpp
L"Text with an <link=\"https://example.com\" title=\"Optional tooltip\">embedded link</link>"
```
If `title` is omitted, the `link` attribute value is shown as the tooltip. Both `link` and `title` values must be enclosed in double quotes `""`.

### LISTEX_MSG_SETDATA
Sent when the user confirms an in-place cell edit by pressing **Enter** (`lParam` is [`PLISTEXDATAINFO`](#listexdatainfo), where `wstrData` holds the new `std::wstring` text).
```cpp
const auto pLDI = reinterpret_cast<LISTEX::PLISTEXDATAINFO>(lParam);
const auto& wstrNewText = pLDI->wstrData;
```

---

## Example
Creating a **CListEx** control with a 50px header height and yellow row backgrounds:
```cpp
//Keep m_myList as a class member so it outlives the control HWND.
LISTEX::LISTEXCOLORS colors;
colors.clrListBkOdd  = RGB(255, 255, 0);
colors.clrListBkEven = RGB(255, 255, 0);

LISTEX::LISTEXCREATE lc {
    .hWndParent  = hWndParent,
    .pColors     = &colors,
    .rect        = { 0, 0, 500, 300 },
    .uID         = IDC_MY_LIST,
    .dwHdrHeight = 50
};

m_myList.Create(lc);
m_myList.InsertColumn(0, L"Column 1", LVCFMT_LEFT, 150);
m_myList.InsertItem(0, L"Row 1");
```