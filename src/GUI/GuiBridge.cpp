#include "GuiBridge.h"
#include "XO/XO_Game.h"
#include "Individual/WordXO/WordXO_Game.h"
#include "Individual/Diamond/Diamond_Game.h"
#include "Individual/XO5x5/XO5x5_Game.h"
#include "Individual/Misere/Misere_Game.h"
#include "Group/Memory/Memory_Game.h"
#include "Group/Infinity/Infinity_Game.h"
#include <algorithm>
#include <cmath>

using json = nlohmann::json;

std::shared_ptr<bgf::Board<char>> GuiBridge::create_board_by_id(const std::string& game_id, int& out_r, int& out_c) {
    if (game_id == "word") {
        out_r = 3; out_c = 3;
        return std::make_shared<WordXOBoard>();
    }
    if (game_id == "diamond") {
        out_r = 7; out_c = 7;
        return std::make_shared<DiamondBoard>();
    }
    if (game_id == "xo5x5") {
        out_r = 5; out_c = 5;
        return std::make_shared<XO5x5Board>();
    }
    if (game_id == "memory") {
        out_r = 3; out_c = 3;
        return std::make_shared<MemoryBoard>();
    }
    if (game_id == "misere") {
        out_r = 3; out_c = 3;
        return std::make_shared<MisereBoard>();
    }
    if (game_id == "infinity") {
        out_r = 3; out_c = 3;
        return std::make_shared<Infinity_Game>();
    }

    // Default: Classic XO
    out_r = 3; out_c = 3;
    return std::make_shared<XOBoard>();
}

std::shared_ptr<bgf::Player<char>> GuiBridge::create_ai_player(const std::string& game_id, const std::string& name, char sym) {
    if (game_id == "word") return std::make_shared<WordXOAIPlayer>(name, sym);
    if (game_id == "diamond") return std::make_shared<DiamondAIPlayer>(name, sym);
    if (game_id == "xo5x5") return std::make_shared<XO5x5AIPlayer>(name, sym);
    if (game_id == "memory") return std::make_shared<MemoryMinimaxPlayer>(name, sym);
    return std::make_shared<XOMinimaxPlayer>(name, sym);
}

int GuiBridge::estimate_win_probability(const BoardSlot& slot) const {
    if (!slot.engine || !slot.board) return 50;

    auto status = slot.engine->get_status();
    if (status == bgf::GameStatus::WIN) {
        return (slot.engine->get_current_player().get_symbol() == 'X') ? 100 : 0;
    }
    if (status == bgf::GameStatus::LOSE) {
        return (slot.engine->get_current_player().get_symbol() == 'X') ? 0 : 100;
    }
    if (status == bgf::GameStatus::DRAW) return 50;

    // Heuristic evaluation of board advantage for X vs O (returns 5..95)
    int x_score = 0, o_score = 0;
    const auto& mat = slot.board->get_board_matrix();
    int r_cnt = static_cast<int>(mat.size());
    int c_cnt = r_cnt > 0 ? static_cast<int>(mat[0].size()) : 0;

    for (int r = 0; r < r_cnt; ++r) {
        for (int c = 0; c < c_cnt; ++c) {
            int center_bonus = (r == r_cnt / 2 && c == c_cnt / 2) ? 4 : 1;
            if (mat[r][c] == 'X') x_score += center_bonus;
            else if (mat[r][c] == 'O') o_score += center_bonus;
        }
    }

    int diff = std::clamp((x_score - o_score) * 5, -42, 42);
    return 50 + diff;
}

nlohmann::json GuiBridge::serialize_state() const {
    json res;
    res["dual_mode"] = dual_mode;
    res["online_mode"] = online_mode;
    res["local_symbol"] = std::string(1, local_symbol);
    res["active_slot"] = active_slot;
    res["boards"] = json::array();

    for (size_t i = 0; i < slots.size(); ++i) {
        const auto& s = slots[i];
        json b_json;
        b_json["index"] = i;
        b_json["game_id"] = s.game_id;
        b_json["rows"] = s.rows;
        b_json["cols"] = s.cols;
        b_json["win_prob_x"] = estimate_win_probability(s);
        b_json["history_count"] = s.history.size();

        if (s.engine && s.board) {
            auto st = s.engine->get_status();
            b_json["status"] = (st == bgf::GameStatus::IN_PROGRESS) ? "IN_PROGRESS" :
                               (st == bgf::GameStatus::WIN) ? "WIN" :
                               (st == bgf::GameStatus::LOSE) ? "LOSE" : "DRAW";
            b_json["status_message"] = s.engine->get_status_message();
            b_json["turn_name"] = s.engine->get_current_player().get_name();
            b_json["turn_symbol"] = std::string(1, s.engine->get_current_player().get_symbol());

            const auto disp = s.board->get_display_matrix();
            json grid = json::array();
            for (int r = 0; r < s.rows; ++r) {
                json row_arr = json::array();
                for (int c = 0; c < s.cols; ++c) {
                    bool valid_cell = true;
                    if (s.game_id == "diamond") {
                        valid_cell = DiamondBoard::is_diamond_cell(r, c);
                    }
                    row_arr.push_back({
                        {"val", std::string(1, disp[r][c])},
                        {"valid", valid_cell}
                    });
                }
                grid.push_back(row_arr);
            }
            b_json["grid"] = grid;
        }
        res["boards"].push_back(b_json);
    }

    return res;
}

std::string GuiBridge::start_session(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    if (args.is_discarded()) return serialize_state().dump();

    std::string g1 = args.value("game1", "xo");
    std::string g2 = args.value("game2", "word");
    std::string mode = args.value("mode", "ai"); // "ai", "local", "online"
    dual_mode = args.value("dual", false);
    online_mode = (mode == "online");
    local_symbol = args.value("local_symbol", "X")[0];
    std::string p1_name = args.value("p1_name", "Player X");
    std::string p2_name = args.value("p2_name", (mode == "ai") ? "Smart AI" : "Player O");

    slots.clear();
    active_slot = 0;

    auto init_slot = [&](const std::string& gid) {
        BoardSlot slot;
        slot.game_id = gid;
        slot.board = create_board_by_id(gid, slot.rows, slot.cols);

        auto p1 = std::make_shared<bgf::Player<char>>(p1_name, 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2;
        if (mode == "ai") {
            p2 = create_ai_player(gid, p2_name, 'O');
        } else {
            p2 = std::make_shared<bgf::Player<char>>(p2_name, 'O', bgf::PlayerType::HUMAN);
        }

        slot.engine = std::make_unique<bgf::GameEngine<char>>(slot.board, std::array{p1, p2}, nullptr);
        slots.push_back(std::move(slot));
    };

    init_slot(g1);
    if (dual_mode) {
        init_slot(g2);
    }

    return serialize_state().dump();
}

std::string GuiBridge::submit_move(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    if (args.is_discarded()) return serialize_state().dump();

    int slot_idx = args.value("slot", 0);
    int x = args.value("x", -1);
    int y = args.value("y", -1);
    std::string custom_sym = args.value("symbol", "");

    if (slot_idx < 0 || slot_idx >= static_cast<int>(slots.size())) {
        return serialize_state().dump();
    }

    auto& slot = slots[slot_idx];
    if (slot.engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        return serialize_state().dump();
    }

    char sym = custom_sym.empty()
        ? slot.engine->get_current_player().get_symbol()
        : custom_sym[0];

    if (online_mode && slot.engine->get_current_player().get_symbol() != local_symbol) {
        return serialize_state().dump();
    }

    bgf::Move<char> mv(x, y, sym);
    if (slot.engine->submit_move(mv)) {
        slot.history.push_back(mv);
        active_slot = slot_idx;

        // If playing vs AI and game is still running, let AI respond immediately
        if (slot.engine->get_status() == bgf::GameStatus::IN_PROGRESS &&
            slot.engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            int before_moves = slot.board->get_n_moves();
            if (slot.engine->step_ai()) {
                // Record AI move in history if board supports tracking
                slot.history.emplace_back(-1, -1, 'O');
            }
            (void)before_moves;
        }
    }

    return serialize_state().dump();
}

std::string GuiBridge::apply_remote_move(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    if (args.is_discarded()) return serialize_state().dump();

    int slot_idx = args.value("slot", 0);
    int x = args.value("x", -1);
    int y = args.value("y", -1);
    std::string sym_str = args.value("symbol", "O");

    if (slot_idx >= 0 && slot_idx < static_cast<int>(slots.size())) {
        auto& slot = slots[slot_idx];
        bgf::Move<char> mv(x, y, sym_str[0]);
        if (slot.engine->submit_move(mv)) {
            slot.history.push_back(mv);
            active_slot = slot_idx;
        }
    }
    return serialize_state().dump();
}

std::string GuiBridge::use_ai_lifeline(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    int slot_idx = args.is_discarded() ? 0 : args.value("slot", 0);

    if (slot_idx >= 0 && slot_idx < static_cast<int>(slots.size())) {
        auto& slot = slots[slot_idx];
        if (slot.engine->get_status() == bgf::GameStatus::IN_PROGRESS) {
            char cur_sym = slot.engine->get_current_player().get_symbol();
            auto temp_ai = create_ai_player(slot.game_id, "LifelineAI", cur_sym);
            temp_ai->set_board_ptr(slot.board.get());
            auto best = temp_ai->choose_move();
            if (best && slot.engine->submit_move(*best)) {
                slot.history.push_back(*best);
            }
        }
    }
    return serialize_state().dump();
}

std::string GuiBridge::jump_to_history(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    if (args.is_discarded()) return serialize_state().dump();

    int slot_idx = args.value("slot", 0);
    int target_step = args.value("step", 0);

    if (slot_idx < 0 || slot_idx >= static_cast<int>(slots.size())) {
        return serialize_state().dump();
    }

    auto& slot = slots[slot_idx];
    target_step = std::clamp(target_step, 0, static_cast<int>(slot.history.size()));

    // Rebuild board up to target_step for What-If branching
    std::vector<bgf::Move<char>> saved_moves(slot.history.begin(), slot.history.begin() + target_step);
    slot.board = create_board_by_id(slot.game_id, slot.rows, slot.cols);
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
    auto p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    slot.engine = std::make_unique<bgf::GameEngine<char>>(slot.board, std::array{p1, p2}, nullptr);
    slot.history.clear();

    for (const auto& mv : saved_moves) {
        if (mv.get_x() >= 0 && slot.engine->submit_move(mv)) {
            slot.history.push_back(mv);
        }
    }

    return serialize_state().dump();
}

std::string GuiBridge::get_state() {
    return serialize_state().dump();
}