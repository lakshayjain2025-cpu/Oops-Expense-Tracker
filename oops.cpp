#include <windows.h>
#include <commctrl.h>
#include <vector>
#include <map>
#include <string>
#include <sstream>
#include <cctype>
using namespace std;
#pragma comment(lib, "Comctl32.lib")

class Expense {
protected:
    string date, category, description;
    float amount;

public:
    Expense(string d, string c, string desc, float amt)
        : date(d), category(c), description(desc), amount(amt) {}

    string getDate() { return date; }
    string getCategory() { return category; }
    string getDescription() { return description; }
    float getAmount() { return amount; }

    virtual string toString() = 0;
    virtual ~Expense() {}
};

class RegularExpense : public Expense {
public:
    RegularExpense(string d, string c, string desc, float amt)
        : Expense(d, c, desc, amt) {}

    string toString() override {
        stringstream ss;
        ss << date << " | " << category << " | " << description << " | Rs." << amount;
        return ss.str();
    }
};

class RecurringExpense : public Expense {
    string frequency;

public:
    RecurringExpense(string d, string c, string desc, float amt, string f)
        : Expense(d, c, desc, amt), frequency(f) {}

    string toString() override {
        stringstream ss;
        ss << date << " | " << category << " | " << description
           << " | Rs." << amount << " [" << frequency << "]";
        return ss.str();
    }
};

class Budget {
    map<string, float> limits;

public:
    void setLimit(string cat, float limit) {
        limits[cat] = limit;
    }

    float getLimit(string cat) {
        if (limits.count(cat)) return limits[cat];
        return 0;
    }
};

class User {
    string name;
    vector<Expense*> expenses;
    Budget budget;

public:
    User(string n) : name(n) {}

    void addExpense(Expense* e) {
        expenses.push_back(e);
    }

    vector<Expense*>& getExpenses() {
        return expenses;
    }

    ~User() {
        for (auto e : expenses) delete e;
    }
};

User user("Lakshay");

HWND hDate, hCategory, hDesc, hAmount, hList, hBtnAdd, hHeader, hSubHeader, hInlineMsg;
HWND hLblDate, hLblCategory, hLblDesc, hLblAmount, hLblList, hBtnDelete, hSummary;

HFONT gFontUI = NULL;
HFONT gFontTitle = NULL;
HBRUSH gBrushBackground = NULL;
HBRUSH gBrushCard = NULL;
HBRUSH gBrushInput = NULL;

COLORREF kColorBackgroundTop = RGB(12, 18, 36);
COLORREF kColorBackgroundBottom = RGB(20, 31, 56);
COLORREF kColorCard = RGB(30, 44, 74);
COLORREF kColorCardBorder = RGB(58, 78, 116);
COLORREF kColorTextPrimary = RGB(236, 242, 255);
COLORREF kColorTextSecondary = RGB(163, 178, 210);
COLORREF kColorInputBg = RGB(23, 35, 61);
COLORREF kColorInputText = RGB(228, 236, 255);
COLORREF kColorInputPlaceholder = RGB(132, 151, 188);
COLORREF kColorSuccess = RGB(88, 214, 141);
COLORREF kColorError = RGB(255, 124, 124);
COLORREF kColorButton = RGB(113, 92, 255);
COLORREF kColorButtonHover = RGB(138, 116, 255);

const int kMargin = 24;
const int kGutter = 16;
const int kHeaderHeight = 70;
const int kLabelHeight = 24;
const int kInputHeight = 36;
const int kButtonHeight = 36;

enum ControlIds {
    IDC_ADD_EXPENSE = 1001,
    IDC_DELETE_EXPENSE = 1002,
    IDC_DATE = 1101,
    IDC_CATEGORY = 1102,
    IDC_DESC = 1103,
    IDC_AMOUNT = 1104,
    IDC_EXPENSE_TABLE = 1105
};

bool gDatePlaceholder = true;
bool gCategoryPlaceholder = true;
bool gDescPlaceholder = true;
bool gAmountPlaceholder = true;
bool gButtonHot = false;
COLORREF gInlineMsgColor = kColorTextSecondary;
int gSortColumn = 0;
bool gSortAscending = true;
COLORREF BlendColor(COLORREF a, COLORREF b, float t) {
    int r = (int)((1.0f - t) * GetRValue(a) + t * GetRValue(b));
    int g = (int)((1.0f - t) * GetGValue(a) + t * GetGValue(b));
    int bb = (int)((1.0f - t) * GetBValue(a) + t * GetBValue(b));
    return RGB(r, g, bb);
}


string trim(const string& s) {
    size_t start = 0;
    while (start < s.size() && isspace((unsigned char)s[start])) start++;
    size_t end = s.size();
    while (end > start && isspace((unsigned char)s[end - 1])) end--;
    return s.substr(start, end - start);
}

string formatDateForDisplay(const string& input) {
    string v = trim(input);
    if (v.size() == 10 && v[4] == '-' && v[7] == '-') {
        string yyyy = v.substr(0, 4);
        string mm = v.substr(5, 2);
        string dd = v.substr(8, 2);
        return dd + " " + mm + " " + yyyy;
    }
    return v;
}

bool parseAmount(const string& s, float& outAmount) {
    string v = trim(s);
    if (v.empty()) return false;
    try {
        size_t idx = 0;
        outAmount = stof(v, &idx);
        if (idx != v.size()) return false;
        return outAmount > 0;
    }
    catch (...) {
        return false;
    }
}

string getText(HWND hEdit) {
    char buf[256];
    GetWindowText(hEdit, buf, 256);
    return string(buf);
}

string getUserText(HWND hEdit, bool isPlaceholder) {
    if (isPlaceholder) return "";
    return trim(getText(hEdit));
}

void setInlineMessage(const char* msg, COLORREF color) {
    gInlineMsgColor = color;
    SetWindowText(hInlineMsg, msg);
    InvalidateRect(hInlineMsg, NULL, TRUE);
}

void setPlaceholder(HWND hEdit, const char* text, bool& flag) {
    SetWindowText(hEdit, text);
    flag = true;
    InvalidateRect(hEdit, NULL, TRUE);
}

void clearPlaceholderOnFocus(HWND hEdit, bool& flag) {
    if (flag) {
        SetWindowText(hEdit, "");
        flag = false;
        InvalidateRect(hEdit, NULL, TRUE);
    }
}

void restorePlaceholderIfEmpty(HWND hEdit, const char* text, bool& flag) {
    string current = trim(getText(hEdit));
    if (current.empty()) {
        setPlaceholder(hEdit, text, flag);
    } else {
        flag = false;
    }
}

void HandleEditFocus(HWND editHandle, UINT code) {
    if (editHandle == hDate) {
        if (code == EN_SETFOCUS) clearPlaceholderOnFocus(hDate, gDatePlaceholder);
        if (code == EN_KILLFOCUS) restorePlaceholderIfEmpty(hDate, "DD-MM-YYYY", gDatePlaceholder);
    } else if (editHandle == hCategory) {
        if (code == EN_SETFOCUS) clearPlaceholderOnFocus(hCategory, gCategoryPlaceholder);
        if (code == EN_KILLFOCUS) restorePlaceholderIfEmpty(hCategory, "e.g. Food, Travel, Utilities", gCategoryPlaceholder);
    } else if (editHandle == hDesc) {
        if (code == EN_SETFOCUS) clearPlaceholderOnFocus(hDesc, gDescPlaceholder);
        if (code == EN_KILLFOCUS) restorePlaceholderIfEmpty(hDesc, "Short description", gDescPlaceholder);
    } else if (editHandle == hAmount) {
        if (code == EN_SETFOCUS) clearPlaceholderOnFocus(hAmount, gAmountPlaceholder);
        if (code == EN_KILLFOCUS) restorePlaceholderIfEmpty(hAmount, "0.00", gAmountPlaceholder);
    }
}

void UpdateSummaryLabel() {
    double total = 0.0;
    int count = ListView_GetItemCount(hList);
    for (int i = 0; i < count; ++i) {
        LVITEM item = {};
        item.iItem = i;
        item.mask = LVIF_PARAM;
        if (ListView_GetItem(hList, &item) && item.lParam != 0) {
            Expense* e = reinterpret_cast<Expense*>(item.lParam);
            total += e->getAmount();
        }
    }
    char summary[128];
    sprintf_s(summary, "Total: Rs. %.2f", total);
    SetWindowText(hSummary, summary);
}

void InitExpenseTableColumns() {
    LVCOLUMN col = {};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    col.pszText = const_cast<char*>("Date");
    col.cx = 120;
    col.iSubItem = 0;
    ListView_InsertColumn(hList, 0, &col);

    col.pszText = const_cast<char*>("Category");
    col.cx = 130;
    col.iSubItem = 1;
    ListView_InsertColumn(hList, 1, &col);

    col.pszText = const_cast<char*>("Description");
    col.cx = 260;
    col.iSubItem = 2;
    ListView_InsertColumn(hList, 2, &col);

    col.pszText = const_cast<char*>("Amount (Rs.)");
    col.cx = 130;
    col.iSubItem = 3;
    ListView_InsertColumn(hList, 3, &col);
}

void ResizeTableColumns(int tableWidth) {
    if (!hList || tableWidth <= 0) return;
    int dateW = 120;
    int categoryW = 140;
    int amountW = 140;
    int descW = tableWidth - dateW - categoryW - amountW - 8;
    if (descW < 200) descW = 200;

    ListView_SetColumnWidth(hList, 0, dateW);
    ListView_SetColumnWidth(hList, 1, categoryW);
    ListView_SetColumnWidth(hList, 2, descW);
    ListView_SetColumnWidth(hList, 3, amountW);
}

void AddExpenseToTable(Expense* expense) {
    string date = expense->getDate();
    string category = expense->getCategory();
    string desc = expense->getDescription();
    float amount = expense->getAmount();
    char amtBuf[64];
    sprintf_s(amtBuf, "%.2f", amount);

    LVITEM item = {};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = ListView_GetItemCount(hList);
    item.iSubItem = 0;
    string niceDate = formatDateForDisplay(date);
    item.pszText = const_cast<char*>(niceDate.c_str());
    item.lParam = reinterpret_cast<LPARAM>(expense);
    int row = ListView_InsertItem(hList, &item);

    ListView_SetItemText(hList, row, 1, const_cast<char*>(category.c_str()));
    ListView_SetItemText(hList, row, 2, const_cast<char*>(desc.c_str()));
    ListView_SetItemText(hList, row, 3, amtBuf);
    UpdateSummaryLabel();
}

int CALLBACK CompareExpenses(LPARAM leftParam, LPARAM rightParam, LPARAM sortParam) {
    Expense* left = reinterpret_cast<Expense*>(leftParam);
    Expense* right = reinterpret_cast<Expense*>(rightParam);
    int col = LOWORD(sortParam);
    bool asc = HIWORD(sortParam) != 0;

    int result = 0;
    if (col == 0) {
        result = left->getDate().compare(right->getDate());
    } else if (col == 1) {
        result = left->getCategory().compare(right->getCategory());
    } else if (col == 2) {
        result = left->getDescription().compare(right->getDescription());
    } else {
        float a = left->getAmount();
        float b = right->getAmount();
        result = (a < b) ? -1 : (a > b ? 1 : 0);
    }

    return asc ? result : -result;
}

void SortTableByColumn(int column) {
    if (gSortColumn == column) gSortAscending = !gSortAscending;
    else {
        gSortColumn = column;
        gSortAscending = true;
    }
    LPARAM sortParam = MAKELPARAM((WORD)gSortColumn, (WORD)(gSortAscending ? 1 : 0));
    ListView_SortItemsEx(hList, CompareExpenses, sortParam);
}

void DeleteSelectedExpense() {
    int selected = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (selected < 0) {
        setInlineMessage("Select an expense row to delete.", kColorError);
        return;
    }

    LVITEM item = {};
    item.iItem = selected;
    item.mask = LVIF_PARAM;
    if (ListView_GetItem(hList, &item) && item.lParam != 0) {
        Expense* toDelete = reinterpret_cast<Expense*>(item.lParam);
        vector<Expense*>& expenses = user.getExpenses();
        for (auto it = expenses.begin(); it != expenses.end(); ++it) {
            if (*it == toDelete) {
                delete *it;
                expenses.erase(it);
                break;
            }
        }
    }

    ListView_DeleteItem(hList, selected);
    UpdateSummaryLabel();
    setInlineMessage("Selected expense deleted.", kColorSuccess);
}

void ApplyControlFonts() {
    HWND controls[] = {
        hHeader, hSubHeader, hLblDate, hDate, hLblCategory, hCategory, hLblDesc,
        hDesc, hLblAmount, hAmount, hBtnAdd, hBtnDelete, hInlineMsg, hSummary, hLblList, hList
    };
    for (HWND control : controls) {
        if (control) {
            SendMessage(control, WM_SETFONT, (WPARAM)gFontUI, TRUE);
        }
    }
    if (hHeader) {
        SendMessage(hHeader, WM_SETFONT, (WPARAM)gFontTitle, TRUE);
    }
}

void LayoutControls(HWND hwnd) {
    RECT rcClient = {};
    GetClientRect(hwnd, &rcClient);

    int clientW = rcClient.right - rcClient.left;
    int clientH = rcClient.bottom - rcClient.top;
    if (clientW <= 0 || clientH <= 0) return;

    int left = kMargin;
    int top = kMargin;
    int contentW = clientW - (2 * kMargin);

    int listMinW = 280;
    int formW = contentW * 40 / 100;
    if (formW < 280) formW = 280;
    if (contentW - formW - kGutter < listMinW) {
        formW = contentW - listMinW - kGutter;
    }
    if (formW < 260) formW = 260;
    if (formW > contentW - 160) formW = contentW - 160;
    if (formW < 200) formW = contentW;

    int listX = left + formW + kGutter;
    int listW = contentW - formW - kGutter;
    if (listW < 120) listW = 120;

    MoveWindow(hHeader, left, top, contentW, 32, TRUE);
    MoveWindow(hSubHeader, left, top + 34, contentW, 24, TRUE);

    int panelTop = top + kHeaderHeight;
    int rowY = panelTop + 20;
    int labelW = formW - 40;
    int fieldW = formW - 40;
    int fieldX = left + 20;

    MoveWindow(hLblDate, fieldX, rowY, labelW, kLabelHeight, TRUE);
    rowY += kLabelHeight + 6;
    MoveWindow(hDate, fieldX, rowY, fieldW, kInputHeight, TRUE);

    rowY += kInputHeight + 14;
    MoveWindow(hLblCategory, fieldX, rowY, labelW, kLabelHeight, TRUE);
    rowY += kLabelHeight + 6;
    MoveWindow(hCategory, fieldX, rowY, fieldW, kInputHeight, TRUE);

    rowY += kInputHeight + 14;
    MoveWindow(hLblDesc, fieldX, rowY, labelW, kLabelHeight, TRUE);
    rowY += kLabelHeight + 6;
    MoveWindow(hDesc, fieldX, rowY, fieldW, kInputHeight, TRUE);

    rowY += kInputHeight + 14;
    MoveWindow(hLblAmount, fieldX, rowY, labelW, kLabelHeight, TRUE);
    rowY += kLabelHeight + 6;
    MoveWindow(hAmount, fieldX, rowY, fieldW, kInputHeight, TRUE);

    rowY += kInputHeight + 20;
    MoveWindow(hBtnAdd, fieldX, rowY, 140, kButtonHeight, TRUE);
    MoveWindow(hBtnDelete, fieldX + 150, rowY, 140, kButtonHeight, TRUE);
    MoveWindow(hInlineMsg, fieldX, rowY + kButtonHeight + 8, fieldW, 20, TRUE);

    int listLabelY = panelTop + 8;
    int summaryW = listW / 2;
    if (summaryW < 180) summaryW = 180;
    if (summaryW > 340) summaryW = 340;
    MoveWindow(hLblList, listX + 8, listLabelY, listW - summaryW - 16, 20, TRUE);
    MoveWindow(hSummary, listX + listW - summaryW - 8, listLabelY, summaryW, 20, TRUE);
    int tableW = listW - 16;
    MoveWindow(hList, listX + 8, listLabelY + 24, tableW, clientH - (listLabelY + 24) - kMargin, TRUE);
    ResizeTableColumns(tableW);
}

void AddExpense(HWND hwnd) {
    string date = getUserText(hDate, gDatePlaceholder);
    string category = getUserText(hCategory, gCategoryPlaceholder);
    string desc = getUserText(hDesc, gDescPlaceholder);
    string amt = getUserText(hAmount, gAmountPlaceholder);

    if (date.empty()) {
        setInlineMessage("Please enter date.", kColorError);
        SetFocus(hDate);
        return;
    }
    if (category.empty()) {
        setInlineMessage("Please enter category.", kColorError);
        SetFocus(hCategory);
        return;
    }
    if (desc.empty()) {
        setInlineMessage("Please enter description.", kColorError);
        SetFocus(hDesc);
        return;
    }
    float amount = 0.0f;
    if (!parseAmount(amt, amount)) {
        setInlineMessage("Enter a valid amount greater than zero.", kColorError);
        SetFocus(hAmount);
        return;
    }

    Expense* e = new RegularExpense(date, category, desc, amount);
    user.addExpense(e);

    AddExpenseToTable(e);

    setInlineMessage("Expense added successfully.", kColorSuccess);

    setPlaceholder(hDate, "YYYY-MM-DD", gDatePlaceholder);
    setPlaceholder(hCategory, "e.g. Food, Travel, Utilities", gCategoryPlaceholder);
    setPlaceholder(hDesc, "Short description", gDescPlaceholder);
    setPlaceholder(hAmount, "0.00", gAmountPlaceholder);
    SetFocus(hDate);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {

    case WM_CREATE:
        gBrushBackground = CreateSolidBrush(kColorBackgroundBottom);
        gBrushCard = CreateSolidBrush(kColorCard);
        gBrushInput = CreateSolidBrush(kColorInputBg);
        gFontUI = CreateFont(
            -18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI"
        );
        gFontTitle = CreateFont(
            -28, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI"
        );

        hHeader = CreateWindow("STATIC", "Expense Tracker",
            WS_VISIBLE | WS_CHILD, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);
        hSubHeader = CreateWindow("STATIC", "Track your spending with a premium adaptive interface",
            WS_VISIBLE | WS_CHILD, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);

        hLblDate = CreateWindow("STATIC", "Date",
            WS_VISIBLE | WS_CHILD, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);
        hDate = CreateWindow("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0,
            hwnd, (HMENU)IDC_DATE, NULL, NULL);

        hLblCategory = CreateWindow("STATIC", "Category",
            WS_VISIBLE | WS_CHILD, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);
        hCategory = CreateWindow("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0,
            hwnd, (HMENU)IDC_CATEGORY, NULL, NULL);

        hLblDesc = CreateWindow("STATIC", "Description",
            WS_VISIBLE | WS_CHILD, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);
        hDesc = CreateWindow("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0,
            hwnd, (HMENU)IDC_DESC, NULL, NULL);

        hLblAmount = CreateWindow("STATIC", "Amount (Rs.)",
            WS_VISIBLE | WS_CHILD, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);
        hAmount = CreateWindow("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0,
            hwnd, (HMENU)IDC_AMOUNT, NULL, NULL);

        hBtnAdd = CreateWindow("BUTTON", "Add Expense",
            WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0,
            hwnd, (HMENU)IDC_ADD_EXPENSE, NULL, NULL);
        hBtnDelete = CreateWindow("BUTTON", "Delete Selected",
            WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0,
            hwnd, (HMENU)IDC_DELETE_EXPENSE, NULL, NULL);
        hInlineMsg = CreateWindow("STATIC", "",
            WS_VISIBLE | WS_CHILD,
            0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);

        hLblList = CreateWindow("STATIC", "Recent Expenses",
            WS_VISIBLE | WS_CHILD, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);
        hSummary = CreateWindow("STATIC", "Total: Rs. 0.00",
            WS_VISIBLE | WS_CHILD | SS_RIGHT, 0, 0, 0, 0,
            hwnd, NULL, NULL, NULL);
        hList = CreateWindow(WC_LISTVIEW, "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
            0, 0, 0, 0,
            hwnd, (HMENU)IDC_EXPENSE_TABLE, NULL, NULL);

        ApplyControlFonts();
        ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
        ListView_SetBkColor(hList, kColorCard);
        ListView_SetTextBkColor(hList, kColorCard);
        ListView_SetTextColor(hList, kColorTextPrimary);
        InitExpenseTableColumns();
        setPlaceholder(hDate, "YYYY-MM-DD", gDatePlaceholder);
        setPlaceholder(hCategory, "e.g. Food, Travel, Utilities", gCategoryPlaceholder);
        setPlaceholder(hDesc, "Short description", gDescPlaceholder);
        setPlaceholder(hAmount, "0.00", gAmountPlaceholder);
        setInlineMessage("Fill all fields and click Add Expense.", kColorTextSecondary);
        LayoutControls(hwnd);

        break;

    case WM_SIZE:
        LayoutControls(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        break;

    case WM_GETMINMAXINFO: {
        MINMAXINFO* pInfo = reinterpret_cast<MINMAXINFO*>(lParam);
        pInfo->ptMinTrackSize.x = 760;
        pInfo->ptMinTrackSize.y = 520;
        break;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        HWND hControl = reinterpret_cast<HWND>(lParam);
        SetBkMode(hdc, TRANSPARENT);

        if (hControl == hHeader) {
            SetTextColor(hdc, kColorTextPrimary);
            return reinterpret_cast<INT_PTR>(gBrushBackground);
        }
        if (hControl == hSubHeader) {
            SetTextColor(hdc, kColorTextSecondary);
            return reinterpret_cast<INT_PTR>(gBrushBackground);
        }

        if (hControl == hInlineMsg) {
            SetTextColor(hdc, gInlineMsgColor);
            return reinterpret_cast<INT_PTR>(gBrushCard);
        }

        SetTextColor(hdc, kColorTextSecondary);
        return reinterpret_cast<INT_PTR>(gBrushCard);
    }

    case WM_CTLCOLOREDIT: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        SetBkColor(hdc, kColorInputBg);
        HWND hControl = reinterpret_cast<HWND>(lParam);
        bool isPlaceholder =
            (hControl == hDate && gDatePlaceholder) ||
            (hControl == hCategory && gCategoryPlaceholder) ||
            (hControl == hDesc && gDescPlaceholder) ||
            (hControl == hAmount && gAmountPlaceholder);
        SetTextColor(hdc, isPlaceholder ? kColorInputPlaceholder : kColorInputText);
        return reinterpret_cast<INT_PTR>(gBrushInput);
    }

    case WM_CTLCOLORLISTBOX: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        SetBkColor(hdc, kColorInputBg);
        SetTextColor(hdc, kColorInputText);
        return reinterpret_cast<INT_PTR>(gBrushInput);
    }

    case WM_COMMAND:
        if (HIWORD(wParam) == EN_SETFOCUS || HIWORD(wParam) == EN_KILLFOCUS) {
            HandleEditFocus(reinterpret_cast<HWND>(lParam), HIWORD(wParam));
        }
        if (LOWORD(wParam) == IDC_ADD_EXPENSE) {
            AddExpense(hwnd);
        } else if (LOWORD(wParam) == IDC_DELETE_EXPENSE) {
            DeleteSelectedExpense();
        }
        break;

    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
        if (dis->CtlID == IDC_ADD_EXPENSE || dis->CtlID == IDC_DELETE_EXPENSE) {
            HDC hdc = dis->hDC;
            RECT r = dis->rcItem;
            int state = dis->itemState;

            COLORREF base = (dis->CtlID == IDC_ADD_EXPENSE) ? kColorButton : RGB(214, 89, 109);
            COLORREF hover = (dis->CtlID == IDC_ADD_EXPENSE) ? kColorButtonHover : RGB(230, 108, 126);
            COLORREF fill = base;
            if (state & ODS_SELECTED) fill = BlendColor(base, RGB(65, 48, 168), 0.45f);
            else if (state & ODS_HOTLIGHT) fill = hover;
            HBRUSH b = CreateSolidBrush(fill);
            HPEN p = CreatePen(PS_SOLID, 1, fill);
            HGDIOBJ oldBrush = SelectObject(hdc, b);
            HGDIOBJ oldPen = SelectObject(hdc, p);
            RoundRect(hdc, r.left, r.top, r.right, r.bottom, 12, 12);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(b);
            DeleteObject(p);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            const char* label = (dis->CtlID == IDC_ADD_EXPENSE) ? "Add Expense" : "Delete Selected";
            DrawText(hdc, label, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }
        break;
    }

    case WM_NOTIFY: {
        LPNMHDR nm = reinterpret_cast<LPNMHDR>(lParam);
        if (nm->hwndFrom == hList && nm->code == NM_CUSTOMDRAW) {
            LPNMLVCUSTOMDRAW lvcd = reinterpret_cast<LPNMLVCUSTOMDRAW>(lParam);
            switch (lvcd->nmcd.dwDrawStage) {
            case CDDS_PREPAINT:
                return CDRF_NOTIFYITEMDRAW;
            case CDDS_ITEMPREPAINT:
                return CDRF_NOTIFYSUBITEMDRAW;
            case CDDS_ITEMPREPAINT | CDDS_SUBITEM:
                lvcd->clrTextBk = kColorCard;
                lvcd->clrText = (lvcd->iSubItem == 0) ? RGB(195, 205, 255) : kColorTextPrimary;
                return CDRF_NEWFONT;
            default:
                break;
            }
        } else if (nm->hwndFrom == hList && nm->code == LVN_COLUMNCLICK) {
            NMLISTVIEW* nmlv = reinterpret_cast<NMLISTVIEW*>(lParam);
            SortTableByColumn(nmlv->iSubItem);
        }
        break;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps = {};
        HDC hdc = BeginPaint(hwnd, &ps);

        RECT rcClient = {};
        GetClientRect(hwnd, &rcClient);
        int fullH = rcClient.bottom - rcClient.top;
        for (int y = 0; y < fullH; ++y) {
            float t = fullH > 1 ? (float)y / (float)(fullH - 1) : 0.0f;
            COLORREF c = BlendColor(kColorBackgroundTop, kColorBackgroundBottom, t);
            HPEN p = CreatePen(PS_SOLID, 1, c);
            HGDIOBJ oldPenLine = SelectObject(hdc, p);
            MoveToEx(hdc, rcClient.left, y, NULL);
            LineTo(hdc, rcClient.right, y);
            SelectObject(hdc, oldPenLine);
            DeleteObject(p);
        }

        int clientW = rcClient.right - rcClient.left;
        int clientH = rcClient.bottom - rcClient.top;
        int contentW = clientW - (2 * kMargin);
        int formW = contentW * 40 / 100;
        if (formW < 280) formW = 280;
        int listMinW = 280;
        if (contentW - formW - kGutter < listMinW) formW = contentW - listMinW - kGutter;
        if (formW < 260) formW = 260;
        if (formW > contentW - 160) formW = contentW - 160;
        if (formW < 200) formW = contentW;
        int listX = kMargin + formW + kGutter;

        RECT formCard = { kMargin, kMargin + kHeaderHeight, kMargin + formW, clientH - kMargin };
        RECT listCard = { listX, kMargin + kHeaderHeight, clientW - kMargin, clientH - kMargin };

        FillRect(hdc, &formCard, gBrushCard);
        FillRect(hdc, &listCard, gBrushCard);

        HPEN hPen = CreatePen(PS_SOLID, 1, kColorCardBorder);
        HGDIOBJ oldPen = SelectObject(hdc, hPen);
        HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(hdc, formCard.left, formCard.top, formCard.right, formCard.bottom);
        Rectangle(hdc, listCard.left, listCard.top, listCard.right, listCard.bottom);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(hPen);

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DESTROY:
        if (gFontUI) DeleteObject(gFontUI);
        if (gFontTitle) DeleteObject(gFontTitle);
        if (gBrushBackground) DeleteObject(gBrushBackground);
        if (gBrushCard) DeleteObject(gBrushCard);
        if (gBrushInput) DeleteObject(gBrushInput);
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int main() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    int nCmdShow = 1;
    const char CLASS_NAME[] = "ExpenseApp";
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icc);

    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0, CLASS_NAME, "Expense Tracker",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 980, 620,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}