// draw.cpp - everything you see: header, city map, side panels and charts.
// Immediate-mode style: every frame redraws the whole window from the App
// state, and a button both draws itself and reports whether it was clicked.
#include "draw.h"

#include <algorithm>
#include <cmath>

#include "core.h"

namespace {

// ------------------------------------------------------------------ theme
const Col BG = hex(0x0A0F1C), PANEL = hex(0x111827), PANEL2 = hex(0x172033), BORDER = hex(0x24314B);
const Col TEXT = hex(0xE6EDF7), MUTED = hex(0x8D9AB3), DIM = hex(0x5B6780);
const Col RED = hex(0xFF4D5E), RED2 = hex(0xE11D48), CYAN = hex(0x22D3EE), GREEN = hex(0x34D399);
const Col AMBER = hex(0xFBBF24), BLUE = hex(0x3B82F6), VIOLET = hex(0xA78BFA), PINK = hex(0xF472B6);
const Col ALGO_COL[ALGO_COUNT] = {AMBER, CYAN, VIOLET, PINK};
const Col HOSP_COL[8] = {GREEN, hex(0x60A5FA), AMBER, PINK, VIOLET, hex(0xF97316), CYAN, hex(0xA3E635)};
const float PANEL_W = 384;
const float PI = 3.14159265f;

// Shared by the helpers below for the frame being drawn.
Canvas* C;
App* A;
const Input* I;
int activeSlider = -1;

float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
float easeOut(float t) {
    t = clampf(t, 0, 1);
    return 1 - (1 - t) * (1 - t) * (1 - t);
}

// ------------------------------------------------------------------ widgets

bool hit(float x, float y, float w, float h) { return I->mx >= x && I->mx < x + w && I->my >= y && I->my < y + h; }

enum Style { NORMAL, PRIMARY, SELECTED, GHOST };

bool button(float x, float y, float w, float h, const std::wstring& label, Style st = NORMAL, bool enabled = true,
            float fs = 12.5f) {
    bool over = enabled && hit(x, y, w, h);
    if (over) A->wantHand = true;
    if (st == PRIMARY) {
        Col top = enabled ? (over ? hex(0xFF6B7A) : RED) : hex(0x4B2530);
        Col bot = enabled ? (over ? hex(0xF43F5E) : RED2) : hex(0x3B1F28);
        if (enabled) C->glow(x + w / 2, y + h / 2, h * 0.9f, withAlpha(RED, over ? 60 : 30));
        C->roundGradient(x, y, w, h, h / 2.6f, top, bot);
        C->textMid(x + w / 2, y + h / 2, label, fs, 800, enabled ? hex(0xFFFFFF) : DIM, CENTER);
    } else if (st == SELECTED) {
        C->round(x, y, w, h, 8, withAlpha(CYAN, 38));
        C->roundStroke(x, y, w, h, 8, 1.5f, CYAN);
        C->textMid(x + w / 2, y + h / 2, label, fs, 700, TEXT, CENTER);
    } else if (st == GHOST) {
        if (over) C->round(x, y, w, h, 8, withAlpha(TEXT, 18));
        C->textMid(x + w / 2, y + h / 2, label, fs, 600, over ? TEXT : MUTED, CENTER);
    } else {
        C->round(x, y, w, h, 8, over ? hex(0x24304A) : PANEL2);
        C->roundStroke(x, y, w, h, 8, 1, over ? hex(0x3A4A6B) : BORDER);
        C->textMid(x + w / 2, y + h / 2, label, fs, 600, enabled ? TEXT : DIM, CENTER);
    }
    return over && I->clicked;
}

// Horizontal slider. Returns true while the value changes.
bool slider(int id, float x, float y, float w, int& value, int lo, int hi, int step) {
    float t = (float)(value - lo) / (hi - lo);
    bool over = hit(x - 8, y - 10, w + 16, 22);
    if (over) A->wantHand = true;
    if (over && I->clicked) activeSlider = id;
    if (!I->down && activeSlider == id) activeSlider = -1;
    int old = value;
    if (activeSlider == id) {
        float u = clampf((I->mx - x) / w, 0, 1);
        value = lo + (int)std::lround(u * (hi - lo) / step) * step;
        t = (float)(value - lo) / (hi - lo);
    }
    C->round(x, y - 3, w, 6, 3, hex(0x26324A));
    C->hgradient(x, y - 3, w * t, 6, BLUE, CYAN);
    C->circle(x + w * t, y, activeSlider == id ? 10 : 8, TEXT);
    C->circle(x + w * t, y, 4, CYAN);
    return value != old;
}

void checkbox(float x, float y, const std::wstring& label, bool& v) {
    float w = 22 + C->textWidth(label, 12, 500);
    bool over = hit(x, y - 2, w, 20);
    if (over) A->wantHand = true;
    if (over && I->clicked) v = !v;
    C->round(x, y, 16, 16, 4, v ? CYAN : PANEL2);
    C->roundStroke(x, y, 16, 16, 4, 1, v ? CYAN : BORDER);
    if (v) {
        C->line(x + 4, y + 8.5f, x + 7, y + 11.5f, 2, BG);
        C->line(x + 7, y + 11.5f, x + 12.5f, y + 5, 2, BG);
    }
    C->textMid(x + 22, y + 8, label, 12, 500, over ? TEXT : MUTED);
}

void card(float x, float y, float w, float h, const std::wstring& title = L"") {
    C->round(x, y, w, h, 14, PANEL);
    C->roundStroke(x, y, w, h, 14, 1, BORDER);
    if (!title.empty()) C->text(x + 16, y + 13, title, 10.5f, 700, MUTED);
}

void pill(float x, float ymid, const std::wstring& s, Col bg, Col fg, float fs = 11, Align al = LEFT) {
    float w = C->textWidth(s, fs, 700) + 16;
    if (al == CENTER) x -= w / 2;
    if (al == RIGHT) x -= w;
    C->round(x, ymid - fs * 0.95f, w, fs * 1.9f, fs * 0.95f, bg);
    C->textMid(x + 8, ymid, s, fs, 700, fg);
}

// Small "spinner" for work running in the background.
void spinner(float cx, float cy, float r, Col c) {
    C->ring(cx, cy, r, 2.5f, withAlpha(c, 50));
    C->arc(cx, cy, r, 2.5f, std::fmod(A->time * 360, 360.0f), 100, c);
}

// ------------------------------------------------------------------ icons

void hospitalIcon(float cx, float cy, float sz, Col fill, bool full) {
    Col f = full ? hex(0x475569) : fill;
    if (!full) C->glow(cx, cy, sz * 0.9f, withAlpha(fill, 70));
    C->roundGradient(cx - sz / 2, cy - sz / 2, sz, sz, sz * 0.26f, mix(f, hex(0xFFFFFF), 0.18f), f);
    C->roundStroke(cx - sz / 2, cy - sz / 2, sz, sz, sz * 0.26f, 1.2f, withAlpha(hex(0xFFFFFF), 70));
    C->cross(cx, cy, sz * 0.58f, hex(0xFFFFFF));
}

// Ambulance pointing along `deg` (0 = right). `tint` colours the stripe.
void ambulance(float x, float y, float deg, float scale, Col tint, bool lights) {
    Gdiplus::Graphics* g = C->gfx();
    Gdiplus::GraphicsState st = g->Save();
    g->TranslateTransform(x, y);
    g->RotateTransform(deg);
    g->ScaleTransform(scale, scale);
    C->round(-17, -8, 36, 18, 5, withAlpha(hex(0x000000), 90));  // shadow
    C->roundGradient(-18, -10, 36, 20, 5, hex(0xFFFFFF), hex(0xD7DEE8));
    C->round(10, -8, 7, 16, 2.5f, hex(0x1E3A5F));                  // windscreen
    C->rect(-18, -1.5f, 27, 3, tint);                               // stripe
    C->cross(-4, 0, 10, RED2);
    bool on = std::fmod(A->time, 0.5f) < 0.25f;                     // flashing light bar
    if (lights) {
        C->glow(4, -10, 9, withAlpha(on ? RED : BLUE, 200));
        C->round(0, -12, 8, 4, 2, on ? RED : BLUE);
    }
    g->Restore(st);
}

// ------------------------------------------------------------------ map

struct MapView {
    float x, y, w, h, ox, oy, sx, sy;
    Pt P(int v) const { return {ox + A->map.pos[v].x * sx, oy + A->map.pos[v].y * sy}; }
};

MapView makeView(float x, float y, float w, float h, float pad) {
    MapView m{x, y, w, h, 0, 0, w - 2 * pad, h - 2 * pad};
    if (m.sx > m.sy * 1.55f) m.sx = m.sy * 1.55f;
    if (m.sy > m.sx * 1.2f) m.sy = m.sx * 1.2f;
    m.ox = x + (w - m.sx) / 2;
    m.oy = y + (h - m.sy) / 2 + 6;
    return m;
}

bool drawable() { return A->map.city.n <= 400; }
float nodeR() { return A->map.city.n <= 20 ? 7.f : A->map.city.n <= 60 ? 5.5f : 3.5f; }

void mapBackground(const MapView& v) {
    C->round(v.x, v.y, v.w, v.h, 16, hex(0x0D1424));
    C->roundStroke(v.x, v.y, v.w, v.h, 16, 1, BORDER);
    for (float gx = v.x + 32; gx < v.x + v.w; gx += 32) C->line(gx, v.y + 1, gx, v.y + v.h - 1, 1, hex(0x121B2E));
    for (float gy = v.y + 32; gy < v.y + v.h; gy += 32) C->line(v.x + 1, gy, v.x + v.w - 1, gy, 1, hex(0x121B2E));
    // compass
    float cx = v.x + v.w - 30, cy = v.y + v.h - 34;
    C->circle(cx, cy, 15, hex(0x111A2C));
    C->ring(cx, cy, 15, 1, BORDER);
    C->triangle(cx, cy - 11, cx - 4.5f, cy, cx + 4.5f, cy, RED);
    C->triangle(cx, cy + 11, cx - 4.5f, cy, cx + 4.5f, cy, DIM);
    C->text(cx, cy - 32, L"N", 10, 800, MUTED, CENTER);
}

// Roads (each two-way road once) with their travel minutes.
void roads(const MapView& v, bool labels, int alpha = 255) {
    const City& c = A->map.city;
    for (int u = 0; u < c.n; u++)
        for (const Edge& e : c.adj[u]) {
            if (e.to <= u) continue;
            Pt a = v.P(u), b = v.P(e.to);
            C->line(a.x, a.y, b.x, b.y, c.n > 60 ? 4.f : 7.f, withAlpha(hex(0x0A1020), alpha));
            C->line(a.x, a.y, b.x, b.y, c.n > 60 ? 2.f : 4.f, withAlpha(hex(0x2A3856), alpha));
        }
    if (!labels || c.n > 45) return;
    for (int u = 0; u < c.n; u++)
        for (const Edge& e : c.adj[u]) {
            if (e.to <= u) continue;
            Pt a = v.P(u), b = v.P(e.to);
            float mx = (a.x + b.x) / 2, my = (a.y + b.y) / 2;
            std::wstring s = std::to_wstring(e.minutes);
            float w = C->textWidth(s, 9.5f, 700) + 9;
            C->round(mx - w / 2, my - 8, w, 16, 8, withAlpha(hex(0x0B1220), alpha));
            C->roundStroke(mx - w / 2, my - 8, w, 16, 8, 1, withAlpha(hex(0x2A3856), alpha));
            C->textMid(mx, my, s, 9.5f, 700, withAlpha(MUTED, alpha), CENTER);
        }
}

bool isHospital(int v, int* idx = nullptr) {
    for (size_t h = 0; h < A->map.city.hospitals.size(); h++)
        if (A->map.city.hospitals[h].node == v) {
            if (idx) *idx = (int)h;
            return true;
        }
    return false;
}

void junctions(const MapView& v, bool names, const std::vector<char>* settled = nullptr) {
    const City& c = A->map.city;
    float r = nodeR();
    for (int u = 0; u < c.n; u++) {
        Pt p = v.P(u);
        bool s = settled && (*settled)[u];
        if (s) {
            C->glow(p.x, p.y, r * 1.6f, withAlpha(BLUE, 120));
            C->circle(p.x, p.y, r, BLUE);
            C->ring(p.x, p.y, r, 1.5f, hex(0x93C5FD));
        } else {
            C->circle(p.x, p.y, r, hex(0x1B2538));
            C->ring(p.x, p.y, r, 1.5f, u == A->hover ? CYAN : hex(0x4A5A7A));
        }
        if (names && c.n <= 30 && !isHospital(u))
            C->text(p.x + r + (u == c.incident ? 12 : 5), p.y - 6.5f, W(A->map.names[u]), 10.5f, 500,
                    u == A->hover ? TEXT : MUTED);
    }
}

void incidentMarker(Pt p) {
    for (int k = 0; k < 2; k++) {
        float ph = std::fmod(A->time * 0.9f + k * 0.5f, 1.0f);
        C->ring(p.x, p.y, 12 + ph * 26, 2, withAlpha(RED, (int)(200 * (1 - ph))));
    }
    C->glow(p.x, p.y, 16, withAlpha(RED, 140));
    C->circle(p.x, p.y, 12, RED);
    C->ring(p.x, p.y, 12, 2, hex(0xFFE4E6));
    C->textMid(p.x, p.y + 1, L"!", 14, 900, hex(0xFFFFFF), CENTER);
}

// Position along the route after `m` minutes, and the heading in degrees.
Pt alongRoute(const MapView& v, double m, float& deg) {
    const DispatchState& d = A->d;
    deg = 0;
    if (d.route.empty()) return {0, 0};
    if (d.route.size() == 1) return v.P(d.route[0]);
    size_t i = 0;
    while (i + 2 < d.route.size() && d.cum[i + 1] <= m) i++;
    Pt a = v.P(d.route[i]), b = v.P(d.route[i + 1]);
    double seg = (double)(d.cum[i + 1] - d.cum[i]);
    float f = seg <= 0 ? 1.f : (float)clampf((float)((m - d.cum[i]) / seg), 0, 1);
    deg = std::atan2(b.y - a.y, b.x - a.x) * 180 / PI;
    return {a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f};
}

void routeLine(const MapView& v, float upTo /* minutes driven, <0 = whole route bright */) {
    const DispatchState& d = A->d;
    for (size_t i = 0; i + 1 < d.route.size(); i++) {
        Pt a = v.P(d.route[i]), b = v.P(d.route[i + 1]);
        C->line(a.x, a.y, b.x, b.y, 16, withAlpha(CYAN, 28));
        C->line(a.x, a.y, b.x, b.y, 10, withAlpha(CYAN, 55));
        C->line(a.x, a.y, b.x, b.y, 4, withAlpha(CYAN, upTo < 0 ? 255 : 110));
        // moving dashes show the direction of travel
        C->line(a.x, a.y, b.x, b.y, 1.6f, withAlpha(hex(0xFFFFFF), 150), true, -A->time * 6);
    }
    if (upTo >= 0) {  // the part already driven, solid
        float deg;
        for (size_t i = 0; i + 1 < d.route.size(); i++) {
            if (d.cum[i] >= upTo) break;
            Pt a = v.P(d.route[i]);
            Pt b = d.cum[i + 1] <= upTo ? v.P(d.route[i + 1]) : alongRoute(v, upTo, deg);
            C->line(a.x, a.y, b.x, b.y, 5, CYAN);
        }
    }
}

// Hospital icons with a beds badge. labelFn gives the badge text.
void hospitals(const MapView& v, bool showNames, const std::vector<std::wstring>* badges = nullptr,
               const std::vector<Col>* colors = nullptr) {
    const City& c = A->map.city;
    float sz = c.n <= 20 ? 26.f : c.n <= 60 ? 20.f : 14.f;
    for (size_t h = 0; h < c.hospitals.size(); h++) {
        Pt p = v.P(c.hospitals[h].node);
        bool full = c.hospitals[h].freeBeds <= 0 && !badges;
        hospitalIcon(p.x, p.y, sz, colors ? (*colors)[h] : GREEN, full);
        int fb = c.hospitals[h].freeBeds;
        std::wstring b = badges ? (*badges)[h] : (full ? L"FULL" : std::to_wstring(fb) + (fb == 1 ? L" bed" : L" beds"));
        pill(p.x + sz / 2 + 2, p.y - sz / 2 - 2, b, full ? RED2 : hex(0x0F2A22), full ? hex(0xFFFFFF) : GREEN, 9.5f);
        if (showNames && c.n <= 30)
            C->text(p.x, p.y + sz / 2 + 4, W(hospitalName(A->map, (int)h)), 11, 700, TEXT, CENTER);
    }
}

int nodeUnderMouse(const MapView& v) {
    int best = -1;
    float bestD = 16 * 16;
    for (int u = 0; u < A->map.city.n; u++) {
        Pt p = v.P(u);
        float d = (p.x - I->mx) * (p.x - I->mx) + (p.y - I->my) * (p.y - I->my);
        if (d < bestD) bestD = d, best = u;
    }
    return best;
}

void tooltip(float x, float y, const std::vector<std::wstring>& lines) {
    float w = 0;
    for (auto& l : lines) w = std::max(w, C->textWidth(l, 11.5f, 600));
    w += 22;
    float h = 12 + lines.size() * 17.f;
    x += 14, y += 14;
    C->round(x + 2, y + 3, w, h, 9, withAlpha(hex(0x000000), 110));
    C->round(x, y, w, h, 9, hex(0x1A2438));
    C->roundStroke(x, y, w, h, 9, 1, hex(0x3A4A6B));
    for (size_t i = 0; i < lines.size(); i++)
        C->text(x + 11, y + 6 + i * 17.f, lines[i], 11.5f, i == 0 ? 700 : 500, i == 0 ? TEXT : MUTED);
}

void legend(float x, float y) {
    float cx = x;
    auto item = [&](int kind, const std::wstring& s) {
        if (kind == 0) C->circle(cx + 6, y, 5, hex(0x1B2538)), C->ring(cx + 6, y, 5, 1.5f, hex(0x4A5A7A));
        if (kind == 1) hospitalIcon(cx + 6, y, 13, GREEN, false);
        if (kind == 2) hospitalIcon(cx + 6, y, 13, GREEN, true);
        if (kind == 3) C->circle(cx + 6, y, 6, RED);
        if (kind == 4) C->line(cx, y, cx + 14, y, 4, CYAN);
        if (kind == 5) C->circle(cx + 6, y, 5, BLUE);
        C->textMid(cx + 18, y, s, 10.5f, 500, MUTED);
        cx += 28 + C->textWidth(s, 10.5f, 500);
    };
    item(0, L"Junction");
    item(1, L"Hospital");
    item(2, L"Full");
    item(3, L"Emergency");
    item(5, L"Settled");
    item(4, L"Route");
}

void tooBig(float x, float y, float w, float h) {
    C->text(x + w / 2, y + h / 2 - 30, L"This city has " + fmtInt(A->map.city.n) + L" junctions", 18, 700, TEXT,
            CENTER);
    C->text(x + w / 2, y + h / 2, L"Too many to draw. Dispatch still works; results are on the right.", 13, 500,
            MUTED, CENTER);
}

// ------------------------------------------------------------------ header

void header(float W) {
    C->vgradient(0, 0, W, 64, hex(0x0F172A), hex(0x0B1222));
    C->line(0, 64, W, 64, 1, BORDER);
    // logo
    C->glow(36, 32, 18, withAlpha(RED, 120));
    C->circle(36, 32, 18, RED);
    C->cross(36, 32, 17, hex(0xFFFFFF));
    C->text(64, 12, L"Smart Ambulance Dispatch", 19, 800, TEXT);
    C->text(64, 37, L"Emergency routing & hospital allocation  ·  CSEG3053 DAA  ·  Project 01", 11.5f, 500,
            MUTED);

    const wchar_t* tabs[TAB_COUNT] = {L"Live Dispatch", L"Many Patients", L"Algorithm Race", L"How It Works"};
    float tx = std::max(470.f, W / 2 - 250);
    for (int t = 0; t < TAB_COUNT; t++) {
        float w = C->textWidth(tabs[t], 13, 700) + 34;
        bool sel = A->tab == t;
        bool over = hit(tx, 16, w, 34);
        if (over) A->wantHand = true;
        if (over && I->clicked) A->tab = t;
        if (sel) {
            C->round(tx, 16, w, 34, 17, withAlpha(CYAN, 30));
            C->roundStroke(tx, 16, w, 34, 17, 1.3f, withAlpha(CYAN, 200));
        } else if (over)
            C->round(tx, 16, w, 34, 17, withAlpha(TEXT, 16));
        C->textMid(tx + w / 2, 33, tabs[t], 13, 700, sel ? TEXT : over ? TEXT : MUTED, CENTER);
        tx += w + 6;
    }
    // city stats on the right
    const City& c = A->map.city;
    long long roadsN = 0;
    for (auto& a : c.adj) roadsN += a.size();
    std::wstring st = fmtInt(c.n) + L" junctions  ·  " + fmtInt(roadsN / 2) + L" roads  ·  " +
                      std::to_wstring(c.hospitals.size()) + L" hospitals";
    if (tx + 40 < W - C->textWidth(st, 11.5f, 600) - 24) {
        C->text(W - 22, 14, ::W(A->map.title), 12.5f, 700, TEXT, RIGHT);
        C->text(W - 22, 35, st, 11.5f, 500, MUTED, RIGHT);
    }
}

// ================================================================== TAB 1: dispatch

void dispatchMap(float x, float y, float w, float h) {
    DispatchState& d = A->d;
    const City& c = A->map.city;
    mapBackground({x, y, w, h, 0, 0, 0, 0});
    MapView v = makeView(x, y + 40, d.showTable ? w - 300 : w, h - 72, 50);
    if (!drawable()) {
        tooBig(x, y, w, h);
        return;
    }

    // mouse: hover and click to move the emergency
    A->hover = hit(x, y, w, h) ? nodeUnderMouse(v) : -1;
    if (A->hover >= 0) A->wantHand = true;
    bool overlayHit = d.showTable && hit(x + w - 286, y + 56, 270, 400);
    if (A->hover >= 0 && I->clicked && !overlayHit && d.phase != SEARCH && d.phase != DRIVE) setIncident(*A, A->hover);

    roads(v, true);

    // how many junctions are settled so far
    size_t k = 0;
    float frac = 0;
    if (d.phase == SEARCH) {
        float s = d.t / d.stepDur;
        k = std::min(d.order.size(), (size_t)s);
        frac = s - (float)(size_t)s;
    } else if (d.phase != IDLE)
        k = d.order.size();
    std::vector<char> settled(c.n, 0);
    for (size_t i = 0; i < k; i++) settled[d.order[i]] = 1;

    // shortest-path tree grows edge by edge
    if (d.phase != IDLE) {
        int alpha = d.phase == SEARCH || d.phase == CHOOSE ? 255 : 90;
        for (size_t i = 0; i < std::min(k + 1, d.order.size()); i++) {
            int u = d.order[i], p = d.parent[u];
            if (p < 0) continue;
            Pt a = v.P(p), b = v.P(u);
            float f = i < k ? 1.f : frac;
            if (d.phase != SEARCH) f = 1;
            Pt m = {a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f};
            C->line(a.x, a.y, m.x, m.y, 9, withAlpha(BLUE, alpha / 5));
            C->line(a.x, a.y, m.x, m.y, 4, withAlpha(BLUE, alpha * 3 / 4));
        }
    }

    // the route
    float driven = -1;
    if (d.phase == DRIVE) driven = (float)(d.eta * easeOut(d.t / d.driveDur) * 0.999f + 0) ;
    if (d.phase == CHOOSE && d.t > 0.7f && !d.route.empty()) routeLine(v, 0);
    if (d.phase == DRIVE) routeLine(v, driven);
    if (d.phase == ARRIVED) routeLine(v, -1);

    junctions(v, true, &settled);

    // hospitals; during CHOOSE show which ones qualify
    hospitals(v, true);
    if (d.phase == CHOOSE || d.phase == NO_HOSPITAL || d.phase == DRIVE || d.phase == ARRIVED) {
        for (size_t hh = 0; hh < c.hospitals.size(); hh++) {
            Pt p = v.P(c.hospitals[hh].node);
            float rr = c.n <= 20 ? 24.f : 17.f;
            bool reach = d.dist[c.hospitals[hh].node] < INF;
            if ((int)hh == d.chosen) {
                float ph = std::fmod(A->time * 1.4f, 1.0f);
                C->ring(p.x, p.y, rr + ph * 14, 2.5f, withAlpha(GREEN, (int)(255 * (1 - ph))));
                C->ring(p.x, p.y, rr, 3, GREEN);
            } else if (d.phase == CHOOSE) {
                C->ring(p.x, p.y, rr, 2, withAlpha(!reach ? DIM : c.hospitals[hh].freeBeds <= 0 ? RED : AMBER, 200));
            }
        }
    }

    // settled distance labels
    if (d.phase != IDLE && c.n <= 45)
        for (size_t i = 0; i < k; i++) {
            int u = d.order[i];
            if (u == d.source) continue;
            Pt p = v.P(u);
            pill(p.x, p.y - nodeR() - 13, std::to_wstring(d.dist[u]) + L"m", hex(0x1D4ED8), hex(0xFFFFFF), 9,
                 CENTER);
        }

    incidentMarker(v.P(c.incident));

    // ambulance
    if (d.phase == DRIVE || d.phase == ARRIVED) {
        float deg;
        Pt p = d.phase == ARRIVED ? alongRoute(v, (double)d.eta, deg) : alongRoute(v, driven, deg);
        if (deg > 90 || deg < -90) {  // keep the van upright: flip instead of driving upside down
            Gdiplus::Graphics* g = C->gfx();
            Gdiplus::GraphicsState st = g->Save();
            g->TranslateTransform(p.x, p.y);
            g->ScaleTransform(-1, 1);
            ambulance(0, 0, 180 - deg, 1.0f, RED2, d.phase == DRIVE);
            g->Restore(st);
        } else
            ambulance(p.x, p.y, deg, 1.0f, RED2, d.phase == DRIVE);
    }

    // caption at the top of the map
    std::wstring cap;
    Col capCol = CYAN;
    switch (d.phase) {
        case IDLE: cap = L"Click any junction to place the emergency, then press DISPATCH (or Space)"; capCol = MUTED; break;
        case SEARCH:
            cap = L"STEP 1 of 3  ·  " + std::wstring(ALGO_NAME[d.algo]) + L" settles junctions in order of travel time  ·  " +
                  std::to_wstring(k) + L" / " + std::to_wstring(d.order.size());
            capCol = BLUE;
            break;
        case CHOOSE: cap = L"STEP 2 of 3  ·  nearest hospital that is reachable AND has a free bed"; capCol = AMBER; break;
        case DRIVE: {
            int left = (int)std::ceil(d.eta - driven);
            cap = L"STEP 3 of 3  ·  ambulance en route  ·  " + std::to_wstring(std::max(0, left)) + L" min to go";
            break;
        }
        case ARRIVED:
            cap = L"✓  Patient delivered to " + W(hospitalName(A->map, d.chosen)) + L" hospital in " +
                  std::to_wstring(d.eta) + L" min";
            capCol = GREEN;
            break;
        case NO_HOSPITAL: cap = L"No reachable hospital has a free bed  –  NO_HOSPITAL"; capCol = RED; break;
    }
    float cw = C->textWidth(cap, 12.5f, 700) + 30;
    C->round(x + 16, y + 16, cw, 32, 16, withAlpha(capCol, 34));
    C->roundStroke(x + 16, y + 16, cw, 32, 16, 1.2f, withAlpha(capCol, 170));
    C->textMid(x + 31, y + 32, cap, 12.5f, 700, d.phase == IDLE ? TEXT : capCol);

    // distance table toggle + overlay
    if (button(x + w - 150, y + 16, 134, 32, d.showTable ? L"Hide distance table" : L"Distance table", NORMAL, true, 12))
        d.showTable = !d.showTable;
    if (d.showTable) {
        float tx = x + w - 286, ty = y + 56, tw = 270;
        size_t rows = std::min<size_t>(d.order.empty() ? c.n : d.order.size(), 16);
        float th = 44 + rows * 20.f + 8;
        C->round(tx, ty, tw, th, 12, withAlpha(hex(0x0B1220), 240));
        C->roundStroke(tx, ty, tw, th, 12, 1, BORDER);
        C->text(tx + 14, ty + 10, L"JUNCTION", 9.5f, 800, DIM);
        C->text(tx + 170, ty + 10, L"DIST", 9.5f, 800, DIM, RIGHT);
        C->text(tx + 186, ty + 10, L"VIA", 9.5f, 800, DIM);
        for (size_t i = 0; i < rows; i++) {
            float ry = ty + 32 + i * 20.f;
            if (d.order.empty()) {
                C->text(tx + 14, ry, W(A->map.names[i]), 11, 500, MUTED);
                C->text(tx + 170, ry, L"∞", 11, 700, DIM, RIGHT);
                continue;
            }
            int u = d.order[i];
            bool done = i < k;
            bool onRoute = std::find(d.route.begin(), d.route.end(), u) != d.route.end() && d.phase >= DRIVE;
            if (onRoute) C->round(tx + 6, ry - 2, tw - 12, 19, 5, withAlpha(CYAN, 30));
            Col col = done ? TEXT : DIM;
            C->text(tx + 14, ry, W(A->map.names[u]), 11, 600, col);
            C->text(tx + 170, ry, done ? std::to_wstring(d.dist[u]) : L"∞", 11, 700, done ? CYAN : DIM, RIGHT, true);
            C->text(tx + 186, ry, done && d.parent[u] >= 0 ? W(A->map.names[d.parent[u]]) : L"–", 10.5f, 500,
                    MUTED);
        }
    }

    legend(x + 18, y + h - 20);

    // tooltip
    if (A->hover >= 0) {
        int hidx;
        std::vector<std::wstring> lines = {W(A->map.names[A->hover]) + L"   (junction " + std::to_wstring(A->hover) + L")"};
        if (isHospital(A->hover, &hidx))
            lines.push_back(L"Hospital  ·  " + std::to_wstring(c.hospitals[hidx].freeBeds) + L" free beds");
        if (!d.dist.empty() && d.dist[A->hover] < INF)
            lines.push_back(std::to_wstring(d.dist[A->hover]) + L" min from the emergency");
        lines.push_back(d.phase == SEARCH || d.phase == DRIVE ? L"(wait for the ambulance)"
                                                              : L"Click to put the emergency here");
        tooltip(I->mx, I->my, lines);
    }
}

void dispatchPanel(float x, float y, float H) {
    DispatchState& d = A->d;
    City& c = A->map.city;
    float w = PANEL_W - 16;

    // ---- city
    card(x, y, w, 104, L"CITY");
    C->text(x + 16, y + 32, W(A->map.title), 15, 700, TEXT);
    float bw = (w - 32 - 18) / 4;
    const wchar_t* lab[4] = {L"Dehradun", L"Full beds", L"Random", L"Open file…"};
    for (int i = 0; i < 4; i++) {
        bool sel = A->scenario == i;
        if (button(x + 16 + i * (bw + 6), y + 62, bw, 30, lab[i], sel ? SELECTED : NORMAL, true, 11.5f)) {
            if (i == 0) loadScenario(*A, "data/scenarios/dehradun_city.txt", 0);
            if (i == 1) loadScenario(*A, "data/scenarios/capacity_shock.txt", 1);
            if (i == 2) newRandomCity(*A);
            if (i == 3) {
                std::string p;
                if (openFileDialog(p)) loadScenario(*A, p, 3);
            }
        }
    }
    y += 116;

    // ---- algorithm
    card(x, y, w, 140, L"SHORTEST-PATH ALGORITHM");
    float aw = (w - 32 - 8) / 2;
    for (int k = 0; k < ALGO_COUNT; k++) {
        float ax = x + 16 + (k % 2) * (aw + 8), ay = y + 34 + (k / 2) * 52;
        bool sel = d.algo == k;
        bool over = hit(ax, ay, aw, 46);
        if (over) A->wantHand = true;
        if (over && I->clicked && d.phase != SEARCH && d.phase != DRIVE) d.algo = k;
        C->round(ax, ay, aw, 46, 9, sel ? withAlpha(ALGO_COL[k], 34) : over ? hex(0x1E2940) : PANEL2);
        C->roundStroke(ax, ay, aw, 46, 9, sel ? 1.6f : 1, sel ? ALGO_COL[k] : BORDER);
        C->circle(ax + 14, ay + 15, 4, ALGO_COL[k]);
        C->text(ax + 24, ay + 7, ALGO_NAME[k], 12.5f, 700, TEXT);
        C->text(ax + 24, ay + 25, ALGO_BIG_O[k], 11, 600, sel ? ALGO_COL[k] : MUTED, LEFT, true);
    }
    y += 152;

    // ---- dispatch button
    bool busy = d.phase == SEARCH || d.phase == CHOOSE || d.phase == DRIVE;
    if (button(x, y, w, 50, busy ? L"DISPATCHING…  (Space to skip)" : L"DISPATCH AMBULANCE", PRIMARY,
               !busy && drawable(), 14))
        startDispatch(*A);
    if (!drawable() && button(x, y, w, 50, L"DISPATCH (no animation)", PRIMARY, true, 14)) {
        startDispatch(*A);
        skipPhase(*A);
    }
    y += 62;

    // ---- result
    float rh = 168;
    card(x, y, w, rh, L"RESULT");
    if (d.phase == IDLE) {
        C->paragraph(x + 16, y + 36, w - 32,
                     L"Emergency at " + W(A->map.names[c.incident]) +
                         L".\nPick an algorithm and press Dispatch. The program finds the fastest route to the "
                         L"nearest hospital that still has a free bed.\n\nClick a junction on the map to move the "
                         L"emergency. Use + / – below to fill or free beds.",
                     12, 500, MUTED);
    } else if (d.phase == SEARCH) {
        float p = d.order.empty() ? 1 : clampf(d.t / (d.stepDur * d.order.size()), 0, 1);
        C->text(x + 16, y + 38, L"Finding shortest travel times…", 14, 700, TEXT);
        C->round(x + 16, y + 68, w - 32, 8, 4, hex(0x1E293B));
        C->hgradient(x + 16, y + 68, (w - 32) * p, 8, BLUE, CYAN);
        C->paragraph(x + 16, y + 88, w - 32,
                     d.algo <= 1 ? L"Greedy choice: the closest unsettled junction is final, because every road "
                                   L"time is ≥ 0. Its roads are then relaxed."
                                 : L"Dynamic programming: distances improve pass by pass until nothing changes. "
                                   L"The blue tree is the final shortest-path tree.",
                     11.5f, 500, MUTED);
    } else if (d.chosen < 0) {
        C->text(x + 16, y + 38, L"NO_HOSPITAL", 22, 800, RED);
        C->paragraph(x + 16, y + 74, w - 32,
                     L"No hospital is both reachable and has a free bed. Free a bed with + below, or move the "
                     L"emergency.",
                     12, 500, MUTED);
    } else {
        C->text(x + 16, y + 34, W(hospitalName(A->map, d.chosen)) + L" Hospital", 17, 800, GREEN);
        C->text(x + 16, y + 58,
                L"junction " + std::to_wstring(c.hospitals[d.chosen].node) + L"  ·  " +
                    std::to_wstring(c.hospitals[d.chosen].freeBeds) +
                    (c.hospitals[d.chosen].freeBeds == 1 ? L" bed free now" : L" beds free now"),
                11, 500, MUTED);
        C->text(x + w - 60, y + 26, std::to_wstring(d.eta), 36, 800, TEXT, RIGHT);
        C->text(x + w - 56, y + 46, L"min", 13, 700, MUTED);
        C->paragraph(x + 16, y + 82, w - 32, routeText(*A), 11.5f, 600, CYAN, 1.35f);
        // three small stats
        float sy = y + rh - 38, sw = (w - 32) / 3;
        std::wstring vals[3] = {fmtInt(d.ops), fmtMs(d.micros / 1000.0), std::to_wstring(d.route.size() - 1)};
        const wchar_t* names[3] = {L"basic operations", L"run time", L"roads on route"};
        for (int i = 0; i < 3; i++) {
            C->text(x + 16 + i * sw, sy, vals[i], 13.5f, 800, TEXT, LEFT, true);
            C->text(x + 16 + i * sw, sy + 18, names[i], 10, 500, DIM);
        }
    }
    y += rh + 12;

    // ---- hospitals
    size_t rows = std::min<size_t>(c.hospitals.size(), 6);
    float hh = 40 + rows * 31.f + 40;
    if (y + hh > H - 8) rows = std::max<size_t>(1, (size_t)((H - 8 - y - 80) / 31)), hh = 40 + rows * 31.f + 40;
    card(x, y, w, hh, L"HOSPITALS  ·  FREE BEDS");
    C->text(x + w - 16, y + 13, L"ETA", 10.5f, 700, DIM, RIGHT);
    for (size_t i = 0; i < rows; i++) {
        float ry = y + 36 + i * 31.f;
        Hospital& hs = c.hospitals[i];
        bool chosen = (int)i == d.chosen && d.phase >= CHOOSE;
        if (chosen) C->round(x + 8, ry - 3, w - 16, 29, 7, withAlpha(GREEN, 28));
        hospitalIcon(x + 26, ry + 11, 17, GREEN, hs.freeBeds <= 0);
        C->textMid(x + 42, ry + 11, W(hospitalName(A->map, (int)i)), 12, 600, hs.freeBeds <= 0 ? MUTED : TEXT);
        // bed pips
        float px = x + 178;
        for (int b = 0; b < std::min(hs.freeBeds, 6); b++) C->round(px + b * 9, ry + 5, 6, 12, 2, GREEN);
        if (hs.freeBeds <= 0) pill(px, ry + 11, L"FULL", RED2, hex(0xFFFFFF), 9);
        if (hs.freeBeds > 6) C->textMid(px + 56, ry + 11, L"+" + std::to_wstring(hs.freeBeds - 6), 10, 700, GREEN);
        bool editable = d.phase != SEARCH && d.phase != CHOOSE && d.phase != DRIVE;
        if (button(x + 246, ry, 22, 22, L"–", NORMAL, editable && hs.freeBeds > 0, 13)) {
            hs.freeBeds--;
            resetDispatch(*A);
        }
        if (button(x + 272, ry, 22, 22, L"+", NORMAL, editable, 13)) {
            hs.freeBeds++;
            resetDispatch(*A);
        }
        std::wstring eta = L"–";
        if (!d.dist.empty() && d.phase != SEARCH) eta = d.dist[hs.node] >= INF ? L"∞" : std::to_wstring(d.dist[hs.node]) + L"m";
        C->textMid(x + w - 16, ry + 11, eta, 11.5f, 700, chosen ? GREEN : MUTED, RIGHT, true);
    }
    float fy = y + hh - 34;
    if (button(x + 16, fy, 104, 26, L"Reset beds", NORMAL, true, 11.5f)) {
        for (size_t i = 0; i < c.hospitals.size(); i++) c.hospitals[i].freeBeds = A->originalBeds[i];
        resetDispatch(*A);
    }
    checkbox(x + 134, fy + 5, L"Arriving patient takes a bed", d.reserveBed);
}

// ================================================================== TAB 2: many patients

// Where patient i is drawn: patients on the same junction sit in a small circle.
Pt patientPos(const MapView& v, int i) {
    const std::vector<int>& inc = A->a.incidents;
    int same = 0, idx = 0;
    for (int j = 0; j < (int)inc.size(); j++)
        if (inc[j] == inc[i]) {
            if (j < i) idx++;
            same++;
        }
    Pt p = v.P(inc[i]);
    if (same == 1) return {p.x - 13, p.y - 13};
    float ang = -PI / 2 + 2 * PI * idx / same;
    return {p.x + std::cos(ang) * 17, p.y + std::sin(ang) * 17};
}

void allocMap(float x, float y, float w, float h, const AllocationResult* res, const std::wstring& title, Col tc,
              bool interactive) {
    MapView v = makeView(x, y + 30, w, h - 40, 46);
    mapBackground({x, y, w, h, 0, 0, 0, 0});
    C->text(x + 18, y + 16, title, 14, 800, tc);
    if (!drawable()) {
        tooBig(x, y, w, h);
        return;
    }
    const City& c = A->map.city;
    if (interactive && hit(x, y + 40, w, h - 40)) {
        int u = nodeUnderMouse(v);
        A->hover = u;
        if (u >= 0) A->wantHand = true;
        if (u >= 0 && I->clicked && A->a.incidents.size() < 24) {
            A->a.incidents.push_back(u);
            runAllocation(*A);
        }
        if (I->rclicked && !A->a.incidents.empty()) {
            A->a.incidents.pop_back();
            runAllocation(*A);
        }
    }
    roads(v, false, 200);
    junctions(v, w > 700);

    // badges "used / beds" for this plan
    std::vector<int> used(c.hospitals.size(), 0);
    if (res && A->a.has)
        for (const Assignment& as : res->rows)
            if (as.hospital >= 0) used[as.hospital]++;
    std::vector<std::wstring> badges;
    std::vector<Col> cols;
    for (size_t hh = 0; hh < c.hospitals.size(); hh++) {
        badges.push_back(std::to_wstring(used[hh]) + L" / " + std::to_wstring(A->originalBeds[hh]) + L" beds");
        cols.push_back(HOSP_COL[hh % 8]);
    }

    // assignment curves appear one patient at a time
    if (res && A->a.has) {
        for (size_t i = 0; i < res->rows.size(); i++) {
            float appear = clampf((A->a.t - 0.15f * i) / 0.35f, 0, 1);
            if (appear <= 0 || res->rows[i].hospital < 0) continue;
            Pt a = patientPos(v, (int)i), b = v.P(c.hospitals[res->rows[i].hospital].node);
            float dx = b.x - a.x, dy = b.y - a.y;
            float cx = (a.x + b.x) / 2 - dy * 0.18f, cy = (a.y + b.y) / 2 + dx * 0.18f;
            Col col = HOSP_COL[res->rows[i].hospital % 8];
            float bx = a.x + (b.x - a.x) * appear, by = a.y + (b.y - a.y) * appear;
            float ccx = a.x + (cx - a.x) * appear, ccy = a.y + (cy - a.y) * appear;
            C->bezier(a.x, a.y, ccx, ccy, ccx, ccy, bx, by, 7, withAlpha(col, 45));
            C->bezier(a.x, a.y, ccx, ccy, ccx, ccy, bx, by, 2.6f, withAlpha(col, 230));
        }
    }
    hospitals(v, w > 700 || c.n <= 20, &badges, &cols);

    // patients
    for (size_t i = 0; i < A->a.incidents.size(); i++) {
        Pt p = patientPos(v, (int)i);
        bool served = true;
        if (res && A->a.has) served = res->rows[i].hospital >= 0;
        bool shown = !res || A->a.t > 0.15f * i;
        Col col = (!served && shown) ? hex(0x475569) : RED;
        if (served) C->glow(p.x, p.y, 11, withAlpha(RED, 90));
        C->circle(p.x, p.y, 10, col);
        C->ring(p.x, p.y, 10, 1.6f, served ? hex(0xFFE4E6) : RED);
        C->textMid(p.x, p.y + 0.5f, std::to_wstring(i + 1), 10, 800, hex(0xFFFFFF), CENTER);
        if (!served && shown) {
            C->line(p.x + 8, p.y - 14, p.x + 16, p.y - 6, 2.4f, RED);
            C->line(p.x + 16, p.y - 14, p.x + 8, p.y - 6, 2.4f, RED);
        }
    }
    if (res && A->a.has) {
        std::wstring s = std::to_wstring(res->served) + L" of " + std::to_wstring(res->rows.size()) + L" served";
        pill(x + w - 16, y + 24, s, withAlpha(tc, 40), tc, 12, RIGHT);
    }
}

void allocTab(float W, float H) {
    AllocState& a = A->a;
    float mx = 16, my = 80, mw = W - PANEL_W - 32, mh = H - 96;

    // view switch
    const wchar_t* views[3] = {L"Greedy", L"Matching", L"Side by side"};
    for (int i = 0; i < 3; i++)
        if (button(mx + mw - 3 * 112 + i * 112, my, 106, 30, views[i], a.view == i ? SELECTED : NORMAL, true, 12))
            a.view = i, a.t = 0;
    C->text(mx + 2, my + 7, L"Click the map to add a patient  ·  right-click removes the last one", 12, 500, MUTED);
    my += 42, mh -= 42;
    A->hover = -1;
    if (a.view == 2) {
        float hw = (mw - 12) / 2;
        allocMap(mx, my, hw, mh, &a.greedy, L"Greedy  ·  first come, first served", AMBER, true);
        allocMap(mx + hw + 12, my, hw, mh, &a.matching, L"Maximum matching  ·  augmenting paths", GREEN, true);
    } else if (a.view == 0)
        allocMap(mx, my, mw, mh, &a.greedy, L"Greedy  ·  first come, first served", AMBER, true);
    else
        allocMap(mx, my, mw, mh, &a.matching, L"Maximum matching  ·  augmenting paths", GREEN, true);

    // ---------- panel
    float x = W - PANEL_W, y = 80, w = PANEL_W - 16;
    card(x, y, w, 106, L"PATIENTS");
    C->text(x + w - 16, y + 11, std::to_wstring(a.incidents.size()) + L" waiting", 13, 800, RED, RIGHT);
    float bw = (w - 32 - 18) / 4;
    const wchar_t* lab[4] = {L"Rush hour", L"Random 6", L"Random 12", L"Clear"};
    for (int i = 0; i < 4; i++)
        if (button(x + 16 + i * (bw + 6), y + 38, bw, 30, lab[i], NORMAL, true, 11.5f)) {
            if (i == 0) loadRushHour(*A);
            if (i == 1) randomPatients(*A, 6);
            if (i == 2) randomPatients(*A, 12);
            if (i == 3) a.incidents.clear(), a.has = false;
        }
    C->text(x + 16, y + 80, A->map.city.n == 15 ? L"Rush hour = data/scenarios/incidents_rush_hour.txt"
                                                : L"Patients are placed on random junctions",
            10.5f, 500, DIM);
    y += 118;

    card(x, y, w, 88, L"GOLDEN-HOUR LIMIT");
    C->text(x + w - 16, y + 8, std::to_wstring(a.limit) + L" min", 18, 800, TEXT, RIGHT);
    int lim = (int)a.limit;
    if (slider(1, x + 24, y + 58, w - 48, lim, 5, 45, 1)) {
        a.limit = lim;
        runAllocation(*A);
    }
    y += 100;

    float rh = 232;
    card(x, y, w, rh, L"GREEDY  vs  MAXIMUM MATCHING");
    if (a.has) {
        float cw = (w - 32 - 12) / 2;
        const AllocationResult* rs[2] = {&a.greedy, &a.matching};
        const wchar_t* nm[2] = {L"Greedy", L"Matching"};
        Col cc[2] = {AMBER, GREEN};
        double us[2] = {a.greedyUs, a.matchUs};
        for (int i = 0; i < 2; i++) {
            float cx = x + 16 + i * (cw + 12), cy = y + 36;
            C->round(cx, cy, cw, 112, 10, withAlpha(cc[i], 22));
            C->roundStroke(cx, cy, cw, 112, 10, 1, withAlpha(cc[i], 120));
            C->text(cx + 12, cy + 9, nm[i], 12, 800, cc[i]);
            C->text(cx + 12, cy + 28, std::to_wstring(rs[i]->served), 34, 800, TEXT);
            float nw = C->textWidth(std::to_wstring(rs[i]->served), 34, 800);
            C->text(cx + 16 + nw, cy + 48, L"/ " + std::to_wstring(rs[i]->rows.size()) + L" served", 12, 600, MUTED);
            C->text(cx + 12, cy + 76, L"total ETA " + std::to_wstring(rs[i]->totalEta) + L" min", 11, 600, MUTED);
            C->text(cx + 12, cy + 92, fmtMs(us[i] / 1000.0), 11, 600, DIM, LEFT, true);
        }
        int diff = a.matching.served - a.greedy.served;
        std::wstring msg = diff > 0 ? L"Matching serves " + std::to_wstring(diff) + (diff == 1 ? L" more patient" : L" more patients") +
                                          L" with the same beds"
                                    : L"Same count here – matching is never worse than greedy";
        C->round(x + 16, y + 158, w - 32, 30, 8, diff > 0 ? withAlpha(GREEN, 30) : PANEL2);
        C->textMid(x + 28, y + 173, (diff > 0 ? L"✓  " : L"") + msg, 11.5f, 700, diff > 0 ? GREEN : MUTED);
        C->text(x + 16, y + 200, L"ETA table: " + std::to_wstring(a.incidents.size()) + L" × heap Dijkstra in " +
                                     fmtMs(a.etaUs / 1000.0),
                10.5f, 500, DIM);
    } else
        C->text(x + 16, y + 40, L"Add patients to compare the two plans.", 12, 500, MUTED);
    y += rh + 12;

    // patient table
    float th = H - 16 - y;
    card(x, y, w, th, L"WHO GOES WHERE");
    C->text(x + 136, y + 13, L"GREEDY", 10, 800, AMBER);
    C->text(x + 254, y + 13, L"MATCHING", 10, 800, GREEN);
    int maxRows = (int)((th - 44) / 19);
    for (int i = 0; a.has && i < (int)a.incidents.size() && i < maxRows; i++) {
        float ry = y + 36 + i * 19.f;
        C->text(x + 16, ry, L"P" + std::to_wstring(i + 1), 11, 800, RED);
        std::wstring nmj = ::W(A->map.names[a.incidents[i]]);
        if (nmj.size() > 11) nmj = nmj.substr(0, 10) + L"…";
        C->text(x + 44, ry, nmj, 11, 500, MUTED);
        const Assignment* as[2] = {&a.greedy.rows[i], &a.matching.rows[i]};
        for (int k = 0; k < 2; k++) {
            float cx = x + (k == 0 ? 136 : 254);
            if (as[k]->hospital < 0) {
                C->text(cx, ry, L"not served", 11, 700, RED);
                continue;
            }
            std::wstring hn = ::W(hospitalName(A->map, as[k]->hospital));
            if (hn.size() > 12) hn = hn.substr(0, 11) + L"…";
            C->circle(cx + 4, ry + 7, 3.5f, HOSP_COL[as[k]->hospital % 8]);
            C->text(cx + 12, ry, hn + L" " + std::to_wstring(as[k]->eta) + L"m", 11, 600, TEXT);
        }
    }
    if ((int)a.incidents.size() > maxRows)
        C->text(x + 16, y + th - 20, L"+ " + std::to_wstring(a.incidents.size() - maxRows) + L" more", 10.5f, 600, DIM);
}

// ================================================================== TAB 3: race

void raceTab(float W, float H) {
    RaceState& r = A->r;
    float mx = 16, my = 80, mw = W - PANEL_W - 32;
    float trackH = 330;

    // ---------- race track
    card(mx, my, mw, trackH, L"FOUR ALGORITHMS, ONE RANDOM CITY  ·  WHO FINISHES FIRST?");
    if (r.has) {
        std::wstring info = fmtInt(r.runV) + L" junctions  ·  " + fmtInt(r.E) + L" roads  ·  same source";
        C->text(mx + mw - 16, my + 12, info, 11.5f, 600, MUTED, RIGHT);
    }
    double maxMs = 0, minMs = 1e18;
    for (int k = 0; k < ALGO_COUNT; k++)
        if (!r.lane[k].skipped && r.has) maxMs = std::max(maxMs, r.lane[k].ms), minMs = std::min(minMs, r.lane[k].ms);
    // finishing order
    int rank[ALGO_COUNT] = {0, 0, 0, 0};
    for (int k = 0; k < ALGO_COUNT; k++)
        for (int j = 0; j < ALGO_COUNT; j++)
            if (!r.lane[j].skipped && !r.lane[k].skipped && r.lane[j].ms < r.lane[k].ms) rank[k]++;
    float x0 = mx + 196, x1 = mx + mw - 210;
    for (int k = 0; k < ALGO_COUNT; k++) {
        float ly = my + 50 + k * 64.f;
        C->round(mx + 12, ly, mw - 24, 56, 10, hex(0x0D1424));
        C->circle(mx + 30, ly + 20, 5, ALGO_COL[k]);
        C->text(mx + 42, ly + 10, ALGO_NAME[k], 13, 800, TEXT);
        C->text(mx + 42, ly + 30, ALGO_BIG_O[k], 11, 600, ALGO_COL[k], LEFT, true);
        // track
        C->line(x0, ly + 28, x1, ly + 28, 1.5f, hex(0x2A3856), true, 0);
        for (int f = 0; f < 6; f++)  // chequered finish line
            C->rect(x1 + (f % 2) * 6, ly + 10 + f * 6, 6, 6, f % 2 ? hex(0xE6EDF7) : hex(0x1E293B)),
                C->rect(x1 + ((f + 1) % 2) * 6, ly + 10 + f * 6, 6, 6, f % 2 ? hex(0x1E293B) : hex(0xE6EDF7));
        float p = 0;
        bool finished = false;
        if (r.has && !r.lane[k].skipped) {
            float share = (float)std::max(0.035, r.lane[k].ms / maxMs);
            p = clampf(r.t / (3.2f * share), 0, 1);
            finished = p >= 1;
            p = easeOut(p);
        }
        if (r.running) p = 0.02f + 0.01f * std::sin(A->time * 8 + k);
        float ax = x0 + (x1 - x0 - 8) * p;
        if (!(r.has && r.lane[k].skipped)) {
            C->line(x0, ly + 28, ax, ly + 28, 4, withAlpha(ALGO_COL[k], 160));
            ambulance(ax, ly + 28, 0, 0.9f, ALGO_COL[k], !finished && (r.running || (r.has && p < 1)));
        }
        float rx = x1 + 22;
        if (r.has && r.lane[k].skipped) {
            double steps = (double)r.runV * r.runV * r.runV;
            wchar_t b[96];
            swprintf(b, 96, L"skipped: V³ = %.1f billion steps would take a long time", steps / 1e9);
            float tw = C->textWidth(b, 12, 600) + 20;
            C->round(x0, ly + 16, tw, 24, 8, hex(0x0D1424));
            C->roundStroke(x0, ly + 16, tw, 24, 8, 1, BORDER);
            C->textMid(x0 + 10, ly + 28, b, 12, 600, MUTED);
        } else if (finished) {
            const wchar_t* medal[4] = {L"1st", L"2nd", L"3rd", L"4th"};
            Col mc = rank[k] == 0 ? AMBER : rank[k] == 1 ? hex(0xCBD5E1) : rank[k] == 2 ? hex(0xD97706) : DIM;
            pill(rx, ly + 16, medal[rank[k]], withAlpha(mc, 50), mc, 10.5f);
            C->text(rx + 40, ly + 7, fmtMs(r.lane[k].ms), 14, 800, TEXT, LEFT, true);
            C->text(rx, ly + 32, fmtInt(r.lane[k].ops) + L" ops", 10.5f, 600, MUTED, LEFT, true);
        }
    }
    float by = my + trackH - 40;
    if (r.running) {
        spinner(mx + 28, by + 14, 8, CYAN);
        C->textMid(mx + 46, by + 14, L"Running all four algorithms on the same city…", 12.5f, 600, MUTED);
    } else if (r.has) {
        C->round(mx + 12, by, mw - 24, 28, 8, withAlpha(r.agree ? GREEN : RED, 28));
        std::wstring s = r.agree ? L"✓  All algorithms returned exactly the same distance for all " + fmtInt(r.runV) +
                                       L" junctions"
                                 : L"✗  The algorithms disagree!";
        if (r.agree && !r.lane[0].skipped && r.lane[1].ms > 0) {
            wchar_t b[64];
            swprintf(b, 64, L"   ·   heap is %.0f× faster than array", r.lane[0].ms / r.lane[1].ms);
            s += b;
        }
        C->textMid(mx + 26, by + 14, s, 12, 700, r.agree ? GREEN : RED);
    } else if (!r.has)
        C->textMid(mx + 26, by + 14, L"Pick a size on the right and press Start race.", 12.5f, 600, MUTED);

    // ---------- scaling chart
    float cy = my + trackH + 12, ch = H - 16 - cy;
    card(mx, cy, mw, ch, L"HOW RUN TIME GROWS WITH CITY SIZE  (log scale)");
    std::vector<int> sizes;
    std::vector<std::array<double, ALGO_COUNT>> ms;
    {
        std::lock_guard<std::mutex> lock(r.mu);
        sizes = r.sizes;
        ms = r.scaleMs;
    }
    float gx = mx + 70, gy = cy + 44, gw = mw - 70 - 210, gh = ch - 44 - 46;
    int total = std::max(6, r.scaleTotal);
    double lo = 1e18, hi = 0;
    for (auto& row : ms)
        for (double v : row)
            if (v > 0) lo = std::min(lo, v), hi = std::max(hi, v);
    if (ms.empty()) lo = 0.01, hi = 1000;
    double dlo = std::floor(std::log10(lo)), dhi = std::ceil(std::log10(hi));
    if (dhi <= dlo) dhi = dlo + 1;
    auto Y = [&](double v) { return gy + gh - (float)((std::log10(v) - dlo) / (dhi - dlo)) * gh; };
    auto X = [&](int i) { return gx + gw * i / (float)(total - 1); };
    for (double dd = dlo; dd <= dhi + 1e-9; dd += 1) {
        float yy = Y(std::pow(10.0, dd));
        C->line(gx, yy, gx + gw, yy, 1, hex(0x1C2740));
        static const wchar_t* dec[] = {L"1 µs", L"10 µs", L"100 µs", L"1 ms", L"10 ms", L"100 ms", L"1 s", L"10 s", L"100 s"};
        int di = (int)dd + 3;
        C->text(gx - 10, yy - 7, di >= 0 && di < 9 ? dec[di] : fmtMs(std::pow(10.0, dd)), 10, 600, DIM, RIGHT, true);
    }
    const int defaultSizes[6] = {100, 200, 400, 800, 1600, 3200};
    for (int i = 0; i < total; i++) {
        C->line(X(i), gy, X(i), gy + gh, 1, hex(0x151F33));
        int s = i < (int)sizes.size() ? sizes[i] : (i < 6 ? defaultSizes[i] : 0);
        C->text(X(i), gy + gh + 8, fmtInt(s), 10.5f, 600, MUTED, CENTER, true);
    }
    C->text(gx + gw / 2, gy + gh + 26, L"junctions V  (roads E = " + std::wstring(r.dense ? L"V(V–1)/8)" : L"4V)"),
            10.5f, 600, DIM, CENTER);
    for (int k = 0; k < ALGO_COUNT; k++) {
        Pt prev{-1, -1};
        for (size_t i = 0; i < ms.size(); i++) {
            if (ms[i][k] <= 0) {
                prev = {-1, -1};
                continue;
            }
            Pt p{X((int)i), Y(ms[i][k])};
            if (prev.x >= 0) {
                C->line(prev.x, prev.y, p.x, p.y, 8, withAlpha(ALGO_COL[k], 40));
                C->line(prev.x, prev.y, p.x, p.y, 3, ALGO_COL[k]);
            }
            C->circle(p.x, p.y, 4.5f, ALGO_COL[k]);
            C->circle(p.x, p.y, 2, hex(0x0D1424));
            prev = p;
        }
    }
    // legend with the measured growth exponent between the last two sizes
    float lx = gx + gw + 26, ly = gy + 4;
    C->text(lx, ly, L"measured growth", 10, 800, DIM);
    for (int k = 0; k < ALGO_COUNT; k++) {
        float yy = ly + 24 + k * 40.f;
        C->line(lx, yy + 8, lx + 18, yy + 8, 3, ALGO_COL[k]);
        C->text(lx + 26, yy, ALGO_NAME[k], 11.5f, 700, TEXT);
        int a = -1, b = -1;
        for (int i = (int)ms.size() - 1; i >= 0; i--)
            if (ms[i][k] > 0) {
                if (b < 0) b = i;
                else if (a < 0) a = i;
            }
        if (a >= 0 && b >= 0 && ms[a][k] > 0.002) {
            double e = std::log(ms[b][k] / ms[a][k]) / std::log((double)sizes[b] / sizes[a]);
            wchar_t s[64];
            swprintf(s, 64, L"grows like V^%.1f", e);
            C->text(lx + 26, yy + 17, s, 10, 600, MUTED);
        } else
            C->text(lx + 26, yy + 17, ALGO_BIG_O[k], 10, 600, MUTED, LEFT, true);
    }
    if (r.scaling) {
        spinner(gx + 14, gy + 10, 7, CYAN);
        C->textMid(gx + 30, gy + 10,
                   L"Measuring size " + std::to_wstring(r.scaleDone + 1) + L" of " + std::to_wstring(r.scaleTotal) + L"…",
                   11.5f, 600, MUTED);
    } else if (ms.empty())
        C->textMid(gx + gw / 2, gy + gh / 2, L"Press “Run scaling test” to measure 6 city sizes", 13, 600, DIM,
                   CENTER);

    // ---------- panel
    float x = W - PANEL_W, y = 80, w = PANEL_W - 16;
    card(x, y, w, 222, L"RACE SETUP");
    C->text(x + w - 16, y + 9, fmtInt(r.V) + L" junctions", 15, 800, TEXT, RIGHT);
    slider(2, x + 24, y + 52, w - 48, r.V, 100, 3000, 100);
    C->text(x + 16, y + 70, L"Roads", 11, 700, MUTED);
    if (button(x + 16, y + 88, (w - 40) / 2, 30, L"Sparse  (E = 4V)", r.dense ? NORMAL : SELECTED, !r.running && !r.scaling, 11.5f))
        r.dense = 0;
    if (button(x + 24 + (w - 40) / 2, y + 88, (w - 40) / 2, 30, L"Dense  (E = V²/8)", r.dense ? SELECTED : NORMAL,
               !r.running && !r.scaling, 11.5f))
        r.dense = 1;
    bool busy = r.running || r.scaling;
    if (button(x + 16, y + 130, w - 32, 40, r.running ? L"RACING…" : L"START RACE", PRIMARY, !busy, 13.5f))
        startRace(*A);
    if (button(x + 16, y + 178, w - 32, 32, r.scaling ? L"Measuring…" : L"Run scaling test (6 sizes)", NORMAL, !busy, 12))
        startScaling(*A);
    y += 234;

    card(x, y, w, 196, L"COMPLEXITY");
    const wchar_t* rowsN[6] = {L"Dijkstra (array)", L"Dijkstra (heap)", L"Bellman-Ford", L"Floyd-Warshall",
                               L"Greedy allocation", L"Max matching"};
    const wchar_t* rowsT[6] = {L"O(V²)", L"O((V+E)logV)", L"O(V·E)", L"Θ(V³)", L"O(I·H)", L"O(I²·H)"};
    const wchar_t* rowsS[6] = {L"O(V)", L"O(V+E)", L"O(V)", L"Θ(V²)", L"O(H)", L"O(I·H)"};
    C->text(x + 16, y + 34, L"ALGORITHM", 9.5f, 800, DIM);
    C->text(x + 196, y + 34, L"TIME", 9.5f, 800, DIM);
    C->text(x + 300, y + 34, L"SPACE", 9.5f, 800, DIM);
    for (int i = 0; i < 6; i++) {
        float ry = y + 54 + i * 22.f;
        Col dot = i < 4 ? ALGO_COL[i] : i == 4 ? AMBER : GREEN;
        C->circle(x + 20, ry + 7, 3.5f, dot);
        C->text(x + 30, ry, rowsN[i], 11.5f, 600, TEXT);
        C->text(x + 196, ry, rowsT[i], 11, 600, CYAN, LEFT, true);
        C->text(x + 300, ry, rowsS[i], 11, 600, MUTED, LEFT, true);
    }
    y += 208;

    card(x, y, w, H - 16 - y, L"WHAT TO SAY IN THE VIVA");
    C->paragraph(x + 16, y + 36, w - 32,
                 L"• All four give identical distances; only the work differs.\n"
                 L"• On sparse roads E ≈ 4V, so heap Dijkstra is near-linear while the array version is "
                 L"quadratic.\n"
                 L"• Bellman-Ford handles negative roads (we reject them) and is the DP view of shortest paths.\n"
                 L"• Floyd-Warshall answers every pair at once; it only pays off when many queries share one map.",
                 11.5f, 500, MUTED, 1.42f);
}

// ================================================================== TAB 4: how it works

void howTab(float W, float H) {
    float x = 16, w = W - 32, y = 84;
    C->text(x + 8, y, L"From a city file to an ambulance at the door", 24, 800, TEXT);
    C->text(x + 8, y + 36,
            L"Every number in this window comes from the same C++ code as the console program (src/core), unchanged.",
            13, 500, MUTED);
    y += 76;

    struct Step {
        const wchar_t *t, *a, *b;
        Col c;
    };
    Step steps[5] = {
        {L"1  Load & validate", L"graph.cpp  ·  loadCity()", L"Reads junctions, roads, beds. Rejects negative times, bad ids, missing numbers.", BLUE},
        {L"2  Shortest times", L"core.cpp / dp.cpp", L"Dijkstra (array or min-heap), Bellman-Ford or Floyd-Warshall from the emergency.", CYAN},
        {L"3  Choose hospital", L"core.cpp  ·  chooseHospital()", L"Reachable + free bed + smallest ETA. Ties: more beds, then smaller id.", GREEN},
        {L"4  Rebuild route", L"dispatch.cpp  ·  buildRoute()", L"Follows parent[] back from the hospital to the emergency.", AMBER},
        {L"5  Many patients", L"allocation.cpp", L"Greedy vs maximum bipartite matching within the golden-hour limit.", PINK},
    };
    float sw = (w - 4 * 22) / 5, sh = 150;
    for (int i = 0; i < 5; i++) {
        float sx = x + i * (sw + 22);
        C->round(sx, y, sw, sh, 14, PANEL);
        C->roundStroke(sx, y, sw, sh, 14, 1.2f, withAlpha(steps[i].c, 150));
        C->rect(sx + 16, y + 16, 28, 4, steps[i].c);
        C->text(sx + 16, y + 30, steps[i].t, 14.5f, 800, TEXT);
        C->text(sx + 16, y + 54, steps[i].a, 11, 600, steps[i].c, LEFT, true);
        C->paragraph(sx + 16, y + 78, sw - 30, steps[i].b, 11.5f, 500, MUTED);
        if (i < 4) {
            float axp = sx + sw + 4, ayp = y + sh / 2;
            C->line(axp, ayp, axp + 12, ayp, 2.5f, DIM);
            C->triangle(axp + 16, ayp, axp + 9, ayp - 5, axp + 9, ayp + 5, DIM);
        }
    }
    y += sh + 22;

    // stats
    struct Stat {
        const wchar_t *v, *l;
        Col c;
    };
    Stat stats[5] = {{L"96 / 96", L"automated tests pass", GREEN},
                     {L"4", L"shortest-path algorithms compared", CYAN},
                     {L"~167×", L"heap vs array Dijkstra at 16,000 junctions", AMBER},
                     {L"8 vs 5", L"patients served: matching vs greedy (rush hour)", PINK},
                     {L"0", L"external libraries (Win32 + GDI+ only)", VIOLET}};
    for (int i = 0; i < 5; i++) {
        float sx = x + i * (sw + 22);
        C->round(sx, y, sw, 92, 14, withAlpha(stats[i].c, 22));
        C->text(sx + 18, y + 14, stats[i].v, 28, 800, stats[i].c);
        C->paragraph(sx + 18, y + 54, sw - 30, stats[i].l, 11.5f, 600, MUTED);
    }
    y += 114;

    // key ideas, two columns
    float cw = (w - 22) / 2, chh = H - 16 - y;
    card(x, y, cw, chh, L"KEY IDEAS");
    C->paragraph(x + 18, y + 40, cw - 36,
                 L"Greedy choice (Dijkstra). The unsettled junction with the smallest distance can never get "
                 L"shorter, because road times are never negative. So it is final, and its roads are relaxed.\n\n"
                 L"Lazy deletion (min-heap). Instead of decrease-key we push a new entry and skip stale ones when "
                 L"popped. At most E pushes, so O((V+E) log V).\n\n"
                 L"Optimal substructure (DP). Bellman-Ford's pass k is correct for every route of \u2264 k roads. "
                 L"Floyd-Warshall allows one more middle junction per round: d[i][j] = min(d[i][j], d[i][k] + d[k][j]).\n\n"
                 L"Validation first. A bad file never reaches the algorithms: negative minutes, unknown junctions, "
                 L"missing or extra numbers are rejected with a clear message.",
                 13.5f, 500, MUTED, 1.45f);
    card(x + cw + 22, y, cw, chh, L"WHY MATCHING BEATS GREEDY");
    float py = y + 40;
    py += C->paragraph(x + cw + 40, py, cw - 36,
                       L"Greedy gives each patient, in arrival order, the nearest hospital with a bed, and never "
                       L"changes its mind. An early patient can take the only bed a later patient could reach in time.\n\n"
                       L"Maximum bipartite matching links each patient to every hospital reachable within the limit. "
                       L"An augmenting path moves an already placed patient to another hospital to free a bed. By "
                       L"Berge's theorem, when no augmenting path is left, the number served is the maximum possible.",
                       13.5f, 500, MUTED, 1.45f);
    // the rush-hour numbers as two bars
    py += 8;
    const wchar_t* bn[2] = {L"Greedy", L"Matching"};
    int served[2] = {5, 8};
    Col bc[2] = {AMBER, GREEN};
    for (int i = 0; i < 2; i++) {
        float by = py + i * 34.f, bx = x + cw + 130, bwid = cw - 36 - 112 - 70;
        C->text(x + cw + 40, by + 3, bn[i], 13, 700, bc[i]);
        C->round(bx, by + 2, bwid, 18, 9, hex(0x1E293B));
        C->round(bx, by + 2, bwid * served[i] / 8.f, 18, 9, bc[i]);
        C->text(bx + bwid + 12, by + 2, std::to_wstring(served[i]) + L" / 8", 13, 800, TEXT);
    }
    C->text(x + cw + 40, py + 74, L"Rush hour on the Dehradun map, 15-minute limit (Many Patients tab).", 11.5f, 500, DIM);
    C->text(x + cw + 40, y + chh - 30, L"Shortcuts:  1-4 switch tabs  \u00B7  Space dispatches / skips  \u00B7  R new random city",
            11.5f, 600, DIM);
}

}  // namespace

// ================================================================== frame

void drawFrame(App& app, Canvas& c, const Input& in, float W, float H) {
    C = &c;
    A = &app;
    I = &in;
    app.wantHand = false;
    c.rect(0, 0, W, H, BG);
    header(W);
    if (app.tab == TAB_DISPATCH) {
        dispatchMap(16, 80, W - PANEL_W - 32, H - 96);
        dispatchPanel(W - PANEL_W, 80, H);
    } else if (app.tab == TAB_ALLOC)
        allocTab(W, H);
    else if (app.tab == TAB_RACE)
        raceTab(W, H);
    else
        howTab(W, H);

    if (app.toastT > 0) {
        float a = clampf(app.toastT / 0.4f, 0, 1);
        float tw = std::min(W - 120, c.textWidth(app.toast, 12.5f, 600) + 40);
        float tx = (W - PANEL_W - tw) / 2, ty = H - 104 + (1 - a) * 20;
        c.round(tx, ty, tw, 38, 19, withAlpha(app.toastBad ? hex(0x4C1020) : hex(0x10263A), 245));
        c.roundStroke(tx, ty, tw, 38, 19, 1.2f, app.toastBad ? RED : CYAN);
        c.textMid(tx + 20, ty + 19, app.toast, 12.5f, 600, TEXT);
    }
}
