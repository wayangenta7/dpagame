#include <ncurses.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

struct Pipe {
    int x;        // kolom kiri pipa
    int gapTop;   // baris pertama celah
    bool scored;  // sudah dihitung skornya?
};

enum State { START, PLAYING, PAUSED, GAME_OVER };

// Konstanta game
const int FRAME_MS   = 60;    // durasi satu frame (ms)
const int BIRD_X     = 12;    // posisi horizontal burung (tetap)
const int PIPE_W     = 6;     // lebar pipa
const int PIPE_GAP   = 7;     // tinggi celah antar pipa
const int PIPE_SPACE = 30;    // jarak antar pipa (kolom)
const double GRAVITY = 0.22;  // percepatan jatuh
const double FLAP_V  = -1.05; // kecepatan awal saat lompat
const double MAX_FALL = 1.2;  // kecepatan jatuh maksimum

// Pasangan warna
enum { C_BIRD = 1, C_PIPE, C_TEXT, C_BAD, C_SKY };

static void initColors() {
    if (!has_colors()) return;
    start_color();
    use_default_colors();
    init_pair(C_BIRD, COLOR_YELLOW, -1);
    init_pair(C_PIPE, COLOR_GREEN, -1);
    init_pair(C_TEXT, COLOR_CYAN, -1);
    init_pair(C_BAD,  COLOR_RED, -1);
    init_pair(C_SKY,  COLOR_WHITE, -1);
}

static void centerText(int row, int W, const std::string &s, int pair = 0, int attr = 0) {
    int col = std::max(0, (W - (int)s.size()) / 2);
    if (pair) attron(COLOR_PAIR(pair));
    if (attr) attron(attr);
    mvaddstr(row, col, s.c_str());
    if (attr) attroff(attr);
    if (pair) attroff(COLOR_PAIR(pair));
}

int main() {
    srand((unsigned)time(nullptr));

    initscr();
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    timeout(FRAME_MS);  // getch() menunggu maksimal 1 frame
    initColors();

    int H, W;
    getmaxyx(stdscr, H, W);
    if (H < 18 || W < 50) {
        endwin();
        printf("Terminal terlalu kecil (%dx%d). Minimal 50x18, perbesar jendela terminal.\n", W, H);
        return 1;
    }

    State state = START;
    double birdY = H / 2.0;
    double velY = 0.0;
    int score = 0, highScore = 0;
    std::vector<Pipe> pipes;
    unsigned long frame = 0;

    auto reset = [&]() {
        getmaxyx(stdscr, H, W);
        birdY = H / 2.0;
        velY = 0.0;
        score = 0;
        pipes.clear();
        frame = 0;
    };

    auto spawnPipe = [&]() {
        int minTop = 2;
        int maxTop = H - 2 - PIPE_GAP - 1;
        if (maxTop < minTop) maxTop = minTop;
        int gapTop = minTop + rand() % (maxTop - minTop + 1);
        pipes.push_back({W - 2, gapTop, false});
    };
bool running = true;
    while (running) {
        int ch = getch();

        // ---- Input ----
        if (ch == 'q' || ch == 'Q') break;

        bool flap = (ch == ' ' || ch == KEY_UP || ch == 'w' || ch == 'W');

        switch (state) {
        case START:
            if (flap) {
                state = PLAYING;
                velY = FLAP_V;
            }
            break;
        case PLAYING:
            if (flap) velY = FLAP_V;
            if (ch == 'p' || ch == 'P') state = PAUSED;
            break;
        case PAUSED:
            if (ch == 'p' || ch == 'P' || flap) state = PLAYING;
            break;
        case GAME_OVER:
            if (ch == 'r' || ch == 'R' || ch == ' ') {
                reset();
                state = START;
            }
            break;
        }

        // ---- Update ----
        if (state == PLAYING) {
            frame++;

            // fisika burung
            velY = std::min(velY + GRAVITY, MAX_FALL);
            birdY += velY;

            // pipa
            if (pipes.empty() || pipes.back().x < W - PIPE_SPACE) spawnPipe();
            for (auto &p : pipes) p.x -= 1;
            pipes.erase(std::remove_if(pipes.begin(), pipes.end(),
                                       [](const Pipe &p) { return p.x + PIPE_W < 1; }),
                        pipes.end());

            int by = (int)std::lround(birdY);

            // skor
            for (auto &p : pipes) {
                if (!p.scored && p.x + PIPE_W - 1 < BIRD_X) {
                    p.scored = true;
                    score++;
                    if (score > highScore) highScore = score;
                }
            }

            // tabrakan dengan batas atas/bawah
            bool hit = (by < 1 || by > H - 2);

            // tabrakan dengan pipa
            for (const auto &p : pipes) {
                if (BIRD_X >= p.x && BIRD_X < p.x + PIPE_W) {
                    if (by < p.gapTop || by >= p.gapTop + PIPE_GAP) hit = true;
                }
            }

            if (hit) {
                state = GAME_OVER;
                birdY = std::max(1.0, std::min(birdY, (double)(H - 2)));
            }
        }
