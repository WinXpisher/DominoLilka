#include "../include/Menu.h"
#include "Arduino_GFX.h"
#include "lilka/colors565.h"

void Menu::update(const lilka::State& state) {
    if (state.up.justPressed) {
        selectedIndex--;
        if (selectedIndex < 0) {
            selectedIndex = items.size() - 1;
        }
    }

    if (state.down.justPressed) {
        selectedIndex++;
        if (selectedIndex >= (int)items.size()) {
            selectedIndex = 0;
        }
    }
}

void Menu::draw(lilka::Canvas* canvas) {
    canvas->fillScreen(lilka::colors::Black);

    canvas->setTextColor(lilka::colors::Yellow);
    canvas->setTextSize(1);
    canvas->setCursor(20, 26);
    canvas->print("ДОМІНО LILKA");

    canvas->drawFastHLine(20, 36, canvas->width() - 40, DARKGREY);

    int startY = 62;
    int stepY = 28;

    for (size_t i = 0; i < items.size(); i++) {
        int currentY = startY + i * stepY;

        if ((int)i == selectedIndex) {
            canvas->fillRoundRect(15, currentY - 15, canvas->width() - 30, 22, 5, lilka::colors::Blue);
            canvas->setTextColor(lilka::colors::White);
            canvas->setCursor(25, currentY);
            canvas->print("> " + items[i]);
        } else {
            canvas->setTextColor(LIGHTGREY);
            canvas->setCursor(25, currentY);
            canvas->print("  " + items[i]);
        }
    }

    canvas->setTextColor(lilka::colors::Granite_gray);
    canvas->setCursor(15, canvas->height() - 12);
    canvas->print("[UP/DOWN] Вибір [A] ОК");
}

int Menu::getSelectedIndex() const {
    return selectedIndex;
}

void Menu::reset() {
    selectedIndex = 0;
}