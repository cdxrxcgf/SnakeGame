#pragma once

#include <vector>

struct Point {
    int x;
    int y;
};

enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

struct Snake {
    std::vector<Point> body;
    Direction dir;
    bool isAlive;
};
