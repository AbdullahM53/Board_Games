#pragma once

#include "BoardGame_Framework.h"
#include <memory>
#include <set>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
protected:
    static constexpr int BLANK = 0;
    static std::set<int> used_numbers;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int player_id) const override;

};

class NumericalMinimaxPlayer : public bgf::Player<int> {
private:
    int opponent_symbol;

    int minimax(bgf::Board<int>& sim_board, int depth, bool is_my_turn, int alpha, int beta) const;

public:
    NumericalMinimaxPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> , NumericalBoard{
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;

};