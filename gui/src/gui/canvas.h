// canvas.h - a small drawing helper on top of Windows GDI+ (shapes) and GDI (text).
//
// Everything is drawn in "logical" pixels. The canvas multiplies by a scale
// factor, so the whole window grows and shrinks smoothly on any screen size.
// Nothing here knows about ambulances; it only draws rectangles, lines,
// circles and text. GDI+ ships with every copy of Windows, so no extra
// library has to be installed.
#ifndef CANVAS_H
#define CANVAS_H

#include <windows.h>
#include <gdiplus.h>

#include <map>
#include <string>

struct Col {
    BYTE r, g, b, a;
};
inline Col rgba(int r, int g, int b, int a = 255) { return Col{(BYTE)r, (BYTE)g, (BYTE)b, (BYTE)a}; }
inline Col hex(unsigned v, int a = 255) { return rgba((v >> 16) & 255, (v >> 8) & 255, v & 255, a); }
inline Col withAlpha(Col c, int a) { return Col{c.r, c.g, c.b, (BYTE)(a < 0 ? 0 : a > 255 ? 255 : a)}; }
inline Col mix(Col a, Col b, float t) {
    return Col{(BYTE)(a.r + (b.r - a.r) * t), (BYTE)(a.g + (b.g - a.g) * t), (BYTE)(a.b + (b.b - a.b) * t),
               (BYTE)(a.a + (b.a - a.a) * t)};
}

enum Align { LEFT = 0, CENTER = 1, RIGHT = 2 };

class Canvas {
public:
    float s = 1.0f;                  // logical -> physical pixels
    std::wstring face = L"Segoe UI";  // UI font
    std::wstring mono = L"Consolas";  // code / numbers font

    ~Canvas() {
        for (auto& f : fonts) DeleteObject(f.second);
    }

    void begin(HDC target, float scale) {
        if (scale != s) {
            for (auto& f : fonts) DeleteObject(f.second);
            fonts.clear();
        }
        dc = target;
        s = scale;
        g = new Gdiplus::Graphics(dc);
        g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g->ScaleTransform(s, s);
    }
    void end() {
        delete g;
        g = nullptr;
    }
    Gdiplus::Graphics* gfx() { return g; }

    // ---------- shapes ----------
    void rect(float x, float y, float w, float h, Col c) {
        Gdiplus::SolidBrush b(gc(c));
        g->FillRectangle(&b, x, y, w, h);
    }
    void vgradient(float x, float y, float w, float h, Col top, Col bottom) {
        Gdiplus::LinearGradientBrush b(Gdiplus::RectF(x, y - 1, w, h + 2), gc(top), gc(bottom),
                                       Gdiplus::LinearGradientModeVertical);
        g->FillRectangle(&b, x, y, w, h);
    }
    void hgradient(float x, float y, float w, float h, Col left, Col right) {
        Gdiplus::LinearGradientBrush b(Gdiplus::RectF(x - 1, y, w + 2, h), gc(left), gc(right),
                                       Gdiplus::LinearGradientModeHorizontal);
        g->FillRectangle(&b, x, y, w, h);
    }
    void round(float x, float y, float w, float h, float r, Col c) {
        Gdiplus::GraphicsPath p;
        rrPath(p, x, y, w, h, r);
        Gdiplus::SolidBrush b(gc(c));
        g->FillPath(&b, &p);
    }
    void roundGradient(float x, float y, float w, float h, float r, Col top, Col bottom) {
        Gdiplus::GraphicsPath p;
        rrPath(p, x, y, w, h, r);
        Gdiplus::LinearGradientBrush b(Gdiplus::RectF(x, y - 1, w, h + 2), gc(top), gc(bottom),
                                       Gdiplus::LinearGradientModeVertical);
        g->FillPath(&b, &p);
    }
    void roundStroke(float x, float y, float w, float h, float r, float width, Col c) {
        Gdiplus::GraphicsPath p;
        rrPath(p, x, y, w, h, r);
        Gdiplus::Pen pen(gc(c), width);
        g->DrawPath(&pen, &p);
    }
    void line(float x1, float y1, float x2, float y2, float width, Col c, bool dashed = false, float dashOffset = 0) {
        Gdiplus::Pen pen(gc(c), width);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        if (dashed) {
            Gdiplus::REAL pattern[2] = {2.0f, 2.0f};
            pen.SetDashPattern(pattern, 2);
            pen.SetDashOffset(dashOffset);
        }
        g->DrawLine(&pen, x1, y1, x2, y2);
    }
    void bezier(float x1, float y1, float cx1, float cy1, float cx2, float cy2, float x2, float y2, float width,
                Col c) {
        Gdiplus::Pen pen(gc(c), width);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        g->DrawBezier(&pen, x1, y1, cx1, cy1, cx2, cy2, x2, y2);
    }
    void circle(float cx, float cy, float r, Col c) {
        Gdiplus::SolidBrush b(gc(c));
        g->FillEllipse(&b, cx - r, cy - r, 2 * r, 2 * r);
    }
    void ring(float cx, float cy, float r, float width, Col c) {
        Gdiplus::Pen pen(gc(c), width);
        g->DrawEllipse(&pen, cx - r, cy - r, 2 * r, 2 * r);
    }
    void arc(float cx, float cy, float r, float width, float startDeg, float sweepDeg, Col c) {
        Gdiplus::Pen pen(gc(c), width);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        g->DrawArc(&pen, cx - r, cy - r, 2 * r, 2 * r, startDeg, sweepDeg);
    }
    // A soft glow: a few transparent circles of growing size.
    void glow(float cx, float cy, float r, Col c) {
        for (int i = 4; i >= 1; i--) circle(cx, cy, r * (0.6f + 0.25f * i), withAlpha(c, c.a / (2 + i * 2)));
    }
    void triangle(float x1, float y1, float x2, float y2, float x3, float y3, Col c) {
        Gdiplus::PointF p[3] = {{x1, y1}, {x2, y2}, {x3, y3}};
        Gdiplus::SolidBrush b(gc(c));
        g->FillPolygon(&b, p, 3);
    }
    // A white "+" sign (hospital / ambulance symbol).
    void cross(float cx, float cy, float size, Col c) {
        float t = size * 0.34f;
        rect(cx - t / 2, cy - size / 2, t, size, c);
        rect(cx - size / 2, cy - t / 2, size, t, c);
    }

    // ---------- text (GDI gives the sharpest text on Windows) ----------
    // weight: 400 normal, 600 semibold, 700 bold, 800 heavy
    float textWidth(const std::wstring& str, float size, int weight = 400, bool useMono = false) {
        HDC h = g->GetHDC();
        SelectObject(h, font(size, weight, useMono));
        SIZE sz;
        GetTextExtentPoint32W(h, str.c_str(), (int)str.size(), &sz);
        g->ReleaseHDC(h);
        return sz.cx / s;
    }
    // (x, y) is the top-left corner (or top-centre / top-right with align).
    void text(float x, float y, const std::wstring& str, float size, int weight, Col c, Align align = LEFT,
              bool useMono = false) {
        HDC h = g->GetHDC();
        SelectObject(h, font(size, weight, useMono));
        SetBkMode(h, TRANSPARENT);
        SetTextColor(h, RGB(c.r, c.g, c.b));
        SetTextAlign(h, (align == CENTER ? TA_CENTER : align == RIGHT ? TA_RIGHT : TA_LEFT) | TA_TOP);
        TextOutW(h, (int)(x * s + 0.5f), (int)(y * s + 0.5f), str.c_str(), (int)str.size());
        g->ReleaseHDC(h);
    }
    // Same, but y is the vertical middle of the text.
    void textMid(float x, float ymid, const std::wstring& str, float size, int weight, Col c, Align align = LEFT,
                 bool useMono = false) {
        text(x, ymid - size * 0.62f, str, size, weight, c, align, useMono);
    }
    // Wraps text inside a box of width w. Returns the height used.
    float paragraph(float x, float y, float w, const std::wstring& str, float size, int weight, Col c,
                    float lineGap = 1.38f) {
        std::wstring line, word;
        float yy = y;
        auto flush = [&]() {
            if (!line.empty()) text(x, yy, line, size, weight, c);
            yy += size * lineGap;
            line.clear();
        };
        for (size_t i = 0; i <= str.size(); i++) {
            wchar_t ch = i < str.size() ? str[i] : L' ';
            if (ch == L'\n') {
                if (!word.empty()) {
                    std::wstring t = line.empty() ? word : line + L" " + word;
                    if (textWidth(t, size, weight) > w && !line.empty()) {
                        flush();
                        line = word;
                    } else
                        line = t;
                    word.clear();
                }
                flush();
                continue;
            }
            if (ch == L' ') {
                if (word.empty()) continue;
                std::wstring t = line.empty() ? word : line + L" " + word;
                if (textWidth(t, size, weight) > w && !line.empty()) {
                    flush();
                    line = word;
                } else
                    line = t;
                word.clear();
            } else
                word += ch;
        }
        if (!line.empty()) flush();
        return yy - y;
    }

    static Gdiplus::Color gc(Col c) { return Gdiplus::Color(c.a, c.r, c.g, c.b); }

private:
    HDC dc = nullptr;
    Gdiplus::Graphics* g = nullptr;
    std::map<long long, HFONT> fonts;

    HFONT font(float size, int weight, bool useMono) {
        long long key = (long long)(size * 10) * 10000 + weight * 10 + (useMono ? 1 : 0);
        auto it = fonts.find(key);
        if (it != fonts.end()) return it->second;
        HFONT f = CreateFontW(-(int)(size * s + 0.5f), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS,
                              CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                              (useMono ? mono : face).c_str());
        fonts[key] = f;
        return f;
    }
    static void rrPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
        float d = r * 2;
        if (d > w) d = w;
        if (d > h) d = h;
        if (d <= 0.5f) {
            p.AddRectangle(Gdiplus::RectF(x, y, w, h));
            return;
        }
        p.AddArc(x, y, d, d, 180, 90);
        p.AddArc(x + w - d, y, d, d, 270, 90);
        p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
        p.AddArc(x, y + h - d, d, d, 90, 90);
        p.CloseFigure();
    }
};

#endif
