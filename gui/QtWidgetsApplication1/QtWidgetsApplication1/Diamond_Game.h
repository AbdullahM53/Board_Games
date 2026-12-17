#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char EMPTY_CELL = '.';
    static constexpr char BLOCKED_CELL = ' ';

    struct LineSegment {
        int dir; // 0: horizontal, 1: vertical, 2: main-diag (\), 3: anti-diag (/)
        std::vector<std::pair<int, int>> cells;
    };

public:
    DiamondBoard();

    static bool is_diamond_cell(int r, int c);

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& sim_board) const;
    int alphabeta(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    DiamondAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};