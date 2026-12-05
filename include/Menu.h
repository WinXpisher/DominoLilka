#pragma once
#include <lilka.h>
#include <vector>
#include <WString.h>

class Menu {
private:
    std::vector<String> items = {"Грати", "Правила", "Перемоги", "Вихід"};
    int selectedIndex = 0;

public:
    Menu() = default;

    void update(const lilka::State& state);
    void draw(lilka::Canvas* canvas);

    int getSelectedIndex() const;
    void reset();
};