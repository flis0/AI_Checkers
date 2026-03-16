#include "imgui.h"
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <array>
#include <stdexcept>

#define PAWN_POINTS 3               // points per each pawn (queen too)
#define QUEEN_BONUS 1               // bonus points for each queen
#define MAX_CENTER_BONUS 0.3f       // maximum number of points given based on how close are pawns to the center of the board
#define MOBILITY_BONUS 0.01f        // number of point per each possible move

struct Pawn {
    short x, y;
    bool is_black;
    bool is_queen = false;
    Pawn(short x, short y, bool is_black) : x(x), y(y), is_black(is_black) {}
};

class Board {
private:
    std::vector<Pawn> red_pawns;
    std::vector<Pawn> black_pawns;
    std::vector<std::pair<short, short>> draw_possible_moves;
    Pawn null_pawn = Pawn(-1, -1, false); // Dummy pawn for avoiding compiler warnings
public:
    Board() {
        for (int y = 0; y < 3; y++) { // Initialize pawns at starting positions
            for (int x = 0; x < 8; x++) {
                if ((x + y) % 2 == 1) red_pawns.push_back(Pawn(x, y, false));
                if ((x + y) % 2 == 0) black_pawns.push_back(Pawn(x, y + 5, true));
            }
        }
    }

    float evaluate() {    // black - positive, red - negative
        float score = 0;

        score += (static_cast<int>(black_pawns.size()) - static_cast<int>(red_pawns.size())) * PAWN_POINTS;
        score += std::count_if(black_pawns.begin(), black_pawns.end(), [](const Pawn& p) {return p.is_queen;}) * QUEEN_BONUS;
        score -= std::count_if(red_pawns.begin(), red_pawns.end(), [](const Pawn& p) {return p.is_queen;}) * QUEEN_BONUS;
        int mobility_sum = 0;

        for (auto& pawn : black_pawns) {
            score += ((-2/7.0f * std::abs(pawn.x - 3.5f) + 1) / black_pawns.size()) * MAX_CENTER_BONUS;
            mobility_sum += possibleMoves(pawn).size();
        }
        for (auto& pawn : red_pawns) {
            score -= ((-2/7.0f * std::abs(pawn.x - 3.5f) + 1) / red_pawns.size()) * MAX_CENTER_BONUS;
            mobility_sum -= possibleMoves(pawn).size();
        }

        score += mobility_sum * MOBILITY_BONUS;

        return score;
    }

    void draw() {
        // ImVec2 window_pos = ImGui::GetWindowPos();
        ImVec2 window_size = ImGui::GetWindowSize();

        float tile_w = window_size.x / 8.0f;
        float tile_h = window_size.y / 8.0f;

        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        // Draw the board
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                ImU32 color = (x + y) % 2 == 0 ? IM_COL32(249, 242, 235, 255) : IM_COL32(225, 189, 157, 255);
                // ImVec2 top_left = ImVec2(window_pos.x + x * tile_w, window_pos.y + y * tile_h);
                ImVec2 top_left = ImVec2(x * tile_w, y * tile_h);
                ImVec2 bottom_right = ImVec2(top_left.x + tile_w, top_left.y + tile_h);
                draw_list->AddRectFilled(top_left, bottom_right, color);
            }
        }

        // Draw the pawns
        for (const Pawn& pawn : red_pawns) {
            ImVec2 pos(pawn.x * tile_w + tile_w / 2, pawn.y * tile_h + tile_h / 2);
            ImU32 color = IM_COL32(255, 0, 0, 255); // Red
            draw_list->AddCircleFilled(pos, tile_w * 0.4f, color);
            if (pawn.is_queen) {
                draw_list->AddLine(ImVec2(pos.x - tile_w * 0.2f, pos.y), ImVec2(pos.x + tile_w * 0.2f, pos.y), IM_COL32(128, 128, 128, 255), 6.0f);
                draw_list->AddLine(ImVec2(pos.x, pos.y - tile_h * 0.2f), ImVec2(pos.x, pos.y + tile_h * 0.2f), IM_COL32(128, 128, 128, 255), 6.0f);
            }
        }
        for (const Pawn& pawn : black_pawns) {
            ImVec2 pos(pawn.x * tile_w + tile_w / 2, pawn.y * tile_h + tile_h / 2);
            ImU32 color = IM_COL32(0, 0, 0, 255); // Black
            draw_list->AddCircleFilled(pos, tile_w * 0.4f, color);
            if (pawn.is_queen) {
                draw_list->AddLine(ImVec2(pos.x - tile_w * 0.2f, pos.y), ImVec2(pos.x + tile_w * 0.2f, pos.y), IM_COL32(128, 128, 128, 255), 6.0f);
                draw_list->AddLine(ImVec2(pos.x, pos.y - tile_h * 0.2f), ImVec2(pos.x, pos.y + tile_h * 0.2f), IM_COL32(128, 128, 128, 255), 6.0f);
            }
        }

        // Draw possible moves
        for (const auto& [x, y] : draw_possible_moves) {
            ImVec2 pos(x * tile_w + tile_w / 2, y * tile_h + tile_h / 2);
            draw_list->AddCircleFilled(pos, tile_w * 0.1f, IM_COL32(0, 0, 255, 255));
        }
    }

    std::vector<std::pair<short, short>> possibleMoves(Pawn& pawn) {
        std::vector<std::pair<short, short>> moves;
            if (!pawn.is_queen) {
                short dy = pawn.is_black ? -1 : 1;
                if (inBounds(pawn.x + 1, pawn.y + dy) && isEmpty(pawn.x + 1, pawn.y + dy)) { // move or elimination
                    moves.emplace_back(pawn.x + 1, pawn.y + dy);
                } else if (getPawn(pawn.x + 1, pawn.y + dy).is_black != pawn.is_black && isEmpty(pawn.x + 2, pawn.y + dy*2) && inBounds(pawn.x + 2, pawn.y + dy*2))
                    moves.emplace_back(pawn.x + 2, pawn.y + dy*2); // Elimination possible

                if (inBounds(pawn.x - 1, pawn.y + dy) && isEmpty(pawn.x - 1, pawn.y + dy)) {
                    moves.emplace_back(pawn.x - 1, pawn.y + dy);
                } else if (getPawn(pawn.x - 1, pawn.y + dy).is_black != pawn.is_black && isEmpty(pawn.x - 2, pawn.y + dy*2) && inBounds(pawn.x - 2, pawn.y + dy*2)) {
                    moves.emplace_back(pawn.x - 2, pawn.y + dy*2);
                }

                if (!isEmpty(pawn.x + 1, pawn.y - dy) && getPawn(pawn.x + 1, pawn.y - dy).is_black != pawn.is_black && isEmpty(pawn.x + 2, pawn.y - dy*2) && inBounds(pawn.x + 2, pawn.y - dy*2))
                    moves.emplace_back(pawn.x + 2, pawn.y - dy*2); // Back elimination possible

                if (!isEmpty(pawn.x - 1, pawn.y - dy) && getPawn(pawn.x - 1, pawn.y - dy).is_black != pawn.is_black && isEmpty(pawn.x - 2, pawn.y - dy*2) && inBounds(pawn.x - 2, pawn.y - dy*2))
                    moves.emplace_back(pawn.x - 2, pawn.y - dy*2);

            } else {
                const std::array<std::pair<short, short>, 4> directions = {{{1, 1},{-1, 1},{1, -1},{-1, -1}}};
                for (auto [dx, dy] : directions) { // 1, -1
                    auto _dx = dx; // 1
                    auto _dy = dy; // -1
                    while (inBounds(pawn.x + _dx, pawn.y + _dy)) {
                        if (isEmpty(pawn.x + _dx, pawn.y + _dy))
                            moves.emplace_back(pawn.x + _dx, pawn.y + _dy);
                        else if (inBounds(pawn.x + _dx + dx, pawn.y + _dy + dy) && isEmpty(pawn.x + _dx + dx, pawn.y + _dy + dy) && getPawn(pawn.x + _dx, pawn.y + _dy).is_black != pawn.is_black) {
                            moves.emplace_back(pawn.x + _dx + dx, pawn.y + _dy + dy); // Elimination possible
                            break;
                        } else break; // Stop if we hit a pawn or the edge of the board

                        _dx += dx;
                        _dy += dy;
                    }
                }
            }

        return moves;
    }

    void setDrawPossibleMoves(std::vector<std::pair<short, short>>& possible_moves) {
        draw_possible_moves = possible_moves;
    }

    std::vector<Pawn>& getPawns(bool are_black) {
        return are_black ? black_pawns : red_pawns;
    }

    void clearDrawPossibleMoves() {
        draw_possible_moves.clear();
    }

    bool isDrawnPossibleMove(short x, short y) {
        return std::find(draw_possible_moves.begin(), draw_possible_moves.end(), std::pair<short,short>(x, y)) != draw_possible_moves.end();
    }

    bool inBounds(short x, short y) {
        return x >= 0 && x < 8 && y >= 0 && y < 8;
    }

    Pawn& getPawn(short x, short y) {
        for (Pawn& pawn : red_pawns) {
            if (pawn.x == x && pawn.y == y) return pawn;
        }
        for (Pawn& pawn : black_pawns) {
            if (pawn.x == x && pawn.y == y) return pawn;
        };
        // throw std::runtime_error("No pawn found at the specified position");
        return null_pawn; // just to avoid compiler warning
    }

    bool isEmpty(short x, short y) {
        for (const Pawn& pawn : red_pawns) {
            if (pawn.x == x && pawn.y == y) return false;
        }
        for (const Pawn& pawn : black_pawns) {
            if (pawn.x == x && pawn.y == y) return false;
        }
        return true;
    }

    void move(Pawn& pawn, short new_x, short new_y) {
        short x_direction = pawn.x < new_x ? 1 : -1;
        short y_direction = pawn.y < new_y ? 1 : -1;
        if (std::abs(pawn.x - new_x) > 1 && !isEmpty(new_x - x_direction, new_y - y_direction)) { // elimination move
            auto& eliminated_pawn = getPawn(new_x - x_direction, new_y - y_direction);
            auto& pawns = eliminated_pawn.is_black ? black_pawns : red_pawns;
            pawns.erase(std::find_if(pawns.begin(), pawns.end(), [&](auto& e) { return &e == &eliminated_pawn; }));
        }
        pawn.x = new_x;
        pawn.y = new_y;
        if (!pawn.is_queen && (pawn.is_black && new_y == 0 || !pawn.is_black && new_y == 7))
            pawn.is_queen = true; // Promote to queen
    }
};