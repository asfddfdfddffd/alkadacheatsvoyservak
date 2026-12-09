// ================================================================
//  Alkada Admin Panel  —  Key Generator & Manager
//  C++ / Win32 / GDI  (zero external dependencies)
//
//  Key format:  ALKD-{DURATION}-{RAND6}-{SIG6}
//  Example:     ALKD-3D-K7X2MQ-A3F91C
// ================================================================

#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#define UNICODE 0

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <dwmapi.h>

#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <cstdint>
#include <ctime>
#include <cstdlib>
#include <algorithm>
#include <random>
#include <chrono>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shell32.lib")

// ──────────────────────────────────────────────────────────────
//  MASTER SECRET  (must match LicenseManager.hpp in the cheat)
// ──────────────────────────────────────────────────────────────
static const std::string MASTER_SECRET = "KAROKOZAN_MASTER_SECRET_KEY_2026_V1";

// ──────────────────────────────────────────────────────────────
//  COLORS  (dark purple theme)
// ──────────────────────────────────────────────────────────────
#define C_BG          RGB(8,  8,  12)
#define C_PANEL       RGB(14, 12, 22)
#define C_CARD        RGB(18, 16, 30)
#define C_HEADER      RGB(10,  8, 18)
#define C_ACCENT      RGB(168, 85, 247)
#define C_TEXT        RGB(226, 216, 240)
#define C_TEXTDIM     RGB(148, 133, 170)
#define C_BORDER      RGB(40,  34, 60)
#define C_PURPLE_BTN  RGB(60,  30, 100)
#define C_RED_BTN     RGB(80,  20, 30)

// ──────────────────────────────────────────────────────────────
//  KEY RECORD
// ──────────────────────────────────────────────────────────────
struct KeyRecord {
    std::string key;
    std::string duration;   // "1H","1D","3D","7D","30D","LIFE"
    std::string status;     // "Unused","Active","Expired"
    std::string note;
    std::string created;
    int64_t     exp_ts = 0;
};

// ──────────────────────────────────────────────────────────────
//  FNV-1a hash  (same as LicenseManager.hpp)
// ──────────────────────────────────────────────────────────────
static uint32_t Fnv1a(const std::string& s)
{
    uint32_t h = 2166136261u;
    for (unsigned char c : s) { h ^= c; h *= 16777619u; }
    return h;
}

// ──────────────────────────────────────────────────────────────
//  Random string (A-Z excluding I,O,0,1 — avoids confusion)
// ──────────────────────────────────────────────────────────────
static std::mt19937 g_rng{ std::random_device{}() };

static std::string RandStr(int len)
{
    static const char* cs = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    static const size_t csLen = 32;
    std::uniform_int_distribution<size_t> dist(0, csLen - 1);
    std::string s;
    for (int i = 0; i < len; i++) s += cs[dist(g_rng)];
    return s;
}

// ──────────────────────────────────────────────────────────────
//  Key generator:  ALKD-{DUR}-{RAND6}-{SIG6}
// ──────────────────────────────────────────────────────────────
static std::string GenerateKey(const std::string& durCode)
{
    std::string salt = RandStr(6);
    std::string payload = "ALKD_" + durCode + "_" + salt;
    uint32_t sig = Fnv1a(payload + MASTER_SECRET);

    std::ostringstream oss;
    oss << std::uppercase << std::hex << std::setfill('0') << std::setw(8) << sig;
    std::string sigHex = oss.str().substr(0, 6);

    return "ALKD-" + durCode + "-" + salt + "-" + sigHex;
}

// ──────────────────────────────────────────────────────────────
//  Database  (%APPDATA%\Alkada\keys.dat)
// ──────────────────────────────────────────────────────────────
static std::vector<KeyRecord> g_keys;

static std::string GetDbPath()
{
    char buf[MAX_PATH]{};
    GetEnvironmentVariableA("APPDATA", buf, MAX_PATH);
    std::string dir = std::string(buf) + "\\Alkada";
    CreateDirectoryA(dir.c_str(), nullptr);
    return dir + "\\keys.dat";
}

static void SaveDb()
{
    std::ofstream f(GetDbPath(), std::ios::trunc);
    for (auto& r : g_keys)
        f << r.key << "|" << r.duration << "|" << r.status
          << "|" << r.note << "|" << r.created << "|" << r.exp_ts << "\n";
}

static void LoadDb()
{
    g_keys.clear();
    std::ifstream f(GetDbPath());
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        std::vector<std::string> parts;
        std::istringstream ss(line);
        std::string tok;
        while (std::getline(ss, tok, '|')) parts.push_back(tok);
        if (parts.size() < 6) continue;
        KeyRecord r;
        r.key      = parts[0];
        r.duration = parts[1];
        r.status   = parts[2];
        r.note     = parts[3];
        r.created  = parts[4];
        try { r.exp_ts = std::stoll(parts[5]); } catch(...) {}
        g_keys.push_back(r);
    }
}

static std::string NowStr()
{
    time_t t = time(nullptr);
    char buf[32]{};
    struct tm tm2{};
    localtime_s(&tm2, &t);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tm2);
    return buf;
}

// ──────────────────────────────────────────────────────────────
//  Control IDs
// ──────────────────────────────────────────────────────────────
#define ID_BTN_GEN      101
#define ID_BTN_COPY     102
#define ID_BTN_DEL      103
#define ID_BTN_COPYSEL  104
#define ID_COMBO_DUR    200
#define ID_EDIT_NOTE    201
#define ID_EDIT_KEY     202
#define ID_LISTVIEW     203

// ──────────────────────────────────────────────────────────────
//  Globals
// ──────────────────────────────────────────────────────────────
static HWND  g_hwnd    = nullptr;
static HWND  g_list    = nullptr;
static HWND  g_editKey = nullptr;
static HWND  g_editNote= nullptr;
static HWND  g_cboDur  = nullptr;
static HWND  g_btnGen  = nullptr;
static HWND  g_btnCopy = nullptr;
static HWND  g_btnDel  = nullptr;
static HWND  g_btnCopySel = nullptr;

static HFONT g_fontTitle = nullptr;
static HFONT g_fontMono  = nullptr;
static HFONT g_fontUI    = nullptr;
static HFONT g_fontSm    = nullptr;

static HBRUSH g_brBg     = nullptr;
static HBRUSH g_brCard   = nullptr;
static HBRUSH g_brPanel  = nullptr;
static HBRUSH g_brHeader = nullptr;

// ──────────────────────────────────────────────────────────────
//  GDI draw helpers
// ──────────────────────────────────────────────────────────────
static void FillRoundRect(HDC dc, RECT rc, int r, COLORREF col)
{
    HBRUSH br = CreateSolidBrush(col);
    HPEN   pn = CreatePen(PS_NULL, 0, 0);
    HBRUSH ob = (HBRUSH)SelectObject(dc, br);
    HPEN   op = (HPEN)  SelectObject(dc, pn);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, r, r);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(br); DeleteObject(pn);
}

static void DrawRoundBorder(HDC dc, RECT rc, int r, COLORREF col)
{
    HPEN   pn = CreatePen(PS_SOLID, 1, col);
    HBRUSH ob = (HBRUSH)SelectObject(dc, GetStockObject(NULL_BRUSH));
    HPEN   op = (HPEN)  SelectObject(dc, pn);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, r, r);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(pn);
}

static void HLine(HDC dc, int x1, int x2, int y, COLORREF col)
{
    HPEN pn = CreatePen(PS_SOLID, 1, col);
    HPEN op = (HPEN)SelectObject(dc, pn);
    MoveToEx(dc, x1, y, nullptr);
    LineTo(dc, x2, y);
    SelectObject(dc, op);
    DeleteObject(pn);
}

static void GdiText(HDC dc, const char* text, RECT rc, COLORREF col, HFONT font, UINT fmt = DT_LEFT | DT_SINGLELINE | DT_VCENTER)
{
    HFONT of = (HFONT)SelectObject(dc, font);
    SetTextColor(dc, col);
    SetBkMode(dc, TRANSPARENT);
    DrawTextA(dc, text, -1, &rc, fmt);
    SelectObject(dc, of);
}

// ──────────────────────────────────────────────────────────────
//  ListView helper — set subitem text (avoids ListView_SetItemTextA macro issues)
// ──────────────────────────────────────────────────────────────
static void LvSetText(HWND lv, int row, int col, const char* text)
{
    LVITEMA lvi{};
    lvi.mask    = LVIF_TEXT;
    lvi.iItem   = row;
    lvi.iSubItem = col;
    lvi.pszText  = (LPSTR)text;
    SendMessageA(lv, LVM_SETITEMA, 0, (LPARAM)&lvi);
}

// ──────────────────────────────────────────────────────────────
//  Refresh ListView
// ──────────────────────────────────────────────────────────────
static void RefreshList()
{
    SendMessageA(g_list, LVM_DELETEALLITEMS, 0, 0);

    for (int i = 0; i < (int)g_keys.size(); i++)
    {
        auto& r = g_keys[i];

        // Row 0: key string
        LVITEMA lvi{};
        lvi.mask     = LVIF_TEXT;
        lvi.iItem    = i;
        lvi.iSubItem = 0;
        lvi.pszText  = (LPSTR)r.key.c_str();
        SendMessageA(g_list, LVM_INSERTITEMA, 0, (LPARAM)&lvi);

        // Duration display
        const char* durDisp = r.duration.c_str();
        if      (r.duration == "1H")   durDisp = "1 Hour";
        else if (r.duration == "1D")   durDisp = "1 Day";
        else if (r.duration == "3D")   durDisp = "3 Days";
        else if (r.duration == "7D")   durDisp = "7 Days";
        else if (r.duration == "30D")  durDisp = "30 Days";
        else if (r.duration == "LIFE") durDisp = "Lifetime";

        // Status display
        const char* statDisp =
            (r.status == "Active")  ? "Active"  :
            (r.status == "Expired") ? "Expired" : "Unused";

        LvSetText(g_list, i, 1, durDisp);
        LvSetText(g_list, i, 2, statDisp);
        LvSetText(g_list, i, 3, r.created.c_str());
        LvSetText(g_list, i, 4, r.note.c_str());
    }
}

// ──────────────────────────────────────────────────────────────
//  Clipboard helper
// ──────────────────────────────────────────────────────────────
static void CopyToClipboard(HWND owner, const std::string& text)
{
    if (!OpenClipboard(owner)) return;
    EmptyClipboard();
    size_t   sz = text.size() + 1;
    HGLOBAL hg  = GlobalAlloc(GMEM_MOVEABLE, sz);
    if (hg) {
        memcpy(GlobalLock(hg), text.c_str(), sz);
        GlobalUnlock(hg);
        SetClipboardData(CF_TEXT, hg);
    }
    CloseClipboard();
}

// ──────────────────────────────────────────────────────────────
//  Actions
// ──────────────────────────────────────────────────────────────
static void DoGenerate()
{
    int sel = (int)SendMessageA(g_cboDur, CB_GETCURSEL, 0, 0);
    const char* durCodes[] = { "1H","1D","3D","7D","30D","LIFE" };
    if (sel < 0 || sel > 5) sel = 2;
    std::string dur = durCodes[sel];

    std::string key = GenerateKey(dur);

    char noteBuf[256]{};
    GetWindowTextA(g_editNote, noteBuf, 255);

    KeyRecord r;
    r.key      = key;
    r.duration = dur;
    r.status   = "Unused";
    r.note     = noteBuf;
    r.created  = NowStr();
    r.exp_ts   = 0;

    g_keys.insert(g_keys.begin(), r);
    SaveDb();

    SetWindowTextA(g_editKey, key.c_str());
    RefreshList();
}

static void DoCopy()
{
    char buf[256]{};
    GetWindowTextA(g_editKey, buf, 255);
    if (!buf[0]) return;
    CopyToClipboard(g_hwnd, buf);
    MessageBoxA(g_hwnd, buf, "Key Copied to Clipboard", MB_OK | MB_ICONINFORMATION);
}

static void DoCopySelected()
{
    int idx = (int)SendMessageA(g_list, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    if (idx < 0 || idx >= (int)g_keys.size()) {
        MessageBoxA(g_hwnd, "Select a key from the list first.", "No Selection", MB_OK | MB_ICONWARNING);
        return;
    }
    CopyToClipboard(g_hwnd, g_keys[idx].key);
    MessageBoxA(g_hwnd, g_keys[idx].key.c_str(), "Key Copied", MB_OK | MB_ICONINFORMATION);
}

static void DoDelete()
{
    int idx = (int)SendMessageA(g_list, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    if (idx < 0 || idx >= (int)g_keys.size()) {
        MessageBoxA(g_hwnd, "Select a key to delete.", "No Selection", MB_OK | MB_ICONWARNING);
        return;
    }
    std::string msg = "Delete this key?\n\n" + g_keys[idx].key + "\n\nThis cannot be undone.";
    if (MessageBoxA(g_hwnd, msg.c_str(), "Confirm Delete", MB_YESNO | MB_ICONWARNING) == IDYES) {
        g_keys.erase(g_keys.begin() + idx);
        SaveDb();
        RefreshList();
    }
}

// ──────────────────────────────────────────────────────────────
//  Layout helper — repositions all child controls
// ──────────────────────────────────────────────────────────────
static void DoLayout()
{
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    int W = rc.right;
    int H = rc.bottom;

    // Duration combo
    SetWindowPos(g_cboDur,    nullptr, 130, 108, 280, 160, SWP_NOZORDER);
    // Note
    SetWindowPos(g_editNote,  nullptr, 140, 148, 220, 24,  SWP_NOZORDER);
    // Key display
    SetWindowPos(g_editKey,   nullptr, 26, 180, W - 220, 26, SWP_NOZORDER);
    // Generate
    SetWindowPos(g_btnGen,    nullptr, W - 188, 180, 86, 26, SWP_NOZORDER);
    // Copy (top)
    SetWindowPos(g_btnCopy,   nullptr, W - 96,  180, 82, 26, SWP_NOZORDER);
    // ListView
    SetWindowPos(g_list,      nullptr, 26, 262, W - 52, H - 328, SWP_NOZORDER);
    // Bottom buttons
    SetWindowPos(g_btnCopySel,nullptr, 26,     H - 54, 100, 30, SWP_NOZORDER);
    SetWindowPos(g_btnDel,    nullptr, 132,    H - 54, 100, 30, SWP_NOZORDER);

    InvalidateRect(g_hwnd, nullptr, TRUE);
}

// ──────────────────────────────────────────────────────────────
//  WM_PAINT
// ──────────────────────────────────────────────────────────────
static void OnPaint(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);

    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right;

    // ── Background ──
    FillRect(dc, &rc, g_brBg);

    // ── Header bar ──
    RECT hdr = { 0, 0, W, 62 };
    FillRect(dc, &hdr, g_brHeader);
    HLine(dc, 0, W, 62, C_BORDER);

    // Accent strip on left of header
    RECT strip = { 0, 0, 4, 62 };
    FillRect(dc, &strip, CreateSolidBrush(C_ACCENT));

    GdiText(dc, "ALKADA  ADMIN  DASHBOARD",
        { 20, 12, 600, 50 }, C_ACCENT, g_fontTitle,
        DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    GdiText(dc, "Key Generator & Subscription Manager",
        { W - 380, 18, W - 12, 50 }, C_TEXTDIM, g_fontSm,
        DT_RIGHT | DT_SINGLELINE | DT_VCENTER);

    // ── Generator card ──
    RECT card1 = { 14, 74, W - 14, 218 };
    FillRoundRect(dc, card1, 8, C_CARD);
    DrawRoundBorder(dc, card1, 8, C_BORDER);

    GdiText(dc, "  Generate New Key",
        { 26, 80, 320, 104 }, RGB(216, 180, 254), g_fontUI,
        DT_LEFT | DT_SINGLELINE | DT_VCENTER);
    HLine(dc, 26, W - 26, 104, C_BORDER);

    GdiText(dc, "Duration:", { 26, 108, 128, 132 }, C_TEXTDIM, g_fontSm,
        DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    GdiText(dc, "Customer Note:", { 26, 148, 138, 172 }, C_TEXTDIM, g_fontSm,
        DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    // ── Dashboard card ──
    RECT card2 = { 14, 228, W - 14, rc.bottom - 44 };
    FillRoundRect(dc, card2, 8, C_CARD);
    DrawRoundBorder(dc, card2, 8, C_BORDER);

    GdiText(dc, "  Keys Dashboard & User Control",
        { 26, 234, 500, 258 }, RGB(216, 180, 254), g_fontUI,
        DT_LEFT | DT_SINGLELINE | DT_VCENTER);
    HLine(dc, 26, W - 26, 258, C_BORDER);

    EndPaint(hwnd, &ps);
}

// ──────────────────────────────────────────────────────────────
//  Colour child controls
// ──────────────────────────────────────────────────────────────
static HBRUSH OnCtlColor(HDC dc)
{
    SetTextColor(dc, C_TEXT);
    SetBkColor(dc, C_CARD);
    return g_brCard;
}

// ──────────────────────────────────────────────────────────────
//  Main window procedure
// ──────────────────────────────────────────────────────────────
static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN_GEN:     DoGenerate();     break;
        case ID_BTN_COPY:    DoCopy();         break;
        case ID_BTN_DEL:     DoDelete();       break;
        case ID_BTN_COPYSEL: DoCopySelected(); break;
        }
        break;

    case WM_PAINT:
        OnPaint(hwnd);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_SIZE:
        DoLayout();
        break;

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        return (LRESULT)OnCtlColor((HDC)wp);

    case WM_CTLCOLORBTN:
        SetTextColor((HDC)wp, C_TEXT);
        SetBkColor((HDC)wp, C_PANEL);
        return (LRESULT)g_brPanel;

    case WM_GETMINMAXINFO:
    {
        auto* m = (MINMAXINFO*)lp;
        m->ptMinTrackSize = { 820, 580 };
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

// ──────────────────────────────────────────────────────────────
//  Create fonts & brushes
// ──────────────────────────────────────────────────────────────
static void CreateResources(HINSTANCE hInst)
{
    (void)hInst;
    g_brBg     = CreateSolidBrush(C_BG);
    g_brCard   = CreateSolidBrush(C_CARD);
    g_brPanel  = CreateSolidBrush(C_PANEL);
    g_brHeader = CreateSolidBrush(C_HEADER);

    auto MkFont = [](int sz, int weight, const char* name) {
        return CreateFontA(sz, 0, 0, 0, weight, 0, 0, 0,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, name);
    };

    g_fontTitle = MkFont(20, FW_BOLD,   "Segoe UI");
    g_fontUI    = MkFont(14, FW_BOLD,   "Segoe UI");
    g_fontSm    = MkFont(12, FW_NORMAL, "Segoe UI");
    g_fontMono  = MkFont(14, FW_BOLD,   "Consolas");
}

static void DestroyResources()
{
    DeleteObject(g_brBg);    DeleteObject(g_brCard);
    DeleteObject(g_brPanel); DeleteObject(g_brHeader);
    DeleteObject(g_fontTitle); DeleteObject(g_fontUI);
    DeleteObject(g_fontSm);  DeleteObject(g_fontMono);
}

// ──────────────────────────────────────────────────────────────
//  Build ListView columns
// ──────────────────────────────────────────────────────────────
static void BuildListColumns()
{
    struct ColDef { const char* title; int width; int fmt; };
    static const ColDef cols[] = {
        { "Key Code",     220, LVCFMT_LEFT   },
        { "Duration",      90, LVCFMT_CENTER },
        { "Status",       110, LVCFMT_CENTER },
        { "Created At",   140, LVCFMT_LEFT   },
        { "Note / User",  200, LVCFMT_LEFT   },
    };

    for (int i = 0; i < 5; i++) {
        LVCOLUMNA c{};
        c.mask    = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        c.pszText = (LPSTR)cols[i].title;
        c.cx      = cols[i].width;
        c.fmt     = cols[i].fmt;
        SendMessageA(g_list, LVM_INSERTCOLUMNA, (WPARAM)i, (LPARAM)&c);
    }
}

// ──────────────────────────────────────────────────────────────
//  Entry point
// ──────────────────────────────────────────────────────────────
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int)
{
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    CreateResources(hInst);

    // Register window class
    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorA(nullptr, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = g_brBg;
    wc.lpszClassName = "AlkadaAdminWnd";
    wc.hIcon         = LoadIconA(nullptr, (LPCSTR)IDI_APPLICATION);
    wc.hIconSm       = wc.hIcon;
    RegisterClassExA(&wc);

    // Main window
    g_hwnd = CreateWindowExA(
        WS_EX_APPWINDOW,
        "AlkadaAdminWnd",
        "Alkada  —  Admin Key Manager",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 920, 660,
        nullptr, nullptr, hInst, nullptr);

    // Duration ComboBox
    g_cboDur = CreateWindowExA(0, "COMBOBOX", nullptr,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        130, 108, 280, 160, g_hwnd, (HMENU)ID_COMBO_DUR, hInst, nullptr);
    SendMessageA(g_cboDur, WM_SETFONT, (WPARAM)g_fontUI, TRUE);
    for (const char* s : { "1 Hour","1 Day","3 Days","7 Days","30 Days","Lifetime" })
        SendMessageA(g_cboDur, CB_ADDSTRING, 0, (LPARAM)s);
    SendMessageA(g_cboDur, CB_SETCURSEL, 2, 0); // default: 3 Days

    // Note entry
    g_editNote = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", nullptr,
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        140, 148, 220, 24, g_hwnd, (HMENU)ID_EDIT_NOTE, hInst, nullptr);
    SendMessageA(g_editNote, WM_SETFONT, (WPARAM)g_fontUI, TRUE);

    // Key display (read-only)
    g_editKey = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "ALKD-...",
        WS_CHILD | WS_VISIBLE | ES_READONLY | ES_CENTER | ES_AUTOHSCROLL,
        26, 180, 680, 26, g_hwnd, (HMENU)ID_EDIT_KEY, hInst, nullptr);
    SendMessageA(g_editKey, WM_SETFONT, (WPARAM)g_fontMono, TRUE);

    // Generate button
    g_btnGen = CreateWindowExA(0, "BUTTON", "Generate Key",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        730, 180, 90, 26, g_hwnd, (HMENU)ID_BTN_GEN, hInst, nullptr);
    SendMessageA(g_btnGen, WM_SETFONT, (WPARAM)g_fontSm, TRUE);

    // Copy (top) button
    g_btnCopy = CreateWindowExA(0, "BUTTON", "Copy Key",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        826, 180, 80, 26, g_hwnd, (HMENU)ID_BTN_COPY, hInst, nullptr);
    SendMessageA(g_btnCopy, WM_SETFONT, (WPARAM)g_fontSm, TRUE);

    // ListView
    g_list = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWA,
        nullptr,
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL,
        26, 262, 860, 280,
        g_hwnd, (HMENU)ID_LISTVIEW, hInst, nullptr);
    SendMessageA(g_list, WM_SETFONT, (WPARAM)g_fontUI, TRUE);
    SendMessageA(g_list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    // Dark ListView colours
    SendMessageA(g_list, LVM_SETBKCOLOR,     0, (LPARAM)C_CARD);
    SendMessageA(g_list, LVM_SETTEXTBKCOLOR, 0, (LPARAM)C_CARD);
    SendMessageA(g_list, LVM_SETTEXTCOLOR,   0, (LPARAM)C_TEXT);

    BuildListColumns();

    // Bottom action buttons
    g_btnCopySel = CreateWindowExA(0, "BUTTON", "Copy Key",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        26, 580, 100, 30, g_hwnd, (HMENU)ID_BTN_COPYSEL, hInst, nullptr);
    SendMessageA(g_btnCopySel, WM_SETFONT, (WPARAM)g_fontUI, TRUE);

    g_btnDel = CreateWindowExA(0, "BUTTON", "Delete Key",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        132, 580, 100, 30, g_hwnd, (HMENU)ID_BTN_DEL, hInst, nullptr);
    SendMessageA(g_btnDel, WM_SETFONT, (WPARAM)g_fontUI, TRUE);

    // Dark title bar (Win10/11)
    BOOL dark = TRUE;
    DwmSetWindowAttribute(g_hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));

    // Load DB and populate
    LoadDb();
    RefreshList();
    DoGenerate(); // pre-generate a fresh key

    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);
    DoLayout();

    // Message loop
    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    DestroyResources();
    return 0;
}
