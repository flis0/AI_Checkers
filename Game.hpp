#include "Board.hpp"
#include <limits>

// TESTS ONLY
#include <iostream>
#include <chrono>
// TESTS ONLY

#define WINNING_BONUS 30        // bonus points if branch produced a win
#define MINIMAX_DEPTH 3         // max 5 to stay under 20s (debug build)

struct PossibleMove {
    Pawn* pawn;
    short x;
    short y;
    float score;
    PossibleMove(Pawn* pawn, short x, short y, float score) : pawn(pawn), x(x), y(y), score(score) {}
};

class Game {
public:
    Board board;
    Pawn* selected_pawn = nullptr;
    bool is_black_turn = true;
    bool game_over = false;
    bool game_started = false;
    bool skip_frame = false;
    ImGuiIO& io = ImGui::GetIO();
    ImFont* roboto = io.Fonts->AddFontFromFileTTF("../../fonts/Roboto-Bold.ttf", 200.0f);

    Game() {}

    void update() {
        if (!game_started) {
            drawMenu();
            return;
        }

        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
        ImGui::Begin("Checkers", nullptr,
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNav
        );

        board.draw();

        if (!game_over) {
            if (is_black_turn) { // let user play
                if (handleInput()) {
                    if (checkIfWon(is_black_turn)) game_over = true;
                    else is_black_turn = !is_black_turn;
                    skip_frame = true;
                }
            } else if (!skip_frame) { // play by minimax
                auto start = std::chrono::high_resolution_clock::now();
                PossibleMove mv = minimax(board, MINIMAX_DEPTH, is_black_turn);
                auto end = std::chrono::high_resolution_clock::now();
                std::cout << "minimax took " << std::chrono::duration<float, std::milli>(end - start).count() << " ms" << std::endl;
                if (mv.pawn != nullptr) board.move(*mv.pawn, mv.x, mv.y);
                else std::cout << "Minimax returned null pawn" << std::endl;
                std::cout << mv.score << std::endl;
                if (checkIfWon(is_black_turn)) game_over = true;
                else if (checkIfWon(!is_black_turn)) {
                    game_over = true;
                    is_black_turn = !is_black_turn;
                }
                else is_black_turn = !is_black_turn;
            } else skip_frame = false;
        }

        if (game_over) ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(0, 0, 0, 200)); // shade the board
        ImGui::End();

        if (game_over) drawGameOverPopup();
    }

    PossibleMove minimax(Board& current_board, short depth, bool is_positive_player) {
        float current_score = is_positive_player ? std::numeric_limits<float>::lowest() : std::numeric_limits<float>::max();
        PossibleMove best_move(nullptr, -1, -1, current_score);
        PossibleMove minimax_move(nullptr, -1, -1, current_score);
        Board board_copy;
        std::vector<std::pair<short, short>> possible_moves;
        bool no_moves;

        for (auto& pawn : current_board.getPawns(is_positive_player)) {
            for (auto& [x, y] : current_board.possibleMoves(pawn)) {
                no_moves = false;
                board_copy = current_board;
                board_copy.move(board_copy.getPawn(pawn.x, pawn.y), x , y);
                if (depth == 0) current_score = board_copy.evaluate();                          // find best move by board evaluation
                else { // find best move by the outcome of next opponent's move
                    minimax_move = minimax(board_copy, depth - 1, !is_positive_player);
                    current_score = minimax_move.score;
                    if (minimax_move.pawn == nullptr) // means there was no possible moves for the opponent (win)
                        current_score = current_board.evaluate() + (WINNING_BONUS * (is_positive_player ? 1 : -1));
                }

                if ((is_positive_player ? (current_score > best_move.score) : (current_score < best_move.score))) {
                    best_move = PossibleMove(&pawn, x, y, current_score);
                }
            }
        }

        return best_move;
    }

    bool handleInput() {    // returns true if a move was made
        if (io.MouseClicked[ImGuiMouseButton_Left]) { // Left mouse button clicked
            ImVec2 window_pos = ImGui::GetWindowPos();
            ImVec2 mouse_abs_pos = io.MousePos;
            float mouse_x = mouse_abs_pos.x - window_pos.x;
            float mouse_y = mouse_abs_pos.y - window_pos.y;
            int tile_x = static_cast<int>(mouse_x / (io.DisplaySize.x / 8));
            int tile_y = static_cast<int>(mouse_y / (io.DisplaySize.y / 8));

            if (selected_pawn != nullptr && selected_pawn->x == tile_x && selected_pawn->y == tile_y) { // pawn deselect
                board.clearDrawPossibleMoves();
                selected_pawn = nullptr;
                return false;
            }

            if (selected_pawn != nullptr && board.isDrawnPossibleMove(tile_x, tile_y)) { // pawn move
                board.move(*selected_pawn, tile_x, tile_y);
                board.clearDrawPossibleMoves();
                selected_pawn = nullptr; // Deselect pawn after move
                return true;
            }

            if (!board.isEmpty(tile_x, tile_y) && board.getPawn(tile_x, tile_y).is_black == is_black_turn) { // pawn select/reselect
                selected_pawn = &board.getPawn(tile_x, tile_y);
                auto possible_moves = board.possibleMoves(*selected_pawn);
                board.clearDrawPossibleMoves();
                board.setDrawPossibleMoves(possible_moves);
            }
        }
        return false;
    }

    bool checkIfWon(bool is_black) {
        if (board.getPawns(!is_black).empty()) return true;
        else {
            int possible_enemy_moves_count = 0;
            for (Pawn& pawn : board.getPawns(!is_black)) {
                auto moves = board.possibleMoves(pawn);
                possible_enemy_moves_count += moves.size();
            }
            if (possible_enemy_moves_count == 0) return true;
        }
        return false;
    }

    void drawGameOverPopup() {
        ImVec2 popup_size(io.DisplaySize.x * 0.6f, io.DisplaySize.y * 0.3f);
        ImGui::SetNextWindowSize(popup_size, ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));

        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1,1,1,1));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::Begin("GameOver", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        float result_text_scale = 0.3f;
        float blank_space_height = 30.0f;
        ImVec2 button_size(popup_size.x * 0.5f, popup_size.y * 0.3f);
        float button_font_scale = 0.15f;

        char* result_text = is_black_turn ? "Black won!" : "Red won!";
        ImGui::PushFont(roboto);

        ImVec2 base_text_size = ImGui::CalcTextSize(result_text);
        ImVec2 scaled_text_size(base_text_size.x * result_text_scale, base_text_size.y * result_text_scale);

        float total_height = scaled_text_size.y + blank_space_height + button_size.y;

        ImGui::SetCursorPosY((popup_size.y - total_height) * 0.5f);
        ImGui::SetWindowFontScale(result_text_scale);
        ImGui::SetCursorPosX((popup_size.x - scaled_text_size.x) * 0.5f);
        ImGui::TextColored(is_black_turn ? ImVec4(0,0,0,1) : ImVec4(1,0,0,1), "%s", result_text);

        ImGui::SetWindowFontScale(button_font_scale);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + blank_space_height);
        ImGui::SetCursorPosX((popup_size.x - button_size.x) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.4f, 0.4f, 0.4f, 1.0f));
        if (ImGui::Button("PLAY AGAIN", button_size)) {
            game_over = false;
            game_started = false;
        }

        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopFont();
        ImGui::PopStyleColor(3);

        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
    }

    void drawMenu() {
        ImVec2 window_size = io.DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(window_size, ImGuiCond_Always);
        ImGui::Begin("Menu", nullptr,
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNav
        );

        float tile_w = window_size.x / 8.0f;
        float tile_h = window_size.y / 8.0f;
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                ImU32 color = (x + y) % 2 == 0 ? IM_COL32(249, 242, 235, 255) : IM_COL32(225, 189, 157, 255);
                ImVec2 top_left = ImVec2(x * tile_w, y * tile_h);
                ImVec2 bottom_right = ImVec2(top_left.x + tile_w, top_left.y + tile_h);
                draw_list->AddRectFilled(top_left, bottom_right, color);
            }
        }
        draw_list->AddRectFilled(ImVec2(0, 0), window_size, IM_COL32(255, 255, 255, 180));

        float title_scale = 0.6f;
        float subtitle_scale = 0.3f;
        float rules_scale = 0.15f;
        float button_scale = 0.3f;
        float padding = 20.0f;
        ImVec2 button_size(window_size.x * 0.4f, window_size.y * 0.12f);

        const char* title = "Checkers";
        const char* subtitle = "Rules:";
        const char* rules[] = {
            "1. Captures are not mandatory",
            "2. Only one capture is allowed per turn",
            "3. Back captures are allowed for all pawns",
            "4. Queen stops at the first empty tile after capture"
        };
        int rule_count = sizeof(rules) / sizeof(rules[0]);

        ImGui::PushFont(roboto);

        ImVec2 raw_title_size = ImGui::CalcTextSize(title);
        ImVec2 title_size(raw_title_size.x * title_scale, raw_title_size.y * title_scale);

        ImVec2 raw_subtitle_size = ImGui::CalcTextSize(subtitle);
        ImVec2 subtitle_size(raw_subtitle_size.x * subtitle_scale, raw_subtitle_size.y * subtitle_scale);

        float rule_line_height = ImGui::GetTextLineHeight() * rules_scale;
        float rules_block_height = rule_line_height * rule_count;

        ImVec2 button_scaled_size(button_size.x, button_size.y * button_scale);

        float total_height =
            title_size.y +
            padding +
            subtitle_size.y +
            padding +
            rules_block_height +
            padding +
            button_size.y;

        float start_y = (window_size.y - total_height) * 0.5f;

        ImGui::SetCursorPosY(start_y);
        ImGui::SetWindowFontScale(title_scale);
        ImGui::SetCursorPosX((window_size.x - title_size.x) * 0.5f);
        ImGui::TextColored(ImVec4(0,0,0,1), "%s", title);

        ImGui::SetWindowFontScale(subtitle_scale);
        ImGui::SetCursorPosY(start_y + title_size.y + padding);
        ImGui::SetCursorPosX((window_size.x - subtitle_size.x) * 0.5f);
        ImGui::TextColored(ImVec4(0,0,0,1), "%s", subtitle);

        ImGui::SetWindowFontScale(rules_scale);
        float max_rule_width = 0.0f;
        for (int i = 0; i < rule_count; ++i) {
            float w = ImGui::CalcTextSize(rules[i]).x;
            if (w > max_rule_width) max_rule_width = w;
        }

        float rule_block_start_x = (window_size.x - max_rule_width) * 0.5f;
        for (int i = 0; i < rule_count; ++i) {
            ImGui::SetCursorPosY(start_y + title_size.y + padding + subtitle_size.y + padding + i * rule_line_height);
            ImGui::SetCursorPosX(rule_block_start_x);
            ImGui::TextColored(ImVec4(0,0,0,1), "%s", rules[i]);
        }

        ImGui::SetWindowFontScale(button_scale);
        ImGui::SetCursorPosY(start_y + title_size.y + padding + subtitle_size.y + padding + rules_block_height + padding);
        ImGui::SetCursorPosX((window_size.x - button_size.x) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.4f, 0.4f, 0.4f, 1.0f));
        if (ImGui::Button("START", button_size)) {
            game_started = true;
            game_over = false;
            is_black_turn = true;
            board = Board();
        }

        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor(3);
        ImGui::PopFont();

        ImGui::End();
    }
};