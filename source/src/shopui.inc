// ------------------------------------------------------------------------------------------------
// The editor drawn the way the game's own shops are drawn (branch shop-ui): a see-through panel on the left over
// the live picture, the categories as a strip of tabs (LB / RB), one list with a white bar on the chosen row, a
// counter under it, what is going on at the panel's foot and the buttons to press at the bottom right.
// The character stands in the open part of the screen, where the game's picture shows (the editor's camera puts
// them there: cc_lay().hx0 .. hx1).
//
// Drawn with Direct2D + DirectWrite into a 32-bit bitmap with its own see-through-ness (premultiplied alpha) and
// handed to the window with UpdateLayeredWindow: the panel can be half see-through, its words are smooth, and
// where nothing is drawn (alpha 0) the mouse goes on to the window below (turning the view, the body dots).
// The same picture can be written to a PNG (su_save_png): pictures of the editor without the game in front.
//
// Panel thread only (everything here keeps state for the one panel). Needs: CcRow, CcView, CcWin g_ccw, cc_px,
// cc_w, cc_chips, cc_ev - nothing of the game.
// ------------------------------------------------------------------------------------------------
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "windowscodecs.lib")

std::vector<std::string> su_chips_of(const CcRow& r);  // creator.inc: the choices of a row of choices or an option row
bool su_row_deletable(const CcRow& r);                 // creator.inc: the row can be removed (a saved character: Delete / a click)
// ---- the layout (also what the editor's camera aims into: the open part, hx0 .. hx1) ----
struct CcLay {
    int head, foot, tabw, tabh, cx, cw, top, bot;
    int hx0, hx1;   // the open part: the game's picture with the character
    int pw;         // the panel's width
    int tab_y, sub_y, list_x0, list_x1, cnt_y, note_y, prompt_y;
    bool subs;      // the chosen category has parts (Body): a second, smaller strip
};
// the tab index -> top level index (a tab whose name starts with a space is a part of the one before it)
inline bool su_is_sub(const std::string& t) { return !t.empty() && t[0] == ' '; }
int su_group_of(const CcView& v, int tab)
{
    int g = -1;
    for (int i = 0; i <= tab && i < static_cast<int>(v.tabs.size()); ++i)
        if (!su_is_sub(v.tabs[i]))
            g = i;
    return g;
}
bool su_group_has_subs(const CcView& v, int g)
{
    return g >= 0 && g + 1 < static_cast<int>(v.tabs.size()) && su_is_sub(v.tabs[g + 1]);
}
// subs: the chosen category has parts (a second strip). The game thread's camera calls cc_lay() (no parts: it only
// wants hx0 / hx1, which do not depend on them) and must never read the panel's view; the panel thread uses su_lay().
CcLay su_lay_of(bool subs)
{
    CcLay L{};
    const int W = std::max(1, g_ccw.W), H = std::max(1, g_ccw.H);
    L.pw = std::clamp(W * 29 / 100, cc_px(520), cc_px(700));
    L.head = cc_px(132);
    L.tab_y = cc_px(118);
    L.subs = subs;
    L.sub_y = L.tab_y + cc_px(50);
    L.top = (L.subs ? L.sub_y + cc_px(40) : L.tab_y + cc_px(58));
    L.list_x0 = cc_px(40);
    L.list_x1 = L.pw - cc_px(40);
    L.cx = L.list_x0;
    L.cw = L.list_x1 - L.list_x0;
    L.foot = cc_px(118);
    L.note_y = H - cc_px(96);
    L.cnt_y = L.note_y - cc_px(44);
    L.bot = L.cnt_y - cc_px(14);
    L.prompt_y = H - cc_px(64);
    L.tabw = L.pw;  // (old name: the left part that is not the game's picture)
    L.tabh = cc_px(34);
    L.hx0 = L.pw;
    L.hx1 = W;
    return L;
}
CcLay cc_lay() { return su_lay_of(false); }
CcLay su_lay() { return su_lay_of(!g_ccw.v.kinds.empty() || su_group_has_subs(g_ccw.v, su_group_of(g_ccw.v, g_ccw.v.tab))); }  // panel thread only
int su_help_h(const std::string& t);  // a line of help: as many lines as its words need (below)
bool su_help_ready();                 // its font is there (before that every help line counts as one line)
int cc_row_h(const CcRow& r)
{
    static const int HGT[8] = {52, 66, 44, 56, 30, 50, 50, 54};
    if (r.kind == 4)
        return su_help_h(r.text);
    return cc_px(HGT[r.kind >= 0 && r.kind < 8 ? r.kind : 0]);
}
// where row i starts in the list (panel thread). The rows' tops are added up once per view, size and scale: the paint
// asks for every row, and with whole wardrobe lists (up to ~1100 pieces, 12-10) adding up from the top each time was n^2
int cc_row_y(int i)
{
    static std::vector<int> top;
    static uint32_t ver = 0xffffffffu;
    static size_t cnt = ~size_t(0);
    static float sc = -1;
    static int ww = -1, wh = -1;
    static bool op = false, rd = false;
    const auto& rows = g_ccw.v.rows;
    const bool ready = su_help_ready();
    if (ver != g_ccw.v.ver || cnt != rows.size() || sc != g_ccw.s || ww != g_ccw.W || wh != g_ccw.H || op != g_ccw.v.open || rd != ready) {
        ver = g_ccw.v.ver, cnt = rows.size(), sc = g_ccw.s, ww = g_ccw.W, wh = g_ccw.H, op = g_ccw.v.open, rd = ready;
        top.assign(rows.size() + 1, 0);
        for (size_t k = 0; k < rows.size(); ++k)
            top[k + 1] = top[k] + cc_row_h(rows[k]);
    }
    return top[static_cast<size_t>(std::clamp(i, 0, static_cast<int>(rows.size())))];
}
void cc_track(const CcLay& L, int& x0, int& x1)  // a slider's bar, left and right end
{
    x0 = L.list_x0 + cc_px(18);
    x1 = L.list_x1 - cc_px(18);
}
// motion (panel thread): the list glides to where it should stand, and the chosen row's white bar slides over from the
// last one, as a shop's menu does. w.scroll is where the list should be; g_sua.scroll is where it is drawn (and clicked).
struct SuAnim {
    float scroll = 0, bar_y = -1, bar_h = 0;  // bar: in the list's own pixels (scroll not taken off)
    ULONGLONG t = 0;
    bool busy = false;  // still moving: the panel is drawn again next time round
    ULONGLONG page_t = 0;  // a new page came: its list fades and rises in (160 ms)
    float rise = 0;        // how far below its place the list is drawn now (the fade's rise): clicks follow it
} g_sua;
bool g_su_still = false;  // a picture for a file ("panel snap"): everything drawn where it ends up, nothing on its way
int su_scroll_now() { return static_cast<int>(std::lround(g_sua.scroll - g_sua.rise)); }
bool cc_sbar(const CcLay& L, int& bh, int& by)
{
    const int total = cc_row_y(static_cast<int>(g_ccw.v.rows.size())), room = L.bot - L.top;
    if (total <= room || room <= 0)
        return false;
    bh = std::max(cc_px(30), room * room / total);
    by = L.top + (room - bh) * std::clamp(su_scroll_now(), 0, total - room) / std::max(1, total - room);
    return true;
}
int cc_sbar_scroll(const CcLay& L, int bh, int y)
{
    const int total = cc_row_y(static_cast<int>(g_ccw.v.rows.size())), room = L.bot - L.top;
    const long long span = std::max(0, total - room);
    return static_cast<int>(std::clamp(static_cast<long long>(y - L.top) * span / std::max(1, room - bh), 0LL, span));
}

// ---- names on the strip: short, in capitals ----
std::string su_upper(std::string s)
{
    for (char& c : s)
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 32);
    return s;
}
std::string su_tab_name(const std::string& raw, bool shortname)
{
    std::string t = raw;
    while (!t.empty() && t[0] == ' ')
        t.erase(0, 1);
    size_t k = 0;  // "3  Hair and beard": the number goes
    while (k < t.size() && t[k] >= '0' && t[k] <= '9')
        ++k;
    if (k && k + 1 < t.size() && t[k] == ' ')
        t = t.substr(t.find_first_not_of(' ', k));
    if (!shortname)
        return t;
    static const std::pair<const char*, const char*> SHORT[] = {
        {"Someone's look", "Look"}, {"Hair and beard", "Hair"}, {"Makeup and nails", "Makeup"}, {"Jewellery and accessories", "Accessories"},
        {"Fit, naked and motion", "Fit & motion"}, {"Saved characters", "Saved"}, {"More sliders", "More"}, {"Belly and waist", "Belly"},
        {"Hips and butt", "Hips"}, {"Arms and shoulders", "Arms"}, {"Neck and head", "Neck"}, {"Choose who to edit", "People"},
        {"Their look", "Their look"}};
    for (const auto& p : SHORT)
        if (t == p.first)
            return su_upper(p.second);
    return su_upper(t);
}

// ---- Direct2D / DirectWrite: made once per panel thread, the bitmap per size ----
enum SuFont { SF_EYEBROW, SF_TITLE, SF_SUB, SF_TAB, SF_SUBTAB, SF_ROW, SF_ROW_B, SF_VALUE, SF_HEAD, SF_HELP, SF_PROMPT, SF_GLYPH, SF_ICON, SF_COUNT, SF_NOTE, SF_HELPW, SF_NOTEW, SF_N };
struct SuGfx {
    ID2D1Factory* f = nullptr;
    IDWriteFactory* dw = nullptr;
    ID2D1DCRenderTarget* rt = nullptr;
    IDWriteTextFormat* fmt[SF_N] = {};
    IDWriteInlineObject* ell[SF_N] = {};
    float fmt_s = 0;
    HDC mem = nullptr;
    HBITMAP dib = nullptr;
    HGDIOBJ old = nullptr;
    void* bits = nullptr;
    int W = 0, H = 0;
    bool ok = false, failed = false;
} g_su;
template <class T> void su_rel(T*& p)
{
    if (p)
        p->Release();
    p = nullptr;
}
void su_free_fmt()
{
    for (int i = 0; i < SF_N; ++i) {
        su_rel(g_su.ell[i]);
        su_rel(g_su.fmt[i]);
    }
    g_su.fmt_s = 0;
}
void su_free()
{
    su_free_fmt();
    su_rel(g_su.rt);
    if (g_su.mem) {
        if (g_su.old)
            SelectObject(g_su.mem, g_su.old);
        DeleteDC(g_su.mem);
    }
    if (g_su.dib)
        DeleteObject(g_su.dib);
    g_su.mem = nullptr, g_su.dib = nullptr, g_su.old = nullptr, g_su.bits = nullptr, g_su.W = g_su.H = 0;
    su_rel(g_su.dw);
    su_rel(g_su.f);
    g_su.ok = false;
}
bool su_init()
{
    if (g_su.ok)
        return true;
    if (g_su.failed)
        return false;
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g_su.f)) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&g_su.dw)))) {
        g_su.failed = true;
        su_free();
        return false;
    }
    D2D1_RENDER_TARGET_PROPERTIES p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                                                                   D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 0, 0,
                                                                   D2D1_RENDER_TARGET_USAGE_NONE, D2D1_FEATURE_LEVEL_DEFAULT);
    if (FAILED(g_su.f->CreateDCRenderTarget(&p, &g_su.rt))) {
        g_su.failed = true;
        su_free();
        return false;
    }
    g_su.ok = true;
    return true;
}
bool su_fonts(float s)
{
    if (g_su.fmt_s == s && g_su.fmt[0])
        return true;
    su_free_fmt();
    struct D {
        const wchar_t* fam;
        DWRITE_FONT_WEIGHT w;
        DWRITE_FONT_STRETCH st;
        float px;
    };
    // Bahnschrift (in every Windows 10/11): the narrow, tall capitals of a game menu. Segoe UI for the list's words.
    const D d[SF_N] = {
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 15},     // eyebrow
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 44},       // title
        {L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 17},           // subtitle
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 21},  // tab
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 17},  // sub tab
        {L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 20},           // row
        {L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 20},        // row, chosen
        {L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 16},           // value
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 15},     // heading
        {L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 15},           // help
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 21},  // prompt
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STRETCH_NORMAL, 14},          // the letter on a button
        {L"Segoe MDL2 Assets", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 16},  // icons
        {L"Bahnschrift", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 19},        // counter
        {L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 18},        // the note
        {L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 15.5f},        // help, wrapped over lines
        {L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 17},        // the note, wrapped over two lines
    };
    for (int i = 0; i < SF_N; ++i) {
        if (FAILED(g_su.dw->CreateTextFormat(d[i].fam, nullptr, d[i].w, DWRITE_FONT_STYLE_NORMAL, d[i].st, d[i].px * s, L"en-us", &g_su.fmt[i]))) {
            su_free_fmt();
            return false;
        }
        if (i == SF_HELPW || i == SF_NOTEW) {  // words wrap; no "..."
            g_su.fmt[i]->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
            g_su.fmt[i]->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            continue;
        }
        g_su.fmt[i]->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        g_su.fmt[i]->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        if (SUCCEEDED(g_su.dw->CreateEllipsisTrimmingSign(g_su.fmt[i], &g_su.ell[i]))) {
            DWRITE_TRIMMING tr{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
            g_su.fmt[i]->SetTrimming(&tr, g_su.ell[i]);
        }
    }
    g_su.fmt_s = s;
    return true;
}
bool su_target(int W, int H)
{
    if (g_su.dib && g_su.W == W && g_su.H == H)
        return true;
    if (g_su.mem) {
        if (g_su.old)
            SelectObject(g_su.mem, g_su.old);
        DeleteDC(g_su.mem);
    }
    if (g_su.dib)
        DeleteObject(g_su.dib);
    g_su.mem = nullptr, g_su.dib = nullptr, g_su.old = nullptr, g_su.bits = nullptr, g_su.W = g_su.H = 0;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H;  // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC sdc = GetDC(nullptr);
    g_su.mem = CreateCompatibleDC(sdc);
    g_su.dib = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &g_su.bits, nullptr, 0);
    ReleaseDC(nullptr, sdc);
    if (!g_su.mem || !g_su.dib || !g_su.bits)
        return false;
    g_su.old = SelectObject(g_su.mem, g_su.dib);
    g_su.W = W, g_su.H = H;
    return true;
}

// ---- drawing helpers ----
struct SuCol {
    float r, g, b, a;
};
constexpr SuCol SU_WHITE{1, 1, 1, 1}, SU_INK{0.06f, 0.065f, 0.08f, 1}, SU_DIM{1, 1, 1, 0.56f}, SU_FAINT{1, 1, 1, 0.32f}, SU_GOLD{1.f, 0.80f, 0.26f, 1},
                 SU_GOLD_INK{0.62f, 0.42f, 0.02f, 1}, SU_LINE{1, 1, 1, 0.085f}, SU_PINK{1.f, 0.42f, 0.60f, 1}, SU_TEAL{0.36f, 0.93f, 0.80f, 1};
inline SuCol su_a(SuCol c, float a) { return {c.r, c.g, c.b, c.a * a}; }
struct SuDraw {
    ID2D1RenderTarget* rt;
    ID2D1SolidColorBrush* br = nullptr;
    explicit SuDraw(ID2D1RenderTarget* r) : rt(r) { rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &br); }
    ~SuDraw() { su_rel(br); }
    ID2D1SolidColorBrush* b(SuCol c)
    {
        br->SetColor(D2D1::ColorF(c.r, c.g, c.b, c.a));
        return br;
    }
    void rect(float x, float y, float w, float h, SuCol c) { rt->FillRectangle(D2D1::RectF(x, y, x + w, y + h), b(c)); }
    void round(float x, float y, float w, float h, float r, SuCol c) { rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), b(c)); }
    void frame(float x, float y, float w, float h, float r, SuCol c, float th)
    {
        rt->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x + th / 2, y + th / 2, x + w - th / 2, y + h - th / 2), r, r), b(c), th);
    }
    void dot(float cx, float cy, float r, SuCol c) { rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), b(c)); }
    void ring(float cx, float cy, float r, SuCol c, float th) { rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), b(c), th); }
    void line(float x0, float y0, float x1, float y1, SuCol c, float th) { rt->DrawLine(D2D1::Point2F(x0, y0), D2D1::Point2F(x1, y1), b(c), th); }
    void diamond(float cx, float cy, float r, SuCol c)
    {
        ID2D1PathGeometry* g = nullptr;
        ID2D1GeometrySink* k = nullptr;
        ID2D1Factory* f = nullptr;
        rt->GetFactory(&f);
        if (f && SUCCEEDED(f->CreatePathGeometry(&g)) && SUCCEEDED(g->Open(&k))) {
            k->BeginFigure(D2D1::Point2F(cx, cy - r), D2D1_FIGURE_BEGIN_FILLED);
            const D2D1_POINT_2F p[3] = {D2D1::Point2F(cx + r, cy), D2D1::Point2F(cx, cy + r), D2D1::Point2F(cx - r, cy)};
            k->AddLines(p, 3);
            k->EndFigure(D2D1_FIGURE_END_CLOSED);
            k->Close();
            rt->FillGeometry(g, b(c));
        }
        su_rel(k);
        su_rel(g);
        su_rel(f);
    }
    // words in a box; align 0 left, 1 middle, 2 right; returns nothing (one line, "..." when too long)
    void text(SuFont f, const std::string& s, float x, float y, float w, float h, SuCol c, int align = 0)
    {
        if (s.empty() || w <= 1 || !g_su.fmt[f])
            return;
        const std::wstring ws = cc_w(s);
        g_su.fmt[f]->SetTextAlignment(align == 1 ? DWRITE_TEXT_ALIGNMENT_CENTER : align == 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
        rt->DrawText(ws.c_str(), static_cast<UINT32>(ws.size()), g_su.fmt[f], D2D1::RectF(x, y, x + w, y + h), b(c), D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void wtext(SuFont f, const wchar_t* s, float x, float y, float w, float h, SuCol c, int align = 1)
    {
        if (!g_su.fmt[f])
            return;
        g_su.fmt[f]->SetTextAlignment(align == 1 ? DWRITE_TEXT_ALIGNMENT_CENTER : align == 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
        rt->DrawText(s, static_cast<UINT32>(wcslen(s)), g_su.fmt[f], D2D1::RectF(x, y, x + w, y + h), b(c));
    }
};
float su_width(SuFont f, const std::string& s)
{
    if (s.empty() || !g_su.fmt[f])
        return 0;
    const std::wstring ws = cc_w(s);
    IDWriteTextLayout* tl = nullptr;
    float w = 0;
    if (SUCCEEDED(g_su.dw->CreateTextLayout(ws.c_str(), static_cast<UINT32>(ws.size()), g_su.fmt[f], 4000.f, 200.f, &tl))) {
        DWRITE_TEXT_METRICS m{};
        if (SUCCEEDED(tl->GetMetrics(&m)))
            w = m.widthIncludingTrailingWhitespace;
    }
    su_rel(tl);
    return w;
}

// a name too long for its room that ends in a number ("Look target + look target reference 3", "Against All Odds 2"):
// cut in the middle so the number stays ("Look target + look tar... 3"); names cut at the end looked all the same
std::string su_keep_tail(SuFont f, const std::string& t, float room)
{
    const size_t sp = t.rfind(' ');
    if (sp == std::string::npos || sp + 1 >= t.size() || t.size() - sp > 4)
        return t;
    for (size_t i = sp + 1; i < t.size(); ++i)
        if (t[i] < '0' || t[i] > '9')
            return t;
    static std::map<std::string, std::string> memo;
    static float memo_s = 0;
    if (memo_s != g_ccw.s || memo.size() > 600)
        memo.clear(), memo_s = g_ccw.s;
    const std::string key = std::to_string(static_cast<int>(f)) + "|" + std::to_string(static_cast<int>(room)) + "|" + t;
    if (const auto it = memo.find(key); it != memo.end())
        return it->second;
    std::string out = t;
    room -= 2.f;  // (a hair under the room: the drawing must not cut it again at the end)
    if (room > 0 && su_width(f, t) > room) {
        const std::string tail = "\xE2\x80\xA6" + t.substr(sp);  // "... 3"
        size_t lo = 0, hi = sp;  // the longest start that fits with the tail
        while (lo < hi) {
            const size_t mid = lo + (hi - lo + 1) / 2;
            if (su_width(f, t.substr(0, mid) + tail) <= room)
                lo = mid;
            else
                hi = mid - 1;
        }
        while (lo > 0 && (static_cast<unsigned char>(t[lo]) & 0xC0) == 0x80)
            --lo;  // (not inside a UTF-8 letter)
        std::string start = t.substr(0, lo);
        while (!start.empty() && start.back() == ' ')
            start.pop_back();
        out = start.empty() ? t : start + tail;
    }
    memo[key] = out;
    return out;
}
bool su_help_ready() { return g_su.dw && g_su.fmt[SF_HELPW]; }
// a line of help, wrapped to the list's width: its height (remembered per text and width)
int su_help_h(const std::string& t)
{
    const int one = cc_px(30);
    if (t.empty() || !g_su.dw || !g_su.fmt[SF_HELPW] || g_ccw.W <= 0)
        return one;
    static std::map<std::string, int> memo;
    static float memo_s = 0;
    static int memo_w = 0;
    const CcLay L = su_lay_of(false);
    const int width = L.list_x1 - L.list_x0 - cc_px(8);
    if (memo_s != g_ccw.s || memo_w != width || memo.size() > 400)
        memo.clear(), memo_s = g_ccw.s, memo_w = width;
    if (const auto it = memo.find(t); it != memo.end())
        return it->second;
    const std::wstring ws = cc_w(t);
    IDWriteTextLayout* tl = nullptr;
    int h = one;
    if (SUCCEEDED(g_su.dw->CreateTextLayout(ws.c_str(), static_cast<UINT32>(ws.size()), g_su.fmt[SF_HELPW], static_cast<float>(width), 2000.f, &tl))) {
        DWRITE_TEXT_METRICS m{};
        if (SUCCEEDED(tl->GetMetrics(&m)))
            h = std::max(one, static_cast<int>(std::ceil(m.height)) + cc_px(12));
    }
    su_rel(tl);
    memo[t] = h;
    return h;
}
// an option row's value box ("<  CHOICE  >"): as wide as its longest choice needs
float su_opt_vw(const CcRow& r)
{
    static std::map<std::string, float> memo;  // (by the row's text and the scale: the choices do not change often)
    static float memo_s = 0;
    if (memo_s != g_ccw.s || memo.size() > 400)
        memo.clear(), memo_s = g_ccw.s;
    if (const auto it = memo.find(r.text); it != memo.end())
        return it->second;
    const auto k = r.text.find('\x1f');
    float m = 0;
    for (const auto& c : cc_chips(k == std::string::npos ? std::string() : r.text.substr(k + 1)))
        m = std::max(m, su_width(SF_TAB, su_upper(c)));
    const float w = std::clamp(m + 70.f * g_ccw.s, 120.f * g_ccw.s, 260.f * g_ccw.s);
    if (m > 0)  // (no width yet when the fonts are not made: not kept)
        memo[r.text] = w;
    return w;
}
// all the option rows of a page share the widest one's box, so their arrows stand in one line as in a shop's menu -
// when every row's name still fits beside it; otherwise (0) each box is as wide as its own choices
float su_opt_vw_page(const CcView& v)
{
    static std::map<std::string, float> lab;  // the names' widths (bold, as the chosen row has it)
    static float lab_s = 0;
    if (lab_s != g_ccw.s || lab.size() > 400)
        lab.clear(), lab_s = g_ccw.s;
    float w = 0, need = 0;
    for (const auto& r : v.rows)
        if (r.kind == 7) {
            w = std::max(w, su_opt_vw(r));
            const std::string t = r.text.substr(0, r.text.find('\x1f'));
            auto it = lab.find(t);
            if (it == lab.end()) {
                const float lw = su_width(SF_ROW_B, t);
                if (lw <= 0)
                    return 0;
                it = lab.emplace(t, lw).first;
            }
            need = std::max(need, it->second);
        }
    const CcLay L = su_lay();
    const float room = static_cast<float>(L.list_x1 - L.list_x0) - 18 * g_ccw.s - 34 * g_ccw.s;
    return need + w <= room ? w : 0.f;
}
// ---- what the bottom-right buttons say: from the chosen row and whether the pad was used last ----
struct SuPrompt {
    std::string key;  // pad: "A" "B" "X" "Y" "LB" "RB" "RS" "LBRB"; keyboard: the key's name
    std::string label;
    int ev = 0, a = 0;  // what a click on it sends (0: nothing)
    float f = 0;
};
bool su_pad(const CcView& v) { return v.keys.rfind("Pad:", 0) == 0; }
std::vector<SuPrompt> su_prompts(const CcView& v)
{
    const bool pad = su_pad(v);
    std::vector<SuPrompt> p;
    const CcRow* r = v.sel >= 0 && v.sel < static_cast<int>(v.rows.size()) ? &v.rows[v.sel] : nullptr;
    const bool search = std::any_of(v.rows.begin(), v.rows.end(), [](const CcRow& x) { return x.kind == 3; });
    if (r) {
        if (r->kind == 1) {
            p.push_back({pad ? "DPAD_LR" : "\xE2\x86\x90 \xE2\x86\x92", "Adjust"});
            if (r->changed)
                p.push_back({pad ? "A_HOLD" : "Del", "Reset", 3, v.sel});
        } else if (r->kind == 5 || r->kind == 7)
            p.push_back({pad ? "DPAD_LR" : "\xE2\x86\x90 \xE2\x86\x92", "Change"});
        else if (r->kind == 6 && r->value == "trying on")  // a shop's try-on: the button keeps it
            p.push_back({pad ? "A" : "Enter", "Keep", 4, v.sel, -1.f});
        else if (r->kind == 0 && r->value == "press again")  // a reset: the second press does it
            p.push_back({pad ? "A" : "Enter", "Confirm", 4, v.sel, -1.f});
        else if (r->kind == 0 || r->kind == 6)
            p.push_back({pad ? "A" : "Enter", !v.enter.empty() ? v.enter.c_str() : r->on ? "Selected" : "Select", 4, v.sel, -1.f});
        if (!v.kinds.empty() && r->kind != 1 && r->kind != 5 && r->kind != 7) {  // sideways goes through the kinds strip
            const int nk = static_cast<int>(v.kinds.size());
            p.push_back({pad ? "DPAD_LR" : "\xE2\x86\x90 \xE2\x86\x92", "Kind", 24, (std::max(v.kind, 0) + 1) % nk});
        }
        if (!pad && su_row_deletable(*r))  // (never on the pad: a slip of a button must not remove a saved character)
            p.push_back({"Del", "Remove", 23, v.sel});
    }
    (void)search;
    p.push_back({pad ? "LBRB" : "PgUp PgDn", "Category"});
    p.push_back({pad ? "RS" : "Drag", "Rotate"});
    // (another key set with editor_key= in the .ini closes the editor too: named here, since no other line on screen does)
    p.push_back({pad ? "B" : g_cfg.editor_vk != 0x74 ? "Esc " + g_cfg.editor_key : std::string("Esc"), "Close", 5});
    return p;
}

// ---- the picture ----
struct SuHot {  // where things were drawn, for the mouse (panel thread)
    struct Box {
        float x0, y0, x1, y1;
        int kind, i;  // kind: 1 tab, 2 who, 3 header button, 4 view button, 5 close, 6 prompt, 7 a kind of the kinds strip
    };
    std::vector<Box> boxes;
    std::vector<SuPrompt> prompts;
    float strip_x0 = 0, strip_x1 = 0;
    int hover_prompt = -1;
} g_suh;
int su_hit_box(int x, int y, int* idx)
{
    for (const auto& b : g_suh.boxes)
        if (x >= b.x0 && x < b.x1 && y >= b.y0 && y < b.y1) {
            if (idx)
                *idx = b.i;
            return b.kind;
        }
    return 0;
}

void su_icon_key(SuDraw& d, const std::string& key, float x, float cy, float s, float& w_out, bool dark_bg = false)
{
    // a pad button (round, its letter in the middle) or a key (a cap with its name)
    const float h = 30 * s;
    const SuCol fg = SU_WHITE, ink = SU_INK;
    auto round_btn = [&](const char* t, float xx) {
        d.dot(xx + h / 2, cy, h / 2, fg);
        d.text(SF_GLYPH, t, xx, cy - h / 2, h, h, ink, 1);
    };
    if (key == "A" || key == "B" || key == "X" || key == "Y") {
        round_btn(key.c_str(), x);
        w_out = h;
    } else if (key == "A_HOLD") {
        round_btn("A", x);
        d.ring(x + h / 2, cy, h / 2 + 3 * s, su_a(fg, 0.7f), 2 * s);
        w_out = h + 3 * s;
    } else if (key == "LB" || key == "RB" || key == "RS" || key == "LBRB") {
        float xx = x;
        const char* ks[2] = {key == "LBRB" ? "LB" : key.c_str(), key == "LBRB" ? "RB" : nullptr};
        for (const char* k : ks) {
            if (!k)
                continue;
            const float bw = 40 * s;
            d.round(xx, cy - h / 2 + 2 * s, bw, h - 4 * s, 7 * s, fg);
            d.text(SF_GLYPH, k, xx, cy - h / 2, bw, h, ink, 1);
            xx += bw + 6 * s;
        }
        w_out = xx - x - 6 * s;
    } else if (key == "DPAD_LR") {
        const float bw = h;
        d.dot(x + bw / 2, cy, h / 2, fg);
        d.wtext(SF_ICON, L"\xE76B", x, cy - h / 2, bw / 2 + 2 * s, h, ink, 2);   // chevron left
        d.wtext(SF_ICON, L"\xE76C", x + bw / 2 - 2 * s, cy - h / 2, bw / 2, h, ink, 0);  // chevron right
        w_out = bw;
    } else {
        const float tw = su_width(SF_GLYPH, key) + 18 * s;
        const float bw = std::max(h, tw);
        d.round(x, cy - h / 2 + 1 * s, bw, h - 2 * s, 6 * s, dark_bg ? su_a(fg, 0.95f) : su_a(fg, 0.94f));
        d.text(SF_GLYPH, key, x, cy - h / 2, bw, h, ink, 1);
        w_out = bw;
    }
}

// false when nothing was drawn: the DC would not bind, or the device went away (the next frame makes a new one)
bool su_paint_into(const CcView& v, CcWin& w, int W, int H)
{
    ID2D1DCRenderTarget* rt = g_su.rt;
    const RECT rc{0, 0, W, H};
    if (FAILED(rt->BindDC(g_su.mem, &rc)))
        return false;
    const float s = w.s;
    su_fonts(s);
    rt->BeginDraw();
    rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    rt->Clear(D2D1::ColorF(0, 0, 0, 0));
    SuDraw d(rt);
    g_suh.boxes.clear();
    const CcLay L = su_lay();
    const float PW = static_cast<float>(L.pw);

    // the panel: dark, darker at the left edge, a soft edge to the picture. Solid (12-10 "make it nice"): at 0.86-0.965 the
    // Larp overlay's figures and the minimap still showed through behind the words
    {
        ID2D1LinearGradientBrush* gb = nullptr;
        ID2D1GradientStopCollection* st = nullptr;
        const D2D1_GRADIENT_STOP gs[3] = {{0.f, D2D1::ColorF(0.035f, 0.04f, 0.055f, 1.f)}, {0.78f, D2D1::ColorF(0.05f, 0.055f, 0.075f, 1.f)},
                                          {1.f, D2D1::ColorF(0.06f, 0.065f, 0.085f, 1.f)}};
        if (SUCCEEDED(rt->CreateGradientStopCollection(gs, 3, &st)) &&
            SUCCEEDED(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(PW, 0)), st, &gb)))
            rt->FillRectangle(D2D1::RectF(0, 0, PW, static_cast<float>(H)), gb);
        su_rel(gb);
        su_rel(st);
        const D2D1_GRADIENT_STOP gs2[2] = {{0.f, D2D1::ColorF(0, 0, 0, 0.28f)}, {1.f, D2D1::ColorF(0, 0, 0, 0)}};  // the shadow it throws
        if (SUCCEEDED(rt->CreateGradientStopCollection(gs2, 2, &st)) &&
            SUCCEEDED(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(PW, 0), D2D1::Point2F(PW + 26 * s, 0)), st, &gb)))
            rt->FillRectangle(D2D1::RectF(PW, 0, PW + 26 * s, static_cast<float>(H)), gb);
        su_rel(gb);
        su_rel(st);
        d.rect(PW - 1, 0, 1, static_cast<float>(H), su_a(SU_WHITE, 0.07f));
    }

    // the head: "MODMEE", whose look it is (big), what is on them
    std::string title = v.base, sub;
    if (const auto c = v.base.find(": "); c != std::string::npos)
        title = v.base.substr(0, c), sub = v.base.substr(c + 2);
    if (v.who == 3 && v.npc.empty())  // choosing who to edit: nobody is in the editor yet
        title = "Any person", sub = "Choose who to edit";
    if (!sub.empty())
        sub[0] = static_cast<char>(toupper(static_cast<unsigned char>(sub[0])));
    const float X0 = static_cast<float>(L.list_x0);
    d.text(SF_EYEBROW, "MODMEE  \xC2\xB7  CHARACTER", X0, 26 * s, PW - X0 - 20 * s, 20 * s, SU_PINK);
    d.text(SF_TITLE, su_upper(title.empty() ? "Character" : title), X0 - 2 * s, 44 * s, PW - X0 - 30 * s, 48 * s, SU_WHITE);
    d.text(SF_SUB, sub, X0, 88 * s, PW - X0 - 30 * s, 24 * s, SU_DIM);

    // the strip of categories: LB [tabs...] RB, the chosen one white
    const int g_now_tab = su_group_of(v, v.tab);
    {
        const float ty = static_cast<float>(L.tab_y), th = 36 * s, gap = 6 * s;
        float bw = 0;
        const bool pad = su_pad(v);
        su_icon_key(d, pad ? "LB" : "PgUp", X0, ty + th / 2, s, bw);
        {  // the keys at the strip's ends can be clicked: the category before / after
            std::vector<int> tops;
            for (int i = 0; i < static_cast<int>(v.tabs.size()); ++i)
                if (!su_is_sub(v.tabs[i]))
                    tops.push_back(i);
            const auto it = std::find(tops.begin(), tops.end(), g_now_tab);
            if (!tops.empty() && it != tops.end()) {
                const int k = static_cast<int>(it - tops.begin()), n = static_cast<int>(tops.size());
                g_suh.boxes.push_back({X0, ty, X0 + bw, ty + th, 1, tops[(k + n - 1) % n]});
                const float rbw0 = pad ? 40 * s : su_width(SF_GLYPH, "PgDn") + 18 * s, rx = PW - 40 * s - rbw0;
                g_suh.boxes.push_back({rx, ty, rx + rbw0, ty + th, 1, tops[(k + 1) % n]});
            }
        }
        const float rbw = pad ? 40 * s : su_width(SF_GLYPH, "PgDn") + 18 * s;
        const float sx0 = X0 + bw + 10 * s, sx1 = PW - 40 * s - rbw - 10 * s;
        g_suh.strip_x0 = sx0, g_suh.strip_x1 = sx1;
        struct T {
            int i;
            std::string n;
            float w;
            bool ch;
        };
        std::vector<T> tabs;
        float total = 0;
        for (int i = 0; i < static_cast<int>(v.tabs.size()); ++i) {
            if (su_is_sub(v.tabs[i]))
                continue;
            bool ch = i < static_cast<int>(v.tab_changed.size()) && v.tab_changed[i];
            for (int k = i + 1; k < static_cast<int>(v.tabs.size()) && su_is_sub(v.tabs[k]); ++k)  // a part changed: its category shows it
                ch = ch || (k < static_cast<int>(v.tab_changed.size()) && v.tab_changed[k]);
            T t{i, su_tab_name(v.tabs[i], true), 0, ch};
            t.w = su_width(SF_TAB, t.n) + 26 * s + (ch ? 16 * s : 0);
            total += t.w + gap;
            tabs.push_back(t);
        }
        // whole tabs only (a cut "IES" or "MOI" at the faded ends looked broken, 12-10): the strip shows the tabs that fit from a
        // first one, which moves just enough to keep the chosen one in view; when some are left out the gaps spread to fill the strip
        const float room = sx1 - sx0;
        const int nt = static_cast<int>(tabs.size());
        int cur = 0;
        for (int k = 0; k < nt; ++k)
            if (tabs[k].i == g_now_tab)
                cur = k;
        auto span = [&](int a, int b) {
            float sum = 0;
            for (int k = a; k <= b; ++k)
                sum += tabs[k].w + (k > a ? gap : 0);
            return sum;
        };
        int first = std::clamp(w.tscroll, 0, std::max(0, nt - 1));
        if (cur < first)
            first = cur;
        while (first < cur && span(first, cur) > room + 0.5f)
            ++first;
        while (first > 0 && span(first - 1, nt - 1) <= room + 0.5f)  // no empty room at the end while tabs are left out at the start
            --first;
        w.tscroll = first;
        int last = first;
        while (last + 1 < nt && span(first, last + 1) <= room + 0.5f)
            ++last;
        const bool all = nt == 0 || (first == 0 && last == nt - 1);  // (no tabs: nothing to measure)
        const float ex = all ? 0.f : std::max(0.f, room - span(first, last)) / static_cast<float>(last - first + 1);  // each shown tab a little wider
        float x = sx0;
        for (int k = first; k <= last && nt; ++k) {
            const T& t = tabs[k];
            const bool on = t.i == g_now_tab, hov = w.hover_tab == t.i;
            const float bw2 = t.w + ex;
            d.rect(x, ty, bw2, th, on ? SU_WHITE : hov ? su_a(SU_WHITE, 0.16f) : su_a(SU_WHITE, 0.07f));
            float tx = x + 13 * s + ex / 2;
            if (t.ch) {
                d.diamond(tx + 5 * s, ty + th / 2, 5 * s, on ? SU_GOLD_INK : SU_GOLD);
                tx += 16 * s;
            }
            d.text(SF_TAB, t.n, tx, ty, t.w - 21 * s - (t.ch ? 16 * s : 0) + 8 * s, th, on ? SU_INK : su_a(SU_WHITE, 0.92f));
            g_suh.boxes.push_back({x, ty, x + bw2, ty + th, 1, t.i});
            x += bw2 + gap;
        }
        for (int side = 0; side < 2; ++side)  // more that way: a small mark under the strip's end
            if (side == 0 ? first > 0 : last < nt - 1) {
                const float mx = side == 0 ? sx0 : sx1 - 18 * s;
                for (int k = 0; k < 3; ++k)
                    d.dot(mx + (3 + 6 * k) * s, ty + th + 6 * s, 1.6f * s, su_a(SU_WHITE, 0.45f));
            }
        su_icon_key(d, pad ? "RB" : "PgDn", sx1 + 10 * s, ty + th / 2, s, bw);
    }
    // the page's kinds (Clothes: Tops, Shirts...): a smaller strip that slides to keep the chosen one in the middle,
    // as a shop's racks; arrows at its ends, Left/Right on the list, a click
    if (!v.kinds.empty()) {
        const float ty = static_cast<float>(L.sub_y), th = 30 * s, aw = 28 * s;
        const int nk = static_cast<int>(v.kinds.size()), cur = std::clamp(v.kind, 0, nk - 1);
        const float sx0 = X0 + aw + 4 * s, sx1 = PW - 40 * s - aw - 4 * s, room = sx1 - sx0;
        std::vector<float> kw(nk);
        float total = 0, at = 0;
        for (int i = 0; i < nk; ++i) {
            const bool ch = i < static_cast<int>(v.kind_changed.size()) && v.kind_changed[i];
            kw[i] = su_width(SF_SUBTAB, su_upper(v.kinds[i])) + 24 * s + (ch ? 10 * s : 0);
            if (i == cur)
                at = total;
            total += kw[i];
        }
        // whole kinds only, the chosen one as near the middle as the ends allow; the spaces spread to fill the strip
        int k0 = cur, k1 = cur;
        float used = kw[cur];
        for (bool grew = true; grew;) {
            grew = false;
            if (k1 + 1 < nk && used + kw[k1 + 1] <= room + 0.5f && (k1 - cur <= cur - k0 || k0 == 0 || used + kw[k0 - 1] > room + 0.5f))
                used += kw[++k1], grew = true;
            else if (k0 > 0 && used + kw[k0 - 1] <= room + 0.5f)
                used += kw[--k0], grew = true;
        }
        (void)at;
        (void)total;
        const float spread = (k0 == 0 && k1 == nk - 1) || k1 == k0 ? 0.f : (room - used) / static_cast<float>(k1 - k0 + 1);
        for (int side = 0; side < 2; ++side) {  // the arrows: the kind before / after
            const float ax = side == 0 ? X0 : sx1 + 4 * s;
            const int to = (cur + (side == 0 ? nk - 1 : 1)) % nk;
            const bool hov = w.hover_kind == to;  // (lit with the kind it leads to)
            d.wtext(SF_ICON, side == 0 ? L"\xE76B" : L"\xE76C", ax, ty, aw, th, hov ? SU_WHITE : su_a(SU_WHITE, 0.55f));
            g_suh.boxes.push_back({ax, ty, ax + aw, ty + th, 7, to});
        }
        float x = sx0;
        for (int i = k0; i <= k1; ++i) {
            const float tw = kw[i], ix = x + spread / 2;  // the kind's own cell, in the middle of its share of the strip
            const bool on = i == cur, hov = w.hover_kind == i && !on;
            const bool ch = i < static_cast<int>(v.kind_changed.size()) && v.kind_changed[i];
            d.text(SF_SUBTAB, su_upper(v.kinds[i]), ix, ty, tw - (ch ? 10 * s : 0), th, on ? SU_WHITE : hov ? su_a(SU_WHITE, 0.85f) : SU_DIM, 1);
            if (on)
                d.rect(ix + 8 * s, ty + th - 3 * s, tw - 16 * s - (ch ? 10 * s : 0), 3 * s, SU_WHITE);
            if (ch)
                d.diamond(ix + tw - 12 * s, ty + th / 2, 3.5f * s, SU_GOLD);
            g_suh.boxes.push_back({x, ty, x + tw + spread, ty + th, 7, i});
            x += tw + spread;
        }
        d.rect(X0, ty + th, PW - X0 - 40 * s, 1, SU_LINE);
    }
    // the parts of the chosen category (Body: Chest, Belly...): a smaller strip, text only, the chosen one underlined
    if (L.subs && v.kinds.empty()) {
        const float ty = static_cast<float>(L.sub_y), th = 30 * s;
        float x = X0;
        auto item = [&](int i, const std::string& n) {
            const float tw = su_width(SF_SUBTAB, n) + 20 * s;
            if (x + tw > PW - 30 * s)
                return;
            const bool on = i == v.tab, hov = w.hover_tab == i;
            const bool ch = i < static_cast<int>(v.tab_changed.size()) && v.tab_changed[i];
            d.text(SF_SUBTAB, n, x, ty, tw, th, on ? SU_WHITE : hov ? su_a(SU_WHITE, 0.85f) : SU_DIM, 1);
            if (on)
                d.rect(x + 8 * s, ty + th - 3 * s, tw - 16 * s, 3 * s, SU_WHITE);
            if (ch)
                d.diamond(x + tw - 4 * s, ty + 8 * s, 3 * s, SU_GOLD);
            g_suh.boxes.push_back({x, ty, x + tw, ty + th, 1, i});
            x += tw + 4 * s;
        };
        item(g_now_tab, "ALL");
        for (int i = g_now_tab + 1; i < static_cast<int>(v.tabs.size()) && su_is_sub(v.tabs[i]); ++i)
            item(i, su_tab_name(v.tabs[i], true));
        d.rect(X0, ty + th, PW - X0 - 40 * s, 1, SU_LINE);
    }

    // the list
    const int n = static_cast<int>(v.rows.size());
    const int total = cc_row_y(n), room = L.bot - L.top;
    const bool to_top = v.tab != w.last_tab || v.top != w.last_top, new_page = v.tab != w.last_tab;
    if (to_top)
        w.scroll = 0;
    w.last_top = v.top;
    if ((to_top || v.sel != w.last_sel) && v.sel >= 0 && v.sel < n && w.drag < 0) {
        const int y0 = cc_row_y(v.sel), h0 = cc_row_h(v.rows[v.sel]);
        if (to_top && y0 + h0 > room)  // a page opened on a row far down (what is worn): it stands a third of the way down
            w.scroll = y0 - room / 3;
        else {
            if (y0 < w.scroll)
                w.scroll = y0 - cc_px(10);
            if (y0 + h0 > w.scroll + room)
                w.scroll = y0 + h0 - room + cc_px(10);
        }
    }
    w.last_sel = v.sel;
    w.last_tab = v.tab;
    w.scroll = std::clamp(w.scroll, 0, std::max(0, total - room));
    {  // motion: about 45 ms to close most of the gap; a new page, a held scroll bar: at once
        const ULONGLONG tn = GetTickCount64();
        const float dt = g_sua.t ? std::min(0.05f, static_cast<float>(tn - g_sua.t) / 1000.f) : 1.f;
        g_sua.t = tn;
        const float k = 1.f - std::exp(-dt / 0.045f);
        g_sua.busy = false;
        auto glide = [&](float& cur, float to, bool snap) {
            if (snap || g_su_still || std::fabs(to - cur) < 0.5f)
                cur = to;
            else
                cur += (to - cur) * k, g_sua.busy = true;
        };
        glide(g_sua.scroll, static_cast<float>(w.scroll), to_top || w.sdrag >= 0);
        const bool barred = v.sel >= 0 && v.sel < n && v.rows[v.sel].kind != 2 && v.rows[v.sel].kind != 3 && v.rows[v.sel].kind != 4;
        if (!barred)
            g_sua.bar_y = -1;
        else {
            const bool snap = to_top || g_sua.bar_y < 0;
            glide(g_sua.bar_y, static_cast<float>(cc_row_y(v.sel)), snap);
            glide(g_sua.bar_h, static_cast<float>(cc_row_h(v.rows[v.sel])) - 1 * s, snap);
        }
    }
    // a new page: its list fades in and rises the last few pixels, as a shop's next rack does
    float ease = 1.f;
    {
        const ULONGLONG tn = GetTickCount64();
        if (new_page)
            g_sua.page_t = tn;
        if (!g_su_still && g_sua.page_t && tn - g_sua.page_t < 160) {
            const float f = static_cast<float>(tn - g_sua.page_t) / 160.f;
            ease = 1.f - (1.f - f) * (1.f - f) * (1.f - f);
            g_sua.busy = true;
        }
    }
    g_sua.rise = (1.f - ease) * 14.f * s;
    const float dsc = g_sua.scroll - g_sua.rise;
    const float LX0 = static_cast<float>(L.list_x0), LX1 = static_cast<float>(L.list_x1), LW = LX1 - LX0;
    rt->PushAxisAlignedClip(D2D1::RectF(0, static_cast<float>(L.top), PW, static_cast<float>(L.bot)), D2D1_ANTIALIAS_MODE_ALIASED);
    ID2D1Layer* fade_layer = nullptr;
    if (ease < 1.f && SUCCEEDED(rt->CreateLayer(&fade_layer)))
        rt->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(), 0.15f + 0.85f * ease), fade_layer);
    if (g_sua.bar_y >= 0)  // the chosen row's white bar (the rows draw on it)
        d.rect(LX0, L.top + g_sua.bar_y - dsc, LW, g_sua.bar_h, su_a(SU_WHITE, 0.97f));
    int x0i = 0, x1i = 0;
    cc_track(L, x0i, x1i);
    const float tx0 = static_cast<float>(x0i), tx1 = static_cast<float>(x1i);
    const bool caret = (GetTickCount64() / 530) % 2 == 0;
    int pickable = 0, pick_at = 0;
    // A page with a list of its own (a heading, then only list lines, help and buttons): the counter is the place in that list, as a
    // shop counts its items ("3 / 79" under "79 PIECES"), and it is not shown on the rows above the list (own, None, the
    // options). Other pages count every row that can be chosen. (12-10: the first piece said "3 / 82", own/None "1 / 2".)
    bool listed = false;
    for (int a = 0; a < n;) {
        int b = a;
        while (b + 1 < n && v.rows[b + 1].kind != 2)
            ++b;
        int lines = 0;
        bool pure = true;
        for (int i = a; i <= b; ++i) {
            const int k = v.rows[i].kind;
            if (k == 6)
                ++lines;
            else if (k != 2 && k != 4 && k != 0)  // (a button may close the list: "Give everything on this page back")
                pure = false;
        }
        if (pure && lines > 1) {
            listed = true;
            if (v.sel >= a && v.sel <= b && v.rows[v.sel].kind == 6) {
                pickable = lines, pick_at = 0;
                for (int i = a; i <= v.sel; ++i)
                    pick_at += v.rows[i].kind == 6;
            }
        }
        a = b + 1;
    }
    if (!listed)
        for (int i = 0; i < n; ++i) {
            const int k = v.rows[i].kind;
            if (k == 0 || k == 1 || k == 5 || k == 6 || k == 7) {
                ++pickable;
                if (i <= v.sel)
                    pick_at = pickable;
            }
        }
    const float opt_vw = su_opt_vw_page(v);  // the option rows' shared value box
    std::string cut;  // the chosen row's name when it did not fit: the foot shows it whole
    auto fits = [&](bool sel, const std::string& t, float room) {
        if (sel && su_width(SF_ROW_B, t) > room)
            cut = t;
    };
    for (int i = 0; i < n; ++i) {
        const CcRow& r = v.rows[i];
        const float y = static_cast<float>(L.top + cc_row_y(i)) - dsc, rh = static_cast<float>(cc_row_h(r));
        if (y + rh < L.top || y > L.bot)
            continue;
        const float cy = static_cast<float>(cc_row_y(i)) + rh / 2;  // drawn as chosen while the sliding bar covers its middle
        const bool sel = g_sua.bar_y >= 0 && cy >= g_sua.bar_y && cy <= g_sua.bar_y + g_sua.bar_h;
        const bool hov = (i == w.hover_row || i == w.drag) && !sel;
        const SuCol fg = sel ? SU_INK : SU_WHITE, fgd = sel ? su_a(SU_INK, 0.62f) : SU_DIM;
        const SuCol mark = sel ? SU_GOLD_INK : SU_GOLD;
        auto bar = [&]() {
            if (hov)
                d.rect(LX0, y, LW, rh - 1 * s, su_a(SU_WHITE, 0.10f));
            if (!sel)
                d.rect(LX0, y + rh - 1 * s, LW, 1 * s, SU_LINE);
        };
        if (r.kind == 1) {  // a slider: its name, its value, a thin bar
            bar();
            float nx = LX0 + 18 * s;
            if (r.changed) {
                d.diamond(nx + 4 * s, y + 22 * s, 4 * s, mark);
                nx += 14 * s;
            }
            const float vw = 150 * s;
            d.text(sel ? SF_ROW_B : SF_ROW, su_keep_tail(sel ? SF_ROW_B : SF_ROW, r.text, LX1 - nx - vw - 20 * s), nx, y + 6 * s, LX1 - nx - vw - 20 * s, 32 * s, fg);
            fits(i == v.sel, r.text, LX1 - nx - vw - 20 * s);
            std::string val = r.value;
            if (sel)  // the chosen slider shows it moves sideways
                val = "\xE2\x80\xB9  " + val + "  \xE2\x80\xBA";
            d.text(SF_VALUE, val, LX1 - vw - 18 * s, y + 6 * s, vw, 32 * s, r.changed ? mark : fgd, 2);
            const float by = y + 48 * s, tw = tx1 - tx0, kx = tx0 + tw * std::clamp(r.frac, 0.f, 1.f);
            d.round(tx0, by - 2 * s, tw, 4 * s, 2 * s, sel ? su_a(SU_INK, 0.16f) : su_a(SU_WHITE, 0.16f));
            const float bx0 = r.base >= 0 && r.base <= 1 ? tx0 + tw * r.base : tx0;
            if (std::fabs(kx - bx0) > 1)
                d.round(std::min(kx, bx0), by - 2 * s, std::fabs(kx - bx0), 4 * s, 2 * s, r.changed ? mark : fg);
            if (r.base >= 0 && r.base <= 1)
                d.rect(bx0 - 1 * s, by - 6 * s, 2 * s, 12 * s, sel ? su_a(SU_INK, 0.5f) : su_a(SU_WHITE, 0.55f));
            const float kr = (sel || i == w.drag) ? 8 * s : 6 * s;
            d.dot(kx, by, kr, sel ? SU_INK : SU_WHITE);
            if (r.rest && !sel)  // it does nothing on the body shown: dimmed under a veil of the panel's own dark
                d.rect(LX0, y, LW, rh, su_a(SU_INK, 0.55f));
        } else if (r.kind == 2) {  // a heading
            d.text(SF_HEAD, su_upper(r.text), LX0 + 4 * s, y + 12 * s, LW - 8 * s, rh - 14 * s, su_a(SU_WHITE, 0.5f));
            d.rect(LX0 + 4 * s, y + rh - 4 * s, 28 * s, 2 * s, SU_PINK);
        } else if (r.kind == 4) {  // a line of help, over as many lines as it needs
            if (g_su.fmt[SF_HELPW]) {
                const std::wstring ws = cc_w(r.text);
                g_su.fmt[SF_HELPW]->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                rt->DrawText(ws.c_str(), static_cast<UINT32>(ws.size()), g_su.fmt[SF_HELPW], D2D1::RectF(LX0 + 4 * s, y + 6 * s, LX0 + 4 * s + (L.list_x1 - L.list_x0 - cc_px(8)), y + rh),
                             d.b(su_a(SU_WHITE, 0.52f)));
            }
        } else if (r.kind == 3) {  // the search box: always ready for typing
            const float bx = LX0, bw = LW, bh = rh - 12 * s, byy = y + 6 * s;
            d.rect(bx, byy, bw, bh, su_a(SU_WHITE, 0.09f));
            d.rect(bx, byy + bh - 2 * s, bw, 2 * s, su_a(SU_WHITE, 0.85f));
            d.wtext(SF_ICON, L"\xE721", bx + 8 * s, byy, 30 * s, bh, su_a(SU_WHITE, 0.8f));
            const float txx = bx + 46 * s;
            if (r.text.empty()) {
                if (caret)
                    d.rect(txx, byy + 12 * s, 2 * s, bh - 24 * s, SU_WHITE);
                d.text(SF_ROW, r.value, txx + 8 * s, byy, bw - 60 * s, bh, su_a(SU_WHITE, 0.42f));
            } else {
                const float tw = su_width(SF_ROW_B, r.text);
                d.text(SF_ROW_B, r.text, txx, byy, bw - 150 * s, bh, SU_WHITE);
                if (caret)
                    d.rect(txx + std::min(tw, bw - 150 * s) + 2 * s, byy + 12 * s, 2 * s, bh - 24 * s, SU_WHITE);
                d.text(SF_PROMPT, "CLEAR", bx + bw - 90 * s, byy, 80 * s, bh, su_a(SU_WHITE, 0.8f), 2);
            }
        } else if (r.kind == 5) {  // a row of choices: pills, the lit one solid
            bar();
            const auto chips = cc_chips(r.text);
            const int nc = static_cast<int>(chips.size());
            const float gap = 5 * s, cw = (LW - 24 * s - gap * (nc - 1)) / std::max(1, nc), ch = rh - 18 * s;
            for (int c = 0; c < nc; ++c) {
                const bool lit = c < static_cast<int>(r.value.size()) && r.value[c] == '1';
                const float bx = LX0 + 12 * s + c * (cw + gap);
                SuCol bg = lit ? (sel ? SU_INK : SU_WHITE) : (sel ? su_a(SU_INK, 0.08f) : su_a(SU_WHITE, 0.08f));
                SuCol tc = lit ? (sel ? SU_WHITE : SU_INK) : (sel ? su_a(SU_INK, 0.8f) : su_a(SU_WHITE, 0.85f));
                d.round(bx, y + 8 * s, cw, ch, 3 * s, bg);
                d.text(SF_SUBTAB, su_upper(chips[c]), bx + 2 * s, y + 8 * s, cw - 4 * s, ch, tc, 1);
            }
        } else if (r.kind == 7) {  // an option: its name, and its choice with arrows (as a shop's option rows)
            bar();
            const auto k = r.text.find('\x1f');
            const std::string lab = k == std::string::npos ? r.text : r.text.substr(0, k);
            const auto chips = cc_chips(k == std::string::npos ? std::string() : r.text.substr(k + 1));
            const int cur = static_cast<int>(r.value.find('1'));
            const std::string val = cur >= 0 && cur < static_cast<int>(chips.size()) ? chips[cur] : std::string("-");
            const float vw = opt_vw > 0 ? opt_vw : su_opt_vw(r), vx = LX1 - vw - 8 * s;
            d.text(sel ? SF_ROW_B : SF_ROW, lab, LX0 + 18 * s, y, vx - LX0 - 26 * s, rh - 8 * s, fg);
            fits(i == v.sel, lab, vx - LX0 - 26 * s);
            d.wtext(SF_ICON, L"\xE76B", vx, y, 26 * s, rh - 8 * s, sel ? SU_INK : su_a(SU_WHITE, 0.55f));
            d.text(SF_TAB, su_upper(val), vx + 26 * s, y, vw - 52 * s, rh - 8 * s, sel ? SU_INK : SU_WHITE, 1);
            d.wtext(SF_ICON, L"\xE76C", vx + vw - 26 * s, y, 26 * s, rh - 8 * s, sel ? SU_INK : su_a(SU_WHITE, 0.55f));
            const int nc = static_cast<int>(chips.size());
            if (nc > 1 && nc <= 8) {  // where the choice is among them: small bars under it
                const float bw = 14 * s, gap = 4 * s, tot = nc * bw + (nc - 1) * gap, bx0 = vx + vw / 2 - tot / 2;
                for (int c = 0; c < nc; ++c)
                    d.rect(bx0 + c * (bw + gap), y + rh - 12 * s, bw, 3 * s, c == cur ? (sel ? SU_INK : SU_WHITE) : (sel ? su_a(SU_INK, 0.2f) : su_a(SU_WHITE, 0.22f)));
            }
        } else if (r.kind == 6) {  // a line of a list: what can be put on
            bar();
            float nx = LX0 + 18 * s;
            const std::string shown = r.value == "trying on" ? std::string("TRYING ON") : r.value;
            const float vw = shown.empty() ? 0 : std::min(LW * 0.42f, su_width(SF_VALUE, shown) + 12 * s);
            const float rw = r.on ? 30 * s : 0;
            d.text(sel ? SF_ROW_B : SF_ROW, r.text, nx, y, LX1 - nx - vw - rw - 26 * s, rh, fg);
            fits(i == v.sel, r.text, LX1 - nx - vw - rw - 26 * s);
            if (!r.value.empty())
                d.text(SF_VALUE, shown, LX1 - vw - rw - 16 * s, y, vw, rh, (r.value == "trying on" || r.value.rfind("press again", 0) == 0) ? mark : fgd, 2);
            if (r.on) {  // worn now: a tick in a ring, as the shops mark what you have on
                const float cxx = LX1 - 22 * s, cy = y + rh / 2;
                d.dot(cxx, cy, 11 * s, sel ? SU_INK : SU_WHITE);
                d.wtext(SF_ICON, L"\xE73E", cxx - 11 * s, cy - 11 * s, 22 * s, 22 * s, sel ? SU_WHITE : SU_INK);
            }
        } else {  // a button: a line with an arrow
            bar();
            float nx = LX0 + 18 * s;
            if (r.on) {
                d.diamond(nx + 4 * s, y + rh / 2, 4 * s, mark);
                nx += 14 * s;
            }
            const bool conf = r.value == "press again";  // a reset waiting to be confirmed
            const std::string shown = conf ? std::string("PRESS AGAIN") : r.value;      // else what it is about ("for faster looks")
            const float vw = shown.empty() ? 0 : std::min(su_width(SF_VALUE, shown) + 12 * s, (LX1 - nx) * 0.42f);
            d.text(sel ? SF_ROW_B : SF_ROW, su_keep_tail(sel ? SF_ROW_B : SF_ROW, r.text, LX1 - nx - 50 * s - vw), nx, y, LX1 - nx - 50 * s - vw, rh, fg);
            fits(i == v.sel, r.text, LX1 - nx - 50 * s - vw);
            if (!shown.empty())
                d.text(SF_VALUE, shown, LX1 - 50 * s - vw, y, vw, rh, conf ? mark : fgd, 2);
            d.wtext(SF_ICON, L"\xE76C", LX1 - 40 * s, y, 24 * s, rh, sel ? SU_INK : su_a(SU_WHITE, 0.6f));
        }
    }
    if (fade_layer) {
        rt->PopLayer();
        su_rel(fade_layer);
    }
    rt->PopAxisAlignedClip();
    if (int bh = 0, by = 0; cc_sbar(L, bh, by)) {  // the scroll bar: a thin line right of the list
        const bool lit = w.hover_sbar || w.sdrag >= 0;
        const float sx = PW - 22 * s;
        d.rect(sx, static_cast<float>(L.top), (lit ? 6 : 3) * s, static_cast<float>(room), su_a(SU_WHITE, 0.10f));
        d.rect(sx, static_cast<float>(by), (lit ? 6 : 3) * s, static_cast<float>(bh), su_a(SU_WHITE, lit ? 0.95f : 0.7f));
    }
    if (pickable > 1) {  // "4 / 11"
        char b[32];
        snprintf(b, sizeof b, "%d  /  %d", std::max(1, pick_at), pickable);
        d.text(SF_COUNT, b, LX0 + 4 * s, static_cast<float>(L.cnt_y), 200 * s, 30 * s, SU_DIM);
    }
    // the panel's foot: a line, the note (what just happened), a turning ring while something is busy
    d.rect(LX0, static_cast<float>(L.note_y - 8 * s), LW, 1 * s, su_a(SU_WHITE, 0.14f));
    {
        float nx = LX0 + 4 * s;
        if (v.busy) {
            const float cx = nx + 10 * s, cy = L.note_y + 22 * s;
            for (int k = 0; k < 8; ++k) {
                const int age = ((v.busy - 1) - k + 8) % 8;
                const float a = 6.2831853f * k / 8.f;
                d.dot(cx + std::sin(a) * 8 * s, cy - std::cos(a) * 8 * s, (age == 0 ? 2.6f : 2.f) * s, age == 0 ? SU_GOLD : su_a(SU_WHITE, age < 3 ? 0.55f : 0.2f));
            }
            nx += 30 * s;
        }
        const std::string note = v.busy && v.note.empty() ? std::string("Working on the look...") : v.note;
        // what the chosen row does, or its whole name (not when the note already says it: then the note has both lines)
        const std::string desc = !v.desc.empty() ? v.desc : note.find(cut) == std::string::npos ? cut : std::string();
        // the note in the wrapping font, in whole lines only (12-10 review: measured in one font and drawn in another, and a
        // last line showed cut through its letters); returns the height it took
        auto note2 = [&](UINT32 lines) -> float {
            if (note.empty() || !g_su.fmt[SF_NOTEW] || !g_su.dw)
                return 0.f;
            const std::wstring wn = cc_w(note);
            IDWriteTextLayout* tl = nullptr;
            float h = 0;
            if (SUCCEEDED(g_su.dw->CreateTextLayout(wn.c_str(), static_cast<UINT32>(wn.size()), g_su.fmt[SF_NOTEW], LX1 - nx, 400.f, &tl))) {
                DWRITE_TEXT_METRICS m{};
                if (SUCCEEDED(tl->GetMetrics(&m)) && m.lineCount > 0) {
                    {  // the height of the lines shown, line by line (review: one taller line, e.g. a fallback font, is not the average)
                        DWRITE_LINE_METRICS lm[8]{};
                        UINT32 got = 0;
                        if (SUCCEEDED(tl->GetLineMetrics(lm, 8, &got)))  // (more than 8 lines: not filled, the average below)
                            for (UINT32 i = 0; i < std::min({got, lines, 8u}); ++i)
                                h += lm[i].height;
                        if (h <= 0)
                            h = m.height / static_cast<float>(m.lineCount) * static_cast<float>(std::min(m.lineCount, lines));
                    }
                    tl->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                    if (m.lineCount > lines) {  // more than fits: the last line shown ends in "..."
                        IDWriteInlineObject* ell = nullptr;
                        if (SUCCEEDED(g_su.dw->CreateEllipsisTrimmingSign(tl, &ell))) {
                            DWRITE_TRIMMING tr{DWRITE_TRIMMING_GRANULARITY_WORD, 0, 0};
                            tl->SetTrimming(&tr, ell);
                            tl->SetMaxHeight(h + 0.5f);
                        }
                        su_rel(ell);
                    }
                    rt->PushAxisAlignedClip(D2D1::RectF(nx, static_cast<float>(L.note_y), LX1, L.note_y + 4 * s + h), D2D1_ANTIALIAS_MODE_ALIASED);
                    rt->DrawTextLayout(D2D1::Point2F(nx, L.note_y + 4 * s), tl, d.b(su_a(SU_WHITE, 0.92f)));
                    rt->PopAxisAlignedClip();
                }
            }
            su_rel(tl);
            return h;
        };
        if (!desc.empty() && g_su.fmt[SF_HELPW]) {  // under the note (in its place when there is none)
            float nh = 0;
            if (!note.empty() && su_width(SF_NOTE, note) <= LX1 - nx)
                d.text(SF_NOTE, note, nx, static_cast<float>(L.note_y) - 4 * s, LX1 - nx, 34 * s, su_a(SU_WHITE, 0.92f));
            else
                nh = note2(2);  // too long for one line: two, the description under them
            const std::wstring ws = cc_w(desc);
            g_su.fmt[SF_HELPW]->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            const float dy = note.empty() ? L.note_y : nh > 0 ? L.note_y + 6 * s + nh : L.note_y + 28 * s;
            rt->PushAxisAlignedClip(D2D1::RectF(LX0, dy, LX1, static_cast<float>(H) - 8 * s), D2D1_ANTIALIAS_MODE_ALIASED);
            rt->DrawText(ws.c_str(), static_cast<UINT32>(ws.size()), g_su.fmt[SF_HELPW], D2D1::RectF(LX0 + 4 * s, dy, LX1, static_cast<float>(H) - 8 * s), d.b(su_a(SU_WHITE, 0.6f)));
            rt->PopAxisAlignedClip();
        } else
            note2(3);  // the note alone: up to three lines (a reset's "Press again to ..." needs them at 1080p)
    }

    // top right: whose body is on the screen, the tools, close
    {
        const float hy = 30 * s, hh = 38 * s;
        float x = W - 30 * s;
        // close
        const float cw = hh;
        x -= cw;
        d.round(x, hy, cw, hh, 4 * s, w.hover_close ? su_a(SU_PINK, 0.85f) : su_a(SU_INK, 0.55f));
        d.wtext(SF_ICON, L"\xE711", x, hy, cw, hh, SU_WHITE);
        g_suh.boxes.push_back({x, hy, x + cw, hy + hh, 5, 0});
        x -= 16 * s;
        // the characters
        const char* names[3] = {"LUCIA", "JASON", nullptr};
        std::string any = v.who == 3 && !v.npc.empty() ? su_upper(v.npc) : "ANY PERSON";
        float ww[3];
        for (int i = 0; i < 3; ++i)
            ww[i] = su_width(SF_TAB, i == 2 ? any : names[i]) + 30 * s;
        const float segw = ww[0] + ww[1] + ww[2];
        x -= segw;
        d.round(x - 4 * s, hy - 4 * s, segw + 8 * s, hh + 8 * s, 6 * s, su_a(SU_INK, 0.55f));
        float sx = x;
        for (int i = 0; i < 3; ++i) {
            const bool lit = v.who == i + 1, can = lit || v.swap == 1 || i == 2;
            const bool hov = w.hover_who == i && can && !lit;
            d.round(sx, hy, ww[i], hh, 4 * s, lit ? SU_WHITE : hov ? su_a(SU_WHITE, 0.16f) : su_a(SU_WHITE, 0.0f));
            d.text(SF_TAB, i == 2 ? any : names[i], sx, hy, ww[i], hh, lit ? SU_INK : can ? su_a(SU_WHITE, 0.92f) : su_a(SU_WHITE, 0.35f), 1);
            g_suh.boxes.push_back({sx, hy, sx + ww[i], hy + hh, 2, i});
            sx += ww[i];
        }
        // the tools, under the characters, right-aligned: body dots, hold for before, redo, undo
        float tx = static_cast<float>(W) - 30 * s;
        const float ty = hy + hh + 14 * s, th = 34 * s;
        struct Tb {
            int i;
            const wchar_t* icon;
            const char* label;
            bool lit, can;
        };
        const Tb tbs[5] = {{0, L"\xE7C9", v.grab > 0 ? "DOTS ON" : "DOTS OFF", v.grab > 0, v.grab >= 0},
                           {1, L"\xE890", "HOLD: BEFORE", v.cmp, v.can_cmp},
                           {2, L"\xE7A6", "REDO", false, v.can_redo},
                           {3, L"\xE7A7", "UNDO", false, v.can_undo},
                           {4, L"\xE8B1", "SURPRISE ME", false, v.can_surprise}};  // 12-10: a whole random character (Shuffle icon)
        for (const Tb& t : tbs) {
            if ((t.i == 0 && v.grab < 0) || (t.i == 4 && !v.can_surprise))
                continue;
            const float bw = su_width(SF_SUBTAB, t.label) + 44 * s;
            tx -= bw;
            const bool hov = w.hover_btn == t.i && t.can;
            d.round(tx, ty, bw, th, 4 * s, t.lit ? SU_WHITE : hov ? su_a(SU_WHITE, 0.2f) : su_a(SU_INK, 0.5f));
            const SuCol c = t.lit ? SU_INK : t.can ? su_a(SU_WHITE, 0.9f) : su_a(SU_WHITE, 0.3f);
            d.wtext(SF_ICON, t.icon, tx + 8 * s, ty, 22 * s, th, c);
            d.text(SF_SUBTAB, t.label, tx + 34 * s, ty, bw - 40 * s, th, c);
            g_suh.boxes.push_back({tx, ty, tx + bw, ty + th, 3, t.i});
            tx -= 8 * s;
        }
    }
    // bottom right: the views (face, upper body, whole body) and the buttons to press
    {
        const float py = static_cast<float>(L.prompt_y), ph = 40 * s;
        g_suh.prompts = su_prompts(v);
        float x = W - 34 * s;
        std::vector<float> xs(g_suh.prompts.size());
        for (int i = static_cast<int>(g_suh.prompts.size()) - 1; i >= 0; --i) {
            const SuPrompt& p = g_suh.prompts[i];
            const float lw = su_width(SF_PROMPT, su_upper(p.label));
            float kw = 0;
            const float kwg = p.key == "LBRB" ? 86 * s : (p.key == "A" || p.key == "B" || p.key == "X" || p.key == "Y" || p.key == "DPAD_LR") ? 30 * s
                              : p.key == "A_HOLD" ? 33 * s : p.key == "RS" ? 40 * s : std::max(30 * s, su_width(SF_GLYPH, p.key) + 18 * s);
            kw = kwg;
            const float bw = kw + 10 * s + lw;
            x -= bw;
            xs[i] = x;
            x -= 26 * s;
        }
        // a dark band behind the buttons so they read over any picture
        const float band_x = (xs.empty() ? W : xs[0]) - 22 * s;
        {
            ID2D1LinearGradientBrush* gb = nullptr;
            ID2D1GradientStopCollection* st = nullptr;
            const D2D1_GRADIENT_STOP gs[2] = {{0.f, D2D1::ColorF(0, 0, 0, 0)}, {1.f, D2D1::ColorF(0, 0, 0, 0.42f)}};
            const float bx0 = std::max(PW, band_x - 120 * s);
            // its left end fades out too (a hard edge showed over plain sky and walls): a layer whose opacity rises over 160 px
            ID2D1LinearGradientBrush* mb = nullptr;
            ID2D1GradientStopCollection* ms = nullptr;
            ID2D1Layer* lay = nullptr;
            const D2D1_GRADIENT_STOP mg[2] = {{0.f, D2D1::ColorF(0, 0, 0, 0)}, {1.f, D2D1::ColorF(0, 0, 0, 1)}};
            const bool masked = SUCCEEDED(rt->CreateGradientStopCollection(mg, 2, &ms)) &&
                                SUCCEEDED(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(bx0, 0), D2D1::Point2F(bx0 + 160 * s, 0)), ms, &mb)) &&
                                SUCCEEDED(rt->CreateLayer(&lay));
            if (masked)
                rt->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(), 1.f, mb), lay);
            if (SUCCEEDED(rt->CreateGradientStopCollection(gs, 2, &st)) &&
                SUCCEEDED(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, py - 40 * s), D2D1::Point2F(0, static_cast<float>(H))), st, &gb)))
                rt->FillRectangle(D2D1::RectF(bx0, py - 40 * s, static_cast<float>(W), static_cast<float>(H)), gb);
            if (masked)
                rt->PopLayer();
            su_rel(lay);
            su_rel(mb);
            su_rel(ms);
            su_rel(gb);
            su_rel(st);
        }
        for (size_t i = 0; i < g_suh.prompts.size(); ++i) {
            const SuPrompt& p = g_suh.prompts[i];
            float kw = 0;
            const bool hov = g_suh.hover_prompt == static_cast<int>(i) && p.ev;
            su_icon_key(d, p.key, xs[i], py + ph / 2, s, kw);
            const float lx = xs[i] + kw + 10 * s, lw = su_width(SF_PROMPT, su_upper(p.label));
            d.text(SF_PROMPT, su_upper(p.label), lx, py, lw + 4 * s, ph, hov ? SU_GOLD : SU_WHITE);
            if (p.ev)
                g_suh.boxes.push_back({xs[i] - 4 * s, py, lx + lw + 4 * s, py + ph, 6, static_cast<int>(i)});
        }
        // the views, above the buttons
        // shop-ui: the shop's framings top to bottom, then the whole body (ids are cc_cam_view's: 0 face, 1 upper, 3 legs, 4 feet, 2 whole)
        const char* vn[5] = {"FACE", "UPPER BODY", "LEGS", "FEET", "WHOLE BODY"};
        const int vid[5] = {0, 1, 3, 4, 2};
        float vx = W - 34 * s;
        const float vy = py - 58 * s, vh = 34 * s;
        float vw[5], tot = 0;
        for (int i = 0; i < 5; ++i)
            vw[i] = su_width(SF_SUBTAB, vn[i]) + 28 * s, tot += vw[i];
        vx -= tot;
        d.round(vx - 4 * s, vy - 4 * s, tot + 8 * s, vh + 8 * s, 6 * s, su_a(SU_INK, 0.55f));
        if (su_pad(v)) {
            float kw = 0;
            su_icon_key(d, "R3", vx - 64 * s, vy + vh / 2, s, kw);
        }
        for (int i = 0; i < 5; ++i) {
            const bool lit = v.cam == vid[i], hov = w.hover_view == vid[i] && !lit;
            d.round(vx, vy, vw[i], vh, 4 * s, lit ? SU_WHITE : hov ? su_a(SU_WHITE, 0.16f) : su_a(SU_WHITE, 0.f));
            d.text(SF_SUBTAB, vn[i], vx, vy, vw[i], vh, lit ? SU_INK : su_a(SU_WHITE, 0.9f), 1);
            g_suh.boxes.push_back({vx, vy, vx + vw[i], vy + vh, 4, vid[i]});
            vx += vw[i];
        }
    }
    if (rt->EndDraw() == static_cast<HRESULT>(D2DERR_RECREATE_TARGET)) {
        su_free();
        g_su.failed = false;
        w.dirty = true;  // draw it again on the new device
        return false;
    }
    return true;
}
// draw the view into the bitmap (W x H, the game window's size); false when it could not be drawn
bool su_render(const CcView& v, CcWin& w, int W, int H)
{
    if (!su_init() || !su_target(W, H))
        return false;
    su_fonts(w.s);
    return su_paint_into(v, w, W, H);
}
// put the bitmap on the window (it covers the game window: x, y its top left on the screen)
void su_present(HWND wnd, int x, int y, int alpha = 255)
{
    if (!g_su.mem)
        return;
    HDC sdc = GetDC(nullptr);
    POINT dst{x, y}, src{0, 0};
    SIZE sz{g_su.W, g_su.H};
    BLENDFUNCTION bf{AC_SRC_OVER, 0, static_cast<BYTE>(std::clamp(alpha, 0, 255)), AC_SRC_ALPHA};
    UpdateLayeredWindow(wnd, sdc, &dst, &sz, g_su.mem, &src, 0, &bf, ULW_ALPHA);
    ReleaseDC(nullptr, sdc);
}
// the bitmap as a PNG with its see-through-ness (straight alpha, as a PNG wants it)
bool su_save_png(const std::wstring& path)
{
    if (!g_su.bits || g_su.W <= 0 || g_su.H <= 0)
        return false;
    const int W = g_su.W, H = g_su.H;
    std::vector<uint8_t> px(static_cast<size_t>(W) * H * 4);
    const uint8_t* s = static_cast<const uint8_t*>(g_su.bits);
    for (size_t i = 0; i < px.size(); i += 4) {
        const uint8_t a = s[i + 3];
        px[i + 3] = a;
        for (int c = 0; c < 3; ++c)
            px[i + c] = a ? static_cast<uint8_t>(std::min(255, s[i + c] * 255 / a)) : 0;
    }
    const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* wf = nullptr;
    IWICStream* st = nullptr;
    IWICBitmapEncoder* en = nullptr;
    IWICBitmapFrameEncode* fr = nullptr;
    bool ok = false;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wf))) && SUCCEEDED(wf->CreateStream(&st)) &&
        SUCCEEDED(st->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) && SUCCEEDED(wf->CreateEncoder(GUID_ContainerFormatPng, nullptr, &en)) &&
        SUCCEEDED(en->Initialize(st, WICBitmapEncoderNoCache)) && SUCCEEDED(en->CreateNewFrame(&fr, nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) &&
        SUCCEEDED(fr->SetSize(W, H))) {
        WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA;
        if (SUCCEEDED(fr->SetPixelFormat(&pf)) && pf == GUID_WICPixelFormat32bppBGRA &&
            SUCCEEDED(fr->WritePixels(H, W * 4, static_cast<UINT>(px.size()), px.data())) && SUCCEEDED(fr->Commit()) && SUCCEEDED(en->Commit()))
            ok = true;
    }
    su_rel(fr);
    su_rel(en);
    su_rel(st);
    su_rel(wf);
    if (SUCCEEDED(co))
        CoUninitialize();
    return ok;
}
// the mouse: what is under (x, y) in the list (row index or -1)
int su_row_at(const CcLay& L, int x, int y)
{
    if (x < L.list_x0 || x >= L.list_x1 || y < L.top || y >= L.bot)
        return -1;
    for (int i = 0; i < static_cast<int>(g_ccw.v.rows.size()); ++i) {
        const int ry = L.top + cc_row_y(i) - su_scroll_now();
        if (y >= ry && y < ry + cc_row_h(g_ccw.v.rows[i]))
            return i;
    }
    return -1;
}
