#include <iostream>
#include <vector>
#include <string>
#include <conio.h>
#include <cstdlib>
#include <ctime>
#include <windows.h>
#include "snake.h"

const int MAP_WIDTH = 40;
const int MAP_HEIGHT = 40;

void gotoxy(int x, int y) {
    COORD coord;
    coord.X = x;
    coord.Y = y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void setConsoleSize(int width, int height) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    // 设置屏幕缓冲区大小
    COORD bufferSize;
    bufferSize.X = width;
    bufferSize.Y = height;
    SetConsoleScreenBufferSize(hConsole, bufferSize);
    // 设置窗口大小
    SMALL_RECT windowSize = { 0, 0, (SHORT)(width - 1), (SHORT)(height - 1) };
    SetConsoleWindowInfo(hConsole, TRUE, &windowSize);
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

void draw(const Snake& s, const Point& food) {
    std::string frame;
    frame.reserve(MAP_HEIGHT * (MAP_WIDTH + 1));

    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            if (y == 0 || y == MAP_HEIGHT - 1 || x == 0 || x == MAP_WIDTH - 1) {
                frame += '#';
                continue;
            }

            if (x == food.x && y == food.y) {
                frame += '$';
                continue;
            }

            bool isSnake = false;
            for (size_t i = 0; i < s.body.size(); i++) {
                if (s.body[i].x == x && s.body[i].y == y) {
                    frame += (i == 0) ? '@' : 'o';
                    isSnake = true;
                    break;
                }
            }

            if (!isSnake) {
                frame += ' ';
            }
        }
        if (y < MAP_HEIGHT - 1) {
            frame += '\n';
        }
    }

    gotoxy(0, 0);
    std::cout << frame;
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

    // 撞墙（边界上就是墙，碰到即死）
    if (head.x <= 0 || head.x >= MAP_WIDTH - 1 ||
        head.y <= 0 || head.y >= MAP_HEIGHT - 1) {
        return true;
    }

    // 撞自己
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

int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    // 设置控制台尺寸（比地图多一行给提示信息）
    setConsoleSize(MAP_WIDTH, MAP_HEIGHT + 2);

    // 隐藏控制台光标
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = false;
    SetConsoleCursorInfo(hConsole, &cursorInfo);

    Snake snake;
    initSnake(snake);
    Point food = generateFood(snake);

    // 显示初始画面
    draw(snake, food);
    gotoxy(0, MAP_HEIGHT);
    std::cout << "WASD to move. Press any key to start...";

    // 等待玩家按键开始
    while (!_kbhit()) {
        Sleep(50);
    }
    _getch(); // 吃掉等待时的按键

    // 清掉提示行
    gotoxy(0, MAP_HEIGHT);
    std::cout << "                             ";

    while (snake.isAlive) {
        draw(snake, food);

        if (_kbhit()) {
            char key = _getch();
            switch (key) {
                case 'w': case 'W':
                    if (snake.dir != DOWN) snake.dir = UP;
                    break;
                case 's': case 'S':
                    if (snake.dir != UP) snake.dir = DOWN;
                    break;
                case 'a': case 'A':
                    if (snake.dir != RIGHT) snake.dir = LEFT;
                    break;
                case 'd': case 'D':
                    if (snake.dir != LEFT) snake.dir = RIGHT;
                    break;
            }
        }

        bool eatFood = (snake.body[0].x == food.x && snake.body[0].y == food.y);

        move(snake, eatFood);

        if (eatFood) {
            food = generateFood(snake);
        }

        if (checkCollision(snake)) {
            snake.isAlive = false;
        }

        Sleep(100);
    }

    gotoxy(0, MAP_HEIGHT);
    std::cout << "Game Over! Score: " << snake.body.size() - 3 << std::endl;

    // 恢复光标
    cursorInfo.bVisible = true;
    SetConsoleCursorInfo(hConsole, &cursorInfo);

    return 0;
}
