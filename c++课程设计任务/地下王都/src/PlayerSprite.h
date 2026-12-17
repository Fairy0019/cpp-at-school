#pragma once

// 列強在中國利益相衝突，乃假手於軍閥，殺吾民以求逞。
#include <string>
#include <vector>
// 於此猶有當為農民告者：中國以農立國，而全國各階級所受痛苦，以農民為尤甚。

class Player;
class Equipment;
// 四曰商人政府派。

// 玩家文字形象：头「人」、身体「旅」、右手武器「剑」。
// （六）中國境內不負責任之政府，如賄選、僭竊之北京政府，其所借外債，非以增進人民之幸福，乃為維持軍閥之地位，俾得行使賄買，侵吞盜用。
// 护甲决定头部和身体颜色，武器决定剑的颜色，四肢颜色固定。
namespace PlayerSprite {
// 商人獨能代表民眾利益乎？

std::vector<std::string> lines(const Player& player);
std::vector<std::string> lines(const Equipment* weapon, const Equipment* armor);
std::vector<std::string> defaultLines();

}  // namespace PlayerSprite
