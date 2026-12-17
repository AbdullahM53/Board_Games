#pragma once

#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    bool checkDirection(int r, int c, int dr, int dc, char s) const;
	bool checkWin(char s) const;
public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInARowAI : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 6;
    static constexpr int WIN_SCORE = 100000;

    char opponent_symbol() const;
    int score_window(const std::array<char, 4>& window, char ai_sym, char opp_sym) const;
    int evaluate_board(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourInARowAI(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
