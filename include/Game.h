#pragma once
#include <lilka.h>
#include <vector>
#include <WString.h>
#include "DominoPiece.h"

class Game {
private:
    std::vector<DominoPiece> bazar;
    std::vector<DominoPiece> playerHand;
    std::vector<DominoPiece> botHand;
    std::vector<DominoPiece> board;

    int selectedHandIndex;
    int boardScrollOffset; 
    String statusMessage;
    bool gameOver;
    bool exitToMenu;

    bool tryPlayPiece(std::vector<DominoPiece>& hand, int index, bool placedByPlayer);
    void botTurn();
    bool hasValidMove(const std::vector<DominoPiece>& hand) const;
    int calculateHandScore(const std::vector<DominoPiece>& hand) const;
    void checkBlockedGame();
    void saveResultToLog(bool playerWon, bool botWon);

public:
    Game();

    void reset();
    void update(const lilka::State& state);
    void draw(lilka::Canvas* canvas);
    void drawRules(lilka::Canvas* canvas);
    void drawWins(lilka::Canvas* canvas);
    void drawGameOver(lilka::Canvas* canvas);

    bool isGameOver() const;
    bool shouldExitToMenu() const;
};