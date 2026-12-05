#include <lilka.h>
#include <LittleFS.h>
#include "Menu.h"
#include "Game.h"

enum GameState {
    STATE_MENU,
    STATE_PLAYING,
    STATE_GAME_OVER
};

enum MenuOverlay {
    OVERLAY_NONE,
    OVERLAY_RULES,
    OVERLAY_WINS
};

GameState currentState = STATE_MENU;
MenuOverlay currentOverlay = OVERLAY_NONE;
Menu mainMenu;
Game game;

void setup() {
    lilka::begin();
}

void loop() {
    lilka::Canvas canvas;
    lilka::State state = lilka::controller.getState();

    switch (currentState) {
        case STATE_MENU: {
            if (currentOverlay == OVERLAY_RULES) {
                game.drawRules(&canvas);
                if (state.b.justPressed) {
                    currentOverlay = OVERLAY_NONE;
                }
            } else if (currentOverlay == OVERLAY_WINS) {
                game.drawWins(&canvas);
                if (state.b.justPressed) {
                    currentOverlay = OVERLAY_NONE;
                }
            } else {
                mainMenu.update(state);
                mainMenu.draw(&canvas);

                if (state.a.justPressed) {
                    int choice = mainMenu.getSelectedIndex();
                    if (choice == 0) {
                        game.reset();
                        currentState = STATE_PLAYING;
                    } else if (choice == 1) {
                        currentOverlay = OVERLAY_RULES;
                    } else if (choice == 2) {
                        currentOverlay = OVERLAY_WINS;
                    } else if (choice == 3) {
                        esp_restart();
                    }
                }
            }
            break;
        }

        case STATE_PLAYING: {
            game.update(state);
            game.draw(&canvas);

            if (game.isGameOver()) {
                currentState = STATE_GAME_OVER;
            } else if (game.shouldExitToMenu()) {
                currentState = STATE_MENU;
            }
            break;
        }

        case STATE_GAME_OVER: {
            game.drawGameOver(&canvas);

            if (state.a.justPressed) {
                mainMenu.reset();
                currentState = STATE_MENU;
            }
            break;
        }
    }

    lilka::display.drawCanvas(&canvas);
}