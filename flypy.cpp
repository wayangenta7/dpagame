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

        // ---- Render ----
        erase();
        getmaxyx(stdscr, H, W);

        // border
        attron(COLOR_PAIR(C_SKY));
        box(stdscr, 0, 0);
        attroff(COLOR_PAIR(C_SKY));

        // pipa
        attron(COLOR_PAIR(C_PIPE));
        for (const auto &p : pipes) {
            for (int c = 0; c < PIPE_W; c++) {
                int x = p.x + c;
                if (x < 1 || x > W - 2) continue;
                for (int y = 1; y <= H - 2; y++) {
                    if (y >= p.gapTop && y < p.gapTop + PIPE_GAP) continue;
                    bool cap = (y == p.gapTop - 1 || y == p.gapTop + PIPE_GAP);
                    mvaddch(y, x, cap ? '=' : '#');
                }
            }
        }
        attroff(COLOR_PAIR(C_PIPE));

        // burung
        int by = (int)std::lround(birdY);
        by = std::max(1, std::min(by, H - 2));
        attron(COLOR_PAIR(state == GAME_OVER ? C_BAD : C_BIRD) | A_BOLD);
        mvaddstr(by, BIRD_X - 1, state == GAME_OVER ? "x>" : "@>");
        attroff(COLOR_PAIR(state == GAME_OVER ? C_BAD : C_BIRD) | A_BOLD);

        // HUD
        std::string hud = " Skor: " + std::to_string(score) + "   Rekor: " + std::to_string(highScore) + " ";
        attron(COLOR_PAIR(C_TEXT) | A_BOLD);
        mvaddstr(0, 2, hud.c_str());
        attroff(COLOR_PAIR(C_TEXT) | A_BOLD);
        mvaddstr(H - 1, 2, " SPASI: lompat | P: pause | Q: keluar ");

        // overlay
        if (state == START) {
            centerText(H / 2 - 4, W, "=== FLAPPY BIRD ===", C_TEXT, A_BOLD);
            centerText(H / 2 - 2, W, "Tekan SPASI untuk mulai", C_SKY);
        } else if (state == PAUSED) {
            centerText(H / 2 - 4, W, "== PAUSE ==", C_TEXT, A_BOLD);
            centerText(H / 2 - 2, W, "Tekan P untuk lanjut", C_SKY);
        } else if (state == GAME_OVER) {
            centerText(H / 2 - 4, W, "*** GAME OVER ***", C_BAD, A_BOLD);
            centerText(H / 2 - 2, W, "Skor: " + std::to_string(score), C_TEXT);
            centerText(H / 2 - 1, W, "Rekor: " + std::to_string(highScore), C_TEXT);
            centerText(H / 2 + 1, W, "R / SPASI = main lagi, Q = keluar", C_SKY);
        }

        refresh();
    }

    endwin();
    return 0;
}
