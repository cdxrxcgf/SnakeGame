#include "raylib.h"
#include <vector>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <algorithm>
#include <fstream>

// 直接声明 Windows IME 函数，避免引入 <windows.h> 与 raylib 命名冲突
extern "C" {
    __declspec(dllimport) int __stdcall ImmDisableIME(unsigned long);
}
#include "snake.h"

const int MAP_WIDTH = 40;
const int MAP_HEIGHT = 40;
const int CELL_SIZE = 20;
const int GRID_OFFSET_Y = 60;  // 顶部留给分数面板

struct Particle {
    float x, y;
    float vx, vy;
    float life;
    float maxLife;
    Color color;
};

void spawnParticles(std::vector<Particle>& particles, int headPx, int headPy) {
    for (int i = 0; i < 5; i++) {
        float angle = (float)(rand() % 360) * (3.14159f / 180.0f);
        float speed = (float)(rand() % 40 + 20);
        Particle p;
        p.x = (float)(headPx + CELL_SIZE / 2);
        p.y = (float)(headPy + CELL_SIZE / 2);
        p.vx = cos(angle) * speed;
        p.vy = sin(angle) * speed;
        p.life = 0.5f;
        p.maxLife = 0.5f;
        p.color = Color{ (unsigned char)(180 + rand() % 76),
                         (unsigned char)(200 + rand() % 56),
                         (unsigned char)(40 + rand() % 40), 255 };
        particles.push_back(p);
    }
}

void updateParticles(std::vector<Particle>& particles, float dt) {
    for (auto& p : particles) {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.life -= dt;
    }
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
                       [](const Particle& p) { return p.life <= 0; }),
        particles.end());
}

void drawParticles(const std::vector<Particle>& particles) {
    for (const auto& p : particles) {
        float alpha = p.life / p.maxLife;
        Color c = p.color;
        c.a = (unsigned char)(alpha * 255);
        float r = alpha * 3.0f;
        DrawCircle((int)p.x, (int)p.y, r, c);
    }
}

void initSnake(Snake& s) {
    s.body.clear();
    s.dir = RIGHT;
    s.isAlive = true;

    for (int i = 0; i < 3; i++) {
        Point p;
        p.x = 20 - i;
        p.y = 20;
        s.body.push_back(p);
    }
}

void move(Snake& s, bool eatFood) {
    Point newHead = s.body[0];
    switch (s.dir) {
        case UP:    newHead.y--; break;
        case DOWN:  newHead.y++; break;
        case LEFT:  newHead.x--; break;
        case RIGHT: newHead.x++; break;
    }

    s.body.insert(s.body.begin(), newHead);

    if (!eatFood) {
        s.body.pop_back();
    }
}

bool checkCollision(const Snake& s) {
    const Point& head = s.body[0];

    if (head.x <= 0 || head.x >= MAP_WIDTH - 1 ||
        head.y <= 0 || head.y >= MAP_HEIGHT - 1) {
        return true;
    }

    for (size_t i = 1; i < s.body.size(); i++) {
        if (head.x == s.body[i].x && head.y == s.body[i].y) {
            return true;
        }
    }

    return false;
}

Point generateFood(const Snake& s) {
    Point food;
    bool onSnake;
    do {
        onSnake = false;
        food.x = rand() % (MAP_WIDTH - 2) + 1;
        food.y = rand() % (MAP_HEIGHT - 2) + 1;
        for (size_t i = 0; i < s.body.size(); i++) {
            if (food.x == s.body[i].x && food.y == s.body[i].y) {
                onSnake = true;
                break;
            }
        }
    } while (onSnake);
    return food;
}

void drawEyes(int headPx, int headPy, Direction dir) {
    int eye1X = 0, eye1Y = 0, eye2X = 0, eye2Y = 0;
    int pOffX = 0, pOffY = 0;

    switch (dir) {
        case RIGHT:
            eye1X = headPx + 14; eye1Y = headPy + 5;
            eye2X = headPx + 14; eye2Y = headPy + 14;
            pOffX = 1; pOffY = 0;
            break;
        case LEFT:
            eye1X = headPx + 6; eye1Y = headPy + 5;
            eye2X = headPx + 6; eye2Y = headPy + 14;
            pOffX = -1; pOffY = 0;
            break;
        case UP:
            eye1X = headPx + 5; eye1Y = headPy + 6;
            eye2X = headPx + 14; eye2Y = headPy + 6;
            pOffX = 0; pOffY = -1;
            break;
        case DOWN:
            eye1X = headPx + 5; eye1Y = headPy + 14;
            eye2X = headPx + 14; eye2Y = headPy + 14;
            pOffX = 0; pOffY = 1;
            break;
    }

    // 眼球 + 瞳孔 + 高光，制造 3D 光泽感
    int eyePos[2][2] = {{eye1X, eye1Y}, {eye2X, eye2Y}};
    for (int i = 0; i < 2; i++) {
        int ex = eyePos[i][0];
        int ey = eyePos[i][1];
        DrawCircle(ex, ey, 3.5f, WHITE);                          // 眼白
        DrawCircle(ex + pOffX, ey + pOffY, 2.0f, BLACK);          // 瞳孔
        DrawCircle(ex + pOffX + 1, ey + pOffY - 1, 0.8f, WHITE);  // 高光点
    }
}

void drawTongue(int headPx, int headPy, Direction dir) {
    float t = (float)GetTime();
    float extend = (sin(t * 8.0f) + 1.0f) / 2.0f;  // 0~1 呼吸式伸缩
    int len = (int)(extend * 7) + 2;                  // 长度 2~9

    int bx = 0, by = 0, dx = 0, dy = 0;
    switch (dir) {
        case RIGHT: bx = headPx + 19; by = headPy + 10; dx =  1; dy =  0; break;
        case LEFT:  bx = headPx +  1; by = headPy + 10; dx = -1; dy =  0; break;
        case UP:    bx = headPx + 10; by = headPy +  1; dx =  0; dy = -1; break;
        case DOWN:  bx = headPx + 10; by = headPy + 19; dx =  0; dy =  1; break;
    }

    int tipX = bx + dx * len;
    int tipY = by + dy * len;
    int forkLen = 3;
    int f1x = tipX + dx * forkLen - dy * forkLen;
    int f1y = tipY + dy * forkLen - dx * forkLen;
    int f2x = tipX + dx * forkLen + dy * forkLen;
    int f2y = tipY + dy * forkLen + dx * forkLen;

    DrawLine(bx, by, tipX, tipY, RED);
    DrawLine(tipX, tipY, f1x, f1y, RED);
    DrawLine(tipX, tipY, f2x, f2y, RED);
}

// 用 Raylib Wave API 程序合成音效，零外部文件
Sound createSynthSound(float freqStart, float freqEnd, float duration,
                       float volume, int waveType) {
    const int sampleRate = 22050;
    const int samples = (int)(sampleRate * duration);
    std::vector<short> data(samples);

    for (int i = 0; i < samples; i++) {
        float t = (float)i / sampleRate;
        float freq = freqStart + (freqEnd - freqStart) * (t / duration);
        // 瞬时相位: ∫f(τ)dτ
        float phase = freqStart * t + (freqEnd - freqStart) * t * t / (2.0f * duration);
        float raw = sinf(2.0f * 3.14159f * phase);

        // 包络：快起 → 短持 → 缓降
        float env;
        float attack = 0.005f;
        float decayStart = duration * 0.15f;
        if (t < attack)
            env = t / attack;
        else if (t < decayStart)
            env = 1.0f;
        else
            env = 1.0f - (t - decayStart) / (duration - decayStart);

        data[i] = (short)(volume * env * raw * 16000.0f);
    }

    Wave wave = { 0 };
    wave.frameCount = (unsigned)samples;
    wave.sampleRate = (unsigned)sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = data.data();

    Sound snd = LoadSoundFromWave(wave);
    // wave.data 指向 vector 内部，由 vector 自动析构，不调 UnloadWave
    return snd;
}

int main() {
    const int screenW = 800;
    const int screenH = 860;

    InitWindow(screenW, screenH, "Snake Game");
    InitAudioDevice();       // ← 初始化 Raylib 音频
    ImmDisableIME(-1);
    SetTargetFPS(10);
    srand(static_cast<unsigned>(time(nullptr)));

    // 加载历史最高分
    int highScore = 0;
    {
        std::ifstream inFile("highscore.dat");
        if (inFile.is_open()) {
            inFile >> highScore;
            if (inFile.fail()) highScore = 0;
        }
    }
    bool brokeRecord = false;

    // 合成音效：吃食物（上行清亮啵声，模仿街机 pickup）
    Sound sndEat = createSynthSound(600, 1400, 0.10f, 0.7f, 0);
    // 合成音效：死亡（下行低沉嗡声）
    Sound sndDie = createSynthSound(350, 60, 0.45f, 0.8f, 0);

    Snake snake;
    initSnake(snake);
    Point food = generateFood(snake);
    std::vector<Particle> particles;

    while (!WindowShouldClose()) {
        // ---- 输入处理 ----
        {
            int key = GetKeyPressed();
            while (key != 0) {
                if (snake.isAlive) {
                    switch (key) {
                        case KEY_W: case KEY_UP:
                            if (snake.dir != DOWN) snake.dir = UP;
                            break;
                        case KEY_S: case KEY_DOWN:
                            if (snake.dir != UP) snake.dir = DOWN;
                            break;
                        case KEY_A: case KEY_LEFT:
                            if (snake.dir != RIGHT) snake.dir = LEFT;
                            break;
                        case KEY_D: case KEY_RIGHT:
                            if (snake.dir != LEFT) snake.dir = RIGHT;
                            break;
                    }
                } else {
                    if (key == KEY_SPACE) {
                        initSnake(snake);
                        food = generateFood(snake);
                        particles.clear();
                        brokeRecord = false;
                    }
                }
                key = GetKeyPressed();
            }
        }

        // ---- 逻辑更新 ----
        if (snake.isAlive) {
            bool eatFood = (snake.body[0].x == food.x && snake.body[0].y == food.y);
            move(snake, eatFood);
            if (eatFood) {
                PlaySound(sndEat);

                int headPx = snake.body[0].x * CELL_SIZE;
                int headPy = GRID_OFFSET_Y + snake.body[0].y * CELL_SIZE;
                spawnParticles(particles, headPx, headPy);
                food = generateFood(snake);
            }
            if (checkCollision(snake)) {
                snake.isAlive = false;
                PlaySound(sndDie);

                int score = (int)snake.body.size() - 3;
                if (score > highScore) {
                    highScore = score;
                    brokeRecord = true;
                    std::ofstream outFile("highscore.dat");
                    if (outFile.is_open()) {
                        outFile << highScore;
                    }
                }
            }
        }

        // 粒子更新
        updateParticles(particles, GetFrameTime());

        // ---- 渲染 ----
        BeginDrawing();
        ClearBackground(RAYWHITE);

        // 分数面板（双行：SCORE + BEST）
        int scoreVal = (int)snake.body.size() - 3;
        const char* scoreText = TextFormat("SCORE: %d", scoreVal);
        const char* bestText  = TextFormat("BEST: %d", highScore);
        int scoreFontSize = 26;
        int bestFontSize  = 20;
        int scoreW = MeasureText(scoreText, scoreFontSize);
        int bestW  = MeasureText(bestText, bestFontSize);
        int panelW = (scoreW > bestW ? scoreW : bestW) + 60;
        int panelH = 64;
        int panelX = (screenW - panelW) / 2;
        int panelY = 8;
        Rectangle panel = { (float)panelX, (float)panelY, (float)panelW, (float)panelH };
        DrawRectangleRounded(panel, 0.35f, 8, Color{ 240, 246, 255, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.35f, 8, 2.0f, Color{ 100, 160, 220, 255 });

        int line1Y = panelY + 6;
        DrawText(scoreText, panelX + (panelW - scoreW) / 2, line1Y,
                 scoreFontSize, Color{ 40, 80, 140, 255 });
        DrawText(bestText, panelX + (panelW - bestW) / 2, line1Y + scoreFontSize + 2,
                 bestFontSize, Color{ 100, 140, 180, 255 });

        // 细线把面板和游戏区分开
        DrawLine(0, GRID_OFFSET_Y, screenW, GRID_OFFSET_Y,
                 Color{ 200, 215, 230, 255 });

        // 游戏区背景径向渐变（轻微 depth）
        {
            int cx = screenW / 2;
            int cy = GRID_OFFSET_Y + (screenH - GRID_OFFSET_Y) / 2;
            DrawCircleGradient(cx, cy, 520.0f,
                               Color{ 245, 248, 255, 50 },
                               Color{ 0, 0, 0, 0 });
        }

        // 网格
        for (int y = 0; y < MAP_HEIGHT; y++) {
            for (int x = 0; x < MAP_WIDTH; x++) {
                int px = x * CELL_SIZE;
                int py = GRID_OFFSET_Y + y * CELL_SIZE;

                // 墙壁：圆角 + 内缘高光模拟立体圆柱
                if (y == 0 || y == MAP_HEIGHT - 1 || x == 0 || x == MAP_WIDTH - 1) {
                    DrawRectangleRounded(
                        Rectangle{ (float)px, (float)py, (float)CELL_SIZE, (float)CELL_SIZE },
                        0.3f, 6, DARKGRAY);

                    // 内侧高光条
                    if (y == 0)
                        DrawLine(px + 2, py + CELL_SIZE - 3, px + CELL_SIZE - 3, py + CELL_SIZE - 3,
                                 Color{ 100, 110, 120, 255 });
                    else if (y == MAP_HEIGHT - 1)
                        DrawLine(px + 2, py + 2, px + CELL_SIZE - 3, py + 2,
                                 Color{ 100, 110, 120, 255 });
                    else if (x == 0)
                        DrawLine(px + CELL_SIZE - 3, py + 2, px + CELL_SIZE - 3, py + CELL_SIZE - 3,
                                 Color{ 100, 110, 120, 255 });
                    else if (x == MAP_WIDTH - 1)
                        DrawLine(px + 2, py + 2, px + 2, py + CELL_SIZE - 3,
                                 Color{ 100, 110, 120, 255 });
                    continue;
                }

                // 食物：径向渐变发光
                if (x == food.x && y == food.y) {
                    int cx = px + CELL_SIZE / 2;
                    int cy = py + CELL_SIZE / 2;
                    DrawCircleGradient(cx, cy, (float)CELL_SIZE / 2 - 1,
                                       Color{ 255, 240, 100, 255 },
                                       Color{ 200, 50, 30, 255 });
                    continue;
                }

                // 蛇
                for (size_t i = 0; i < snake.body.size(); i++) {
                    if (snake.body[i].x == x && snake.body[i].y == y) {
                        Rectangle rec = {
                            (float)(px + 1), (float)(py + 1),
                            (float)(CELL_SIZE - 2), (float)(CELL_SIZE - 2)
                        };
                        Color color = (i == 0) ? DARKGREEN : GREEN;
                        DrawRectangleRounded(rec, 0.4f, 8, color);

                        if (i == 0) {
                            drawTongue(px, py, snake.dir);
                            drawEyes(px, py, snake.dir);
                        }
                        break;
                    }
                }
            }
        }

        // 粒子绘制
        drawParticles(particles);

        // Game Over 面板
        if (!snake.isAlive) {
            // 半透明遮罩覆盖游戏区
            DrawRectangle(0, GRID_OFFSET_Y, screenW, screenH - GRID_OFFSET_Y,
                          Color{ 0, 0, 0, 140 });

            // 居中圆角面板（破纪录时稍高以容纳提示）
            float popupW = 380, popupH = brokeRecord ? 320.0f : 280.0f;
            float popupX = (screenW - popupW) / 2;
            float popupY = GRID_OFFSET_Y + (screenH - GRID_OFFSET_Y - popupH) / 2;
            Rectangle popup = { popupX, popupY, popupW, popupH };

            DrawRectangleRounded(popup, 0.15f, 8, Color{ 25, 30, 50, 235 });
            DrawRectangleRoundedLinesEx(popup, 0.15f, 8, 3.0f,
                                        Color{ 80, 140, 220, 200 });

            // 标题 "GAME OVER" + 阴影增加层次
            const char* title = "GAME OVER";
            int titleSize = 56;
            int titleW = MeasureText(title, titleSize);
            float titleX = popupX + (popupW - titleW) / 2;
            float titleY = popupY + 30;
            DrawText(title, (int)titleX + 2, (int)titleY + 2, titleSize,
                     Color{ 0, 0, 0, 100 });
            DrawText(title, (int)titleX, (int)titleY, titleSize,
                     Color{ 255, 80, 60, 255 });

            // 分割线
            float lineY = titleY + titleSize + 14;
            DrawLine((int)(popupX + 40), (int)lineY,
                     (int)(popupX + popupW - 40), (int)lineY,
                     Color{ 255, 255, 255, 60 });

            // 得分
            const char* scoreText = TextFormat("SCORE: %d", scoreVal);
            int scoreSize = 34;
            int scoreW = MeasureText(scoreText, scoreSize);
            DrawText(scoreText,
                     (int)(popupX + (popupW - scoreW) / 2),
                     (int)(lineY + 20),
                     scoreSize, Color{ 255, 220, 100, 255 });

            // 破纪录提示
            float hintTopY = lineY + 20 + scoreSize + 12;
            if (brokeRecord) {
                const char* recordText = "NEW RECORD!";
                int recordSize = 28;
                int recordW = MeasureText(recordText, recordSize);
                // 闪烁效果：基于时间振荡 alpha
                float flicker = (sinf((float)GetTime() * 4.0f) + 1.0f) / 2.0f;
                Color recColor = { 255, 200, 40, (unsigned char)(180 + 75 * flicker) };
                DrawText(recordText,
                         (int)(popupX + (popupW - recordW) / 2),
                         (int)hintTopY,
                         recordSize, recColor);
                hintTopY += recordSize + 18;
            }

            // 提示信息
            float hintBaseY = brokeRecord ? hintTopY : (lineY + 20 + scoreSize + 20);
            const char* hint1 = "Press SPACE to Restart";
            const char* hint2 = "Press ESC to Exit";
            int hintSize = 20;
            int hint1W = MeasureText(hint1, hintSize);
            int hint2W = MeasureText(hint2, hintSize);
            DrawText(hint1,
                     (int)(popupX + (popupW - hint1W) / 2),
                     (int)hintBaseY,
                     hintSize, Color{ 200, 210, 230, 255 });
            DrawText(hint2,
                     (int)(popupX + (popupW - hint2W) / 2),
                     (int)(hintBaseY + hintSize + 6),
                     hintSize, Color{ 150, 160, 180, 255 });
        }

        EndDrawing();
    }

    UnloadSound(sndEat);
    UnloadSound(sndDie);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
