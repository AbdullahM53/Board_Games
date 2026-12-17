#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class XO5x5Board : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    XO5x5Board();

    int count_three_in_a_row(char sym) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class XO5x5AIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const XO5x5Board& sim_board) const;
    int alphabeta(XO5x5Board& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    XO5x5AIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class XO5x5ConsoleUI : public bgf::ConsoleUI<char> {
public:
    XO5x5ConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};