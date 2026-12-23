// Build:  Windows: g++ -O2 -std=c++17 -static logo_anim.cpp -o logo_anim.exe
//         Linux/macOS: g++ -O2 -std=c++17 logo_anim.cpp -o logo_anim
// Keys: R replay, SPACE pause, Q / Esc quit. Run in a maximized truecolor terminal.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif
#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>
using std::max; using std::min;
 
struct P { float x, y; };
// Exact outline of the logo, in pixels of the 400x400 picture
const P SHAPE[] = {{61,292},{97,292},{197,127},{278,264},{184,264},{200,236},
                   {227,236},{196,185},{132,293},{333,293},{197,64}};
// The pen path: from the middle outwards
const P PATH[] = {{213,238},{196,212},{157,279},{306,279},{197,95},{78,293}};
const int NS = 11, NP = 6;
const float CX = 197, CY = 217;
 
volatile std::sig_atomic_t stopped = 0;
void onSignal(int) { stopped = 1; }
uint32_t hsh(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16); }
float rnd(uint32_t x) { return (hsh(x) % 10000) / 10000.f; }
float cl(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
float frac(float x) { return x - std::floor(x); }
char noise(uint32_t x) { static const char g[] = "01<>[]{}/\\|=+-*:;%&#$@!?^~AXZ7"; return g[hsh(x) % (sizeof g - 1)]; }
 
struct C { float r, g, b; };
C mix(C a, C b, float k) { k = cl(k); return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
const C BLUE{0, 106, 250}, DEEP{0, 45, 135}, CYAN{70, 200, 255}, WHITE{235, 250, 255}, BLACK{0, 0, 0};
 
bool inShape(float x, float y) {
    bool in = false;
    for (int i = 0, j = NS - 1; i < NS; j = i++) {
        P a = SHAPE[i], b = SHAPE[j];
        if ((a.y > y) != (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x) in = !in;
    }
    return in;
}
// position along the pen path of the closest point; dist = how far from the path
float along(float x, float y, float& dist) {
    float best = 1e9f, s = 0, acc = 0;
    for (int i = 0; i + 1 < NP; i++) {
        float dx = PATH[i+1].x - PATH[i].x, dy = PATH[i+1].y - PATH[i].y, len = std::hypot(dx, dy);
        float t = cl(((x - PATH[i].x) * dx + (y - PATH[i].y) * dy) / (len * len));
        float d = std::hypot(x - PATH[i].x - dx * t, y - PATH[i].y - dy * t);
        if (d < best) { best = d; s = acc + t * len; }
        acc += len;
    }
    dist = best;
    return s;
}
P pointAt(float s) {
    for (int i = 0; i + 1 < NP; i++) {
        float dx = PATH[i+1].x - PATH[i].x, dy = PATH[i+1].y - PATH[i].y, len = std::hypot(dx, dy);
        if (s <= len) return {PATH[i].x + dx * s / len, PATH[i].y + dy * s / len};
        s -= len;
    }
    return PATH[NP - 1];
}
 
struct Cell { char c = ' '; C col{0, 0, 0}; };
struct Logo { char c = 0; float s = 0, d = 0; };
int W = 0, H = 0;
float cw = 1, ox = 0, oy = 0, total = 0;
std::vector<Cell> scr, old;
std::vector<Logo> logo;
 
float colOf(float px) { return (px - ox) / cw; }
float rowOf(float py) { return (py - oy) / (2 * cw); }
void put(int x, int y, char c, C col) { if (x >= 0 && y >= 0 && x < W && y < H) scr[y * W + x] = {c, col}; }
 
void build() {
    cw = max(272.f / (W * .82f), 229.f / (2.f * H * .84f));
    ox = CX - W * cw / 2;
    oy = 178.5f - H * cw;
    scr.assign(W * H, {}); old.assign(W * H, {}); logo.assign(W * H, {});
    // quadrant bits: 1 top-left, 2 top-right, 4 bottom-left, 8 bottom-right
    const char LOOK[16] = {' ','\'','`','"','.','[','/','F',',','\\',']','7','_','L','J','#'};
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int q[4] = {0,0,0,0}, n = 0; float sx = 0, sy = 0;
            for (int j = 0; j < 8; j++)
                for (int i = 0; i < 4; i++) {
                    float px = ox + (x + (i + .5f) / 4) * cw, py = oy + (y + (j + .5f) / 8) * 2 * cw;
                    if (inShape(px, py)) { q[(j / 4) * 2 + i / 2]++; n++; sx += px; sy += py; }
                }
            if (n < 4) continue;
            int m = 0;
            for (int k = 0; k < 4; k++) if (q[k] >= 4) m |= 1 << k;
            Logo& L = logo[y * W + x];
            L.c = n >= 27 ? '#' : m ? LOOK[m] : '.';
            L.s = along(sx / n, sy / n, L.d);
        }
}
 
void frame(float t) {
    std::fill(scr.begin(), scr.end(), Cell{});
    const float CHARGE = 0.f, DRAW = 5.5f, DONE = CHARGE + DRAW;
    float u = cl((t - CHARGE) / DRAW);
    float pen = total * (u * u * (3 - 2 * u) * .65f + u * .35f);
    float after = t - DONE;
    int tick = (int)(t * 18);
 
 
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const Logo& L = logo[y * W + x];
            if (!L.c) continue;
            float age = pen - L.s;
            if (t < CHARGE || age < 0) continue;
            if (u >= 1) age = max(age, after * 500);
            char c = L.c;
            C col = mix(BLUE, DEEP, cl((L.d - 6) / 13) * .45f);
            // fresh ink: scrambled characters that lock into place
            float settle = 28 + 55 * rnd(y * W + x);
            if (age < settle) { c = noise(y * W + x + tick * 7919); col = mix(WHITE, CYAN, age / settle); }
            else col = mix(CYAN, col, (age - settle) / 110);
            put(x, y, c, col);
        }
 
    // pen head with a soft halo
    if (t >= CHARGE && u < 1) {
        P h = pointAt(pen);
        float hx = colOf(h.x), hy = rowOf(h.y);
        for (int j = -3; j <= 3; j++)
            for (int i = -7; i <= 7; i++) {
                float d = std::hypot(i * .5f, (float)j) / 3.3f;
                int x = (int)std::lround(hx) + i, y = (int)std::lround(hy) + j;
                if (d >= 1 || x < 0 || y < 0 || x >= W || y >= H) continue;
                Cell& e = scr[y * W + x];
                if (e.c != ' ') e.col = mix(e.col, WHITE, (1 - d) * .9f);
                else if (rnd(x * 131 + y + tick * 977) < (1 - d) * .4f) put(x, y, d < .4f ? '+' : '.', mix(BLACK, CYAN, 1 - d));
            }
        put((int)std::lround(hx), (int)std::lround(hy), '@', WHITE);
    }
}
 
void present() {
    std::string out = "\x1b[?2026h";
    char b[64]; int cur = -1;
    for (int i = 0; i < W * H - 1; i++) {
        Cell& a = scr[i]; Cell& o = old[i];
        // quantise so tiny colour changes are not resent
        a.col = {std::floor(a.col.r / 6) * 6, std::floor(a.col.g / 6) * 6, std::floor(a.col.b / 6) * 6};
        if (a.c == o.c && a.col.r == o.col.r && a.col.g == o.col.g && a.col.b == o.col.b) continue;
        o = a;
        std::snprintf(b, sizeof b, "\x1b[%d;%dH", i / W + 1, i % W + 1); out += b;
        int code = ((int)a.col.r << 16) | ((int)a.col.g << 8) | (int)a.col.b;
        if (code != cur) {
            std::snprintf(b, sizeof b, "\x1b[38;2;%d;%d;%dm", code >> 16, (code >> 8) & 255, code & 255); out += b;
            cur = code;
        }
        out += a.c;
    }
    out += "\x1b[?2026l";
    std::fwrite(out.data(), 1, out.size(), stdout); std::fflush(stdout);
}
 
int main() {
    std::signal(SIGINT, onSignal); std::signal(SIGTERM, onSignal);
#ifdef _WIN32
    HANDLE con = GetStdHandle(STD_OUTPUT_HANDLE); DWORD mode = 0;
    GetConsoleMode(con, &mode); SetConsoleMode(con, mode | 0x0001 | 0x0004);
#else
    termios saved{}; bool tty = tcgetattr(0, &saved) == 0;
    if (tty) { termios n = saved; n.c_lflag &= ~(ICANON | ECHO); n.c_cc[VMIN] = 0; n.c_cc[VTIME] = 0; tcsetattr(0, TCSANOW, &n); }
#endif
    for (int i = 0; i + 1 < NP; i++) total += std::hypot(PATH[i+1].x - PATH[i].x, PATH[i+1].y - PATH[i].y);
    std::printf("\x1b[?1049h\x1b[?25l\x1b[40m");
 
    using Clock = std::chrono::steady_clock;
    auto last = Clock::now(); float t = 0; bool paused = false;
    while (!stopped) {
        int w = 80, h = 24, key = 0;
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO info;
        if (GetConsoleScreenBufferInfo(con, &info)) { w = info.srWindow.Right - info.srWindow.Left + 1; h = info.srWindow.Bottom - info.srWindow.Top + 1; }
        if (_kbhit()) key = _getch();
#else
        winsize ws{};
        if (ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_col) { w = ws.ws_col; h = ws.ws_row; }
        char ch; if (tty && read(0, &ch, 1) == 1) key = (unsigned char)ch;
#endif
        if (key == 'q' || key == 'Q' || key == 27) break;
        if (key == 'r' || key == 'R') t = 0;
        if (key == ' ') paused = !paused;
        if (w != W || h != H) { W = w; H = h; build(); std::printf("\x1b[2J"); }
        auto now = Clock::now();
        if (!paused) t += std::chrono::duration<float>(now - last).count();
        last = now;
        frame(t); present();
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    std::printf("\x1b[0m\x1b[2J\x1b[?25h\x1b[?1049l");
#ifdef _WIN32
    SetConsoleMode(con, mode);
#else
    if (tty) tcsetattr(0, TCSANOW, &saved);
#endif
}
 

