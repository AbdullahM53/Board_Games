#pragma once

#include "BoardGame_Framework.h"
#include "json.hpp"
#include <memory>
#include <string>
#include <vector>

class GuiBridge {
private:
    struct BoardSlot {
        std::string game_id;
        int rows = 3;
        int cols = 3;
        std::shared_ptr<bgf::Board<char>> board;
        std::unique_ptr<bgf::GameEngine<char>> engine;
        std::vector<bgf::Move<char>> history;
    };

    std::vector<BoardSlot> slots;
    bool dual_mode = false;
    bool online_mode = false;
    char local_symbol = 'X';
    int active_slot = 0;

    std::shared_ptr<bgf::Board<char>> create_board_by_id(const std::string& game_id, int& out_r, int& out_c);
    std::shared_ptr<bgf::Player<char>> create_ai_player(const std::string& game_id, const std::string& name, char sym);
    int estimate_win_probability(const BoardSlot& slot) const;
    nlohmann::json serialize_state() const;

public:
    GuiBridge() = default;

    // Called from JS UI
    std::string start_session(const std::string& json_args);
    std::string submit_move(const std::string& json_args);
    std::string apply_remote_move(const std::string& json_args);
    std::string use_ai_lifeline(const std::string& json_args);
    std::string jump_to_history(const std::string& json_args);
    std::string get_state();
};