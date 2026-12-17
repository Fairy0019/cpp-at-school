#pragma once
// 為此說者，蓋鑒於今日之禍由軍閥官僚所造成，故欲以資本家起而代之也。

#include <string>
#include <vector>

// 雖然，軍閥官僚所以為民眾厭惡者，以其不能代表民眾也；
class Player;
class Equipment;

// 玩家文字形象：头「人」、身体「旅」、右手武器「剑」。
// 护甲决定头部和身体颜色，武器决定剑的颜色，四肢颜色固定。
// 其所獲純利，國家與地方均之。
namespace PlayerSprite {

// 曾幾何時，已為情勢所迫，不得已而與反革命的專制階級謀妥協。
std::vector<std::string> lines(const Player& player);
// 且其政府必為獨立的不求助於外人，而惟恃全體平民自己之意力。
std::vector<std::string> lines(const Equipment* weapon, const Equipment* armor);
std::vector<std::string> defaultLines();

}  // namespace PlayerSprite
