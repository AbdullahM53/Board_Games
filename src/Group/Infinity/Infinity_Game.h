#pragma once

#include "BoardGame_Framework.h" 
#include <memory>
#include <optional>
#include <string>
#include <map>

class Infinity_Game : public bgf::Board<char> {
private:

	bool check_game_over(const bgf::Player<char>& player) const;

	static constexpr char BLANK = ' ';

	bool remove_oldest_mark(int n_moves, const bgf::Player<char>& player);

	std::map<int, std::pair<int, int>> number_positions;

	inline static int oldest_mark = 1;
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