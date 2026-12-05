#pragma once
#include <lilka.h>

class DominoPiece {
private:
    uint8_t leftVal;
    uint8_t rightVal;

    void drawHalf(lilka::Canvas* canvas, int x, int y, int size, uint8_t value, uint16_t dotColor);

public:
    DominoPiece(uint8_t left = 0, uint8_t right = 0);

    uint8_t getLeft() const;
    uint8_t getRight() const;
    void swap();
    bool isDouble() const;

    // Відкрита кістка зі значеннями
    void draw(lilka::Canvas* canvas, int x, int y, int width, int height, bool horizontal = true, bool selected = false);

    // Закрита біла кістка
    static void drawBack(lilka::Canvas* canvas, int x, int y, int width, int height, bool horizontal = false);
};