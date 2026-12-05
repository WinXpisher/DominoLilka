#include "Game.h"
#include "Arduino_GFX.h"
#include "lilka/colors565.h"
#include <cstdio>
#include <algorithm>
#include <random>

Game::Game() {
    reset();
}

void Game::reset() {
    bazar.clear();
    playerHand.clear();
    botHand.clear();
    board.clear();
    selectedHandIndex = 0;
    boardScrollOffset = 0;
    gameOver = false;
    exitToMenu = false;

    for (uint8_t i = 0; i <= 6; i++) {
        for (uint8_t j = i; j <= 6; j++) {
            bazar.push_back(DominoPiece(i, j));
        }
    }

    std::mt19937 g(esp_random());
    std::shuffle(bazar.begin(), bazar.end(), g);

    for (int i = 0; i < 7; i++) {
        playerHand.push_back(bazar.back());
        bazar.pop_back();

        botHand.push_back(bazar.back());
        bazar.pop_back();
    }

    statusMessage = "Ваш хід!";
}

void Game::saveResultToLog(bool playerWon, bool botWon) {
    FILE* file = fopen("/sd/log.txt", "a");
    if (!file) return;

    int bVal = botWon ? 1 : 0;
    int pVal = playerWon ? 1 : 0;
    fprintf(file, "Бот: %d | Гравець: %d\n", bVal, pVal);
    fclose(file);
}

bool Game::tryPlayPiece(std::vector<DominoPiece>& hand, int index, bool placedByPlayer) {
    DominoPiece piece = hand[index];
    const int visibleLimit = 4;

    if (board.empty()) {
        board.push_back(piece);
        hand.erase(hand.begin() + index);
        boardScrollOffset = 0;
        return true;
    }

    uint8_t leftEnd = board.front().getLeft();
    uint8_t rightEnd = board.back().getRight();

    // Перевірка правого краю
    if (piece.getLeft() == rightEnd) {
        board.push_back(piece);
        hand.erase(hand.begin() + index);
        boardScrollOffset = max(0, (int)board.size() - visibleLimit);
        return true;
    } else if (piece.getRight() == rightEnd) {
        piece.swap();
        board.push_back(piece);
        hand.erase(hand.begin() + index);
        boardScrollOffset = max(0, (int)board.size() - visibleLimit);
        return true;
    }

    // Перевірка лівого краю
    if (piece.getRight() == leftEnd) {
        board.insert(board.begin(), piece);
        hand.erase(hand.begin() + index);
        boardScrollOffset = 0; // Показуємо лівий край, куди поклали кістку
        return true;
    } else if (piece.getLeft() == leftEnd) {
        piece.swap();
        board.insert(board.begin(), piece);
        hand.erase(hand.begin() + index);
        boardScrollOffset = 0;
        return true;
    }

    return false;
}

bool Game::hasValidMove(const std::vector<DominoPiece>& hand) const {
    if (board.empty()) return !hand.empty();
    uint8_t leftEnd = board.front().getLeft();
    uint8_t rightEnd = board.back().getRight();

    for (const auto& p : hand) {
        if (p.getLeft() == leftEnd || p.getRight() == leftEnd ||
            p.getLeft() == rightEnd || p.getRight() == rightEnd) {
            return true;
        }
    }
    return false;
}

int Game::calculateHandScore(const std::vector<DominoPiece>& hand) const {
    int sum = 0;
    for (const auto& p : hand) {
        sum += p.getLeft() + p.getRight();
    }
    return sum;
}

void Game::checkBlockedGame() {
    if (bazar.empty() && !hasValidMove(playerHand) && !hasValidMove(botHand)) {
        int pScore = calculateHandScore(playerHand);
        int bScore = calculateHandScore(botHand);
        if (pScore < bScore) {
            statusMessage = "РИБА! Ви виграли (" + String(pScore) + ":" + String(bScore) + ")";
            saveResultToLog(true, false);
        } else if (bScore < pScore) {
            statusMessage = "РИБА! Бот виграв (" + String(bScore) + ":" + String(pScore) + ")";
            saveResultToLog(false, true);
        } else {
            statusMessage = "РИБА! Нічия (" + String(pScore) + ":" + String(bScore) + ")";
            saveResultToLog(false, false);
        }
        gameOver = true;
    }
}

void Game::botTurn() {
    for (size_t i = 0; i < botHand.size(); i++) {
        if (tryPlayPiece(botHand, i, false)) {
            statusMessage = "Бот походив. Ваш хід!";
            return;
        }
    }

    while (!bazar.empty()) {
        DominoPiece drawn = bazar.back();
        bazar.pop_back();
        botHand.push_back(drawn);
        if (tryPlayPiece(botHand, botHand.size() - 1, false)) {
            statusMessage = "Бот взяв і походив.";
            return;
        }
    }

    statusMessage = "Бот пасує. Ваш хід!";
}

void Game::update(const lilka::State& state) {
    const int visibleLimit = 4;
    int maxScroll = max(0, (int)board.size() - visibleLimit);

    // Прокрутка столу кнопками UP / DOWN
    if (state.up.justPressed) {
        if (boardScrollOffset > 0) {
            boardScrollOffset--;
        }
    }
    if (state.down.justPressed) {
        if (boardScrollOffset < maxScroll) {
            boardScrollOffset++;
        }
    }

    // Вибір кістки в руці
    if (!playerHand.empty()) {
        if (state.left.justPressed) {
            selectedHandIndex = (selectedHandIndex - 1 + playerHand.size()) % playerHand.size();
        }
        if (state.right.justPressed) {
            selectedHandIndex = (selectedHandIndex + 1) % playerHand.size();
        }

        // Хід на кнопку A
        if (state.a.justPressed) {
            if (tryPlayPiece(playerHand, selectedHandIndex, true)) {
                if (selectedHandIndex >= (int)playerHand.size() && selectedHandIndex > 0) {
                    selectedHandIndex--;
                }

                if (playerHand.empty()) {
                    statusMessage = "ПЕРЕМОГА! Ви виграли!";
                    saveResultToLog(true, false);
                    gameOver = true;
                    return;
                }

                botTurn();
                if (botHand.empty()) {
                    statusMessage = "ПОРАЗКА! Бот виграв.";
                    saveResultToLog(false, true);
                    gameOver = true;
                    return;
                }
                checkBlockedGame();
            } else {
                statusMessage = "Не підходить до країв!";
            }
        }
    }

    // Взяти з базару або пас на кнопку B
    if (state.b.justPressed) {
        if (!bazar.empty()) {
            playerHand.push_back(bazar.back());
            bazar.pop_back();
            selectedHandIndex = playerHand.size() - 1;
            statusMessage = "Взято з базару";
        } else {
            statusMessage = "Базар порожній. Пас...";
            botTurn();
            if (botHand.empty()) {
                statusMessage = "ПОРАЗКА! Бот виграв.";
                saveResultToLog(false, true);
                gameOver = true;
                return;
            }
            checkBlockedGame();
        }
    }

    if (state.start.justPressed) {
        exitToMenu = true;
    }
}

void Game::draw(lilka::Canvas* canvas) {
    canvas->fillScreen(lilka::colors::Dark_green);

    int screenW = canvas->width();
    int screenH = canvas->height();
    int zoneWidth = 220;
    int zoneStartX = (screenW - zoneWidth) / 2;

    // Зверху накладені білі кістки бота 
    int botPieceW = 24;
    int botPieceH = 42;
    int botY = 6;
    if (!botHand.empty()) {
        int count = botHand.size();
        int stepX = (count > 1) ? min(botPieceW - 4, (zoneWidth - botPieceW) / (count - 1)) : 0;
        int totalW = botPieceW + (count - 1) * stepX;
        int startX = zoneStartX + (zoneWidth - totalW) / 2;

        for (int i = 0; i < count; i++) {
            DominoPiece::drawBack(canvas, startX + i * stepX, botY, botPieceW, botPieceH, false);
        }
    }

    // Ланцюжок кісток з прокруткою 
    int centerY = screenH / 2 - 12;
    const int visibleLimit = 4;
    int maxScroll = max(0, (int)board.size() - visibleLimit);
    if (boardScrollOffset > maxScroll) boardScrollOffset = maxScroll;

    int endIdx = min((int)board.size(), boardScrollOffset + visibleLimit);
    int visibleCount = endIdx - boardScrollOffset;

    int boardPieceW = 42;
    int boardPieceH = 22;
    int boardTotalW = visibleCount * (boardPieceW + 3);
    int boardX = (screenW - boardTotalW) / 2;

    for (int i = boardScrollOffset; i < endIdx; i++) {
        board[i].draw(canvas, boardX, centerY, boardPieceW, boardPieceH, true, false);
        boardX += boardPieceW + 3;
    }

    // Індикатори прокрутки з боків столу
    canvas->setTextSize(1);
    canvas->setTextColor(lilka::colors::White);
    if (boardScrollOffset > 0) {
        canvas->setCursor(4, centerY + 15);
        canvas->print("<");
    }
    if (endIdx < (int)board.size()) {
        canvas->setCursor(screenW - 14, centerY + 15);
        canvas->print(">");
    }

    // Статус гри та підказка номіналів країв столу
    canvas->setTextColor(lilka::colors::Yellow);
    canvas->setCursor(10, centerY - 12);
    if (!board.empty()) {
        canvas->printf("%s", statusMessage.c_str());
    } else {
        canvas->print(statusMessage);
    }

    // Біла кістка базару + кількість зверху
    int bazarW = 22;
    int bazarH = 38;
    int bazarX = screenW - bazarW - 12;
    int bazarY = centerY + 28;

    canvas->setTextColor(lilka::colors::White);
    String bazarCountStr = String(bazar.size());
    int textX = bazarX + (bazarW - bazarCountStr.length() * 6) / 2;
    canvas->setCursor(textX, bazarY - 6);
    canvas->print(bazarCountStr);

    if (!bazar.empty()) {
        DominoPiece::drawBack(canvas, bazarX, bazarY, bazarW, bazarH, false);
    } else {
        canvas->drawRoundRect(bazarX, bazarY, bazarW, bazarH, 4, lilka::colors::Granite_gray);
    }

    // Знизу істки гравця
    int pPieceW = 28;
    int pPieceH = 50;
    int pBaseY = screenH - pPieceH - 22;

    if (!playerHand.empty()) {
        int count = playerHand.size();
        int stepX = (count > 1) ? min(pPieceW - 4, (zoneWidth - pPieceW) / (count - 1)) : 0;
        int totalW = pPieceW + (count - 1) * stepX;
        int startX = zoneStartX + (zoneWidth - totalW) / 2;

        for (int i = 0; i < count; i++) {
            if (i == selectedHandIndex) continue;
            playerHand[i].draw(canvas, startX + i * stepX, pBaseY, pPieceW, pPieceH, false, false);
        }

        if (selectedHandIndex >= 0 && selectedHandIndex < count) {
            int selX = startX + selectedHandIndex * stepX;
            int selY = pBaseY - 12;
            playerHand[selectedHandIndex].draw(canvas, selX, selY, pPieceW, pPieceH, false, true);
        }
    }

    // Підказка керування знизу
    canvas->setTextColor(LIGHTGREY);
    canvas->setCursor(8, screenH - 6);
    canvas->print("[A]Хід [B]Базар [U/D]Стіл");
}

void Game::drawRules(lilka::Canvas* canvas) {
    canvas->fillScreen(lilka::colors::Black);
    canvas->setTextSize(1);

    canvas->setTextColor(lilka::colors::Yellow);
    canvas->setCursor(15, 25);
    canvas->print("ПРАВИЛА ГРИ");

    canvas->drawFastHLine(15, 33, canvas->width() - 30, DARKGREY);

    canvas->setTextColor(lilka::colors::White);
    canvas->setCursor(15, 55);
    canvas->print("1. Складайте однакові");
    canvas->setCursor(15, 73);
    canvas->print("   значення до країв.");

    canvas->setCursor(15, 95);
    canvas->print("2. [L/R] - вибір кістки");

    canvas->setCursor(15, 115);
    canvas->print("3. [U/D] - прокрутка столу");

    canvas->setCursor(15, 135);
    canvas->print("4. [A] - хід, [B] - базар");

    canvas->setTextColor(lilka::colors::Green);
    canvas->setCursor(15, canvas->height() - 15);
    canvas->print("[B] Повернутися в меню");
}

void Game::drawWins(lilka::Canvas* canvas) {
    canvas->fillScreen(lilka::colors::Black);
    canvas->setTextSize(1);

    canvas->setTextColor(lilka::colors::Yellow);
    canvas->setCursor(15, 25);
    canvas->print("СТАТИСТИКА");
    canvas->drawFastHLine(15, 33, canvas->width() - 30, DARKGREY);

    int lastBot = 0;
    int lastPlayer = 0;
    int totalBotWins = 0;
    int totalPlayerWins = 0;
    bool hasData = false;

    FILE* file = fopen("/sd/log.txt", "r");
    if (file) {
        char buf[128];
        while (fgets(buf, sizeof(buf), file)) {
            String line(buf);
            line.trim();
            if (line.length() == 0) continue;

            int botPos = line.indexOf("Бот:");
            int playerPos = line.indexOf("Гравець:");

            if (botPos != -1 && playerPos != -1) {
                int bVal = line.substring(botPos + 7).toInt();
                int pVal = line.substring(playerPos + 15).toInt();

                lastBot = bVal;
                lastPlayer = pVal;
                totalBotWins += bVal;
                totalPlayerWins += pVal;
                hasData = true;
            }
        }
        fclose(file);
    }

    if (!hasData) {
        canvas->setTextColor(LIGHTGREY);
        canvas->setCursor(15, 70);
        canvas->print("Ігор ще не зіграно.");
    } else {
        canvas->setTextColor(lilka::colors::Cyan);
        canvas->setCursor(15, 58);
        canvas->print("Остання гра:");

        canvas->setTextColor(lilka::colors::White);
        canvas->setCursor(25, 80);
        canvas->printf("Бот: %d", lastBot);

        canvas->setCursor(25, 100);
        canvas->printf("Гравець: %d", lastPlayer);

        canvas->drawFastHLine(15, 115, canvas->width() - 30, DARKGREY);

        canvas->setTextColor(lilka::colors::Yellow);
        canvas->setCursor(15, 135);
        canvas->printf("Всього перемог: %d : %d", totalPlayerWins, totalBotWins);
    }

    canvas->setTextColor(lilka::colors::Green);
    canvas->setCursor(15, canvas->height() - 15);
    canvas->print("[B] Повернутися в меню");
}

void Game::drawGameOver(lilka::Canvas* canvas) {
    canvas->fillScreen(lilka::colors::Black);
    canvas->setTextSize(1);

    canvas->setTextColor(lilka::colors::Yellow);
    canvas->setCursor(20, 50);
    canvas->print("КІНЕЦЬ ГРИ");

    canvas->setTextColor(lilka::colors::White);
    canvas->setCursor(20, 85);
    canvas->print(statusMessage);

    canvas->setTextColor(lilka::colors::Green);
    canvas->setCursor(20, 130);
    canvas->print("Натисніть [A] для меню");
}

bool Game::isGameOver() const { return gameOver; }
bool Game::shouldExitToMenu() const { return exitToMenu; }