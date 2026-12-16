#pragma once

#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <stack>
class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
	std::stack<std::pair<char, int>> point_history; 
    int playerS_score = 0;
    int playerU_score = 0;
public:
    SUSBoard();
    int get_n_moves() const { return n_moves; }
    int get_S_score() const { return playerS_score; }
    int get_U_score() const { return playerU_score; }

    bool check_for_SUS(const bgf::Move<char>& move);
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
