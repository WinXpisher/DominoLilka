#include "DominoPiece.h"

DominoPiece::DominoPiece(uint8_t left, uint8_t right)
    : leftVal(left), rightVal(right) {}

uint8_t DominoPiece::getLeft() const { return leftVal; }
uint8_t DominoPiece::getRight() const { return rightVal; }

void DominoPiece::swap() {
    uint8_t temp = leftVal;
    leftVal = rightVal;
    rightVal = temp;
}

bool DominoPiece::isDouble() const {
    return leftVal == rightVal;
}

void DominoPiece::drawHalf(lilka::Canvas* canvas, int x, int y, int size, uint8_t value, uint16_t dotColor) {
    int r = max(2, size / 10);
    int offset = size / 4;
    int cx = x + size / 2;
    int cy = y + size / 2;

    if (value == 1 || value == 3 || value == 5) {
        canvas->fillCircle(cx, cy, r, dotColor);
    }
    if (value >= 2) {
        canvas->fillCircle(cx - offset, cy - offset, r, dotColor);
        canvas->fillCircle(cx + offset, cy + offset, r, dotColor);
    }
    if (value >= 4) {
        canvas->fillCircle(cx + offset, cy - offset, r, dotColor);
        canvas->fillCircle(cx - offset, cy + offset, r, dotColor);
    }
    if (value == 6) {
        canvas->fillCircle(cx - offset, cy, r, dotColor);
        canvas->fillCircle(cx + offset, cy, r, dotColor);
    }
}

void DominoPiece::draw(lilka::Canvas* canvas, int x, int y, int width, int height, bool horizontal, bool selected) {
    uint16_t bgColor = selected ? lilka::colors::Yellow : lilka::colors::White;
    uint16_t borderColor = selected ? lilka::colors::Red : lilka::colors::Black;
    uint16_t dotColor = lilka::colors::Black;

    canvas->fillRoundRect(x, y, width, height, 4, bgColor);
    canvas->drawRoundRect(x, y, width, height, 4, borderColor);

    if (horizontal) {
        int halfW = width / 2;
        canvas->drawFastVLine(x + halfW, y + 3, height - 6, borderColor);
        drawHalf(canvas, x, y, halfW, leftVal, dotColor);
        drawHalf(canvas, x + halfW, y, halfW, rightVal, dotColor);
    } else {
        int halfH = height / 2;
        canvas->drawFastHLine(x + 3, y + halfH, width - 6, borderColor);
        drawHalf(canvas, x, y, halfH, leftVal, dotColor);
        drawHalf(canvas, x, y + halfH, halfH, rightVal, dotColor);
    }
}

void DominoPiece::drawBack(lilka::Canvas* canvas, int x, int y, int width, int height, bool horizontal) {
    canvas->fillRoundRect(x, y, width, height, 4, lilka::colors::White);
    canvas->drawRoundRect(x, y, width, height, 4, lilka::colors::Black);

    canvas->drawRoundRect(x + 3, y + 3, width - 6, height - 6, 2, lilka::colors::Light_gray);
    if (horizontal) {
        canvas->drawFastVLine(x + width / 2, y + 4, height - 8, lilka::colors::Light_gray);
    } else {
        canvas->drawFastHLine(x + 4, y + height / 2, width - 8, lilka::colors::Light_gray);
    }
}