#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class Infinity_Game : public bgf::Board<char> {
private:
    bool check_game_over(const bgf::Player<char>& player) const;

    static constexpr char BLANK = ' ';

    bool remove_oldest_mark(int n_moves, const bgf::Player<char>& player);

    std::map<int, std::pair<int, int>> number_positions;

    int oldest_mark = 1; 
public:
    Infinity_Game();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 6;
    char opponent_symbol() const;
    int minimax(const bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    InfinityMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};