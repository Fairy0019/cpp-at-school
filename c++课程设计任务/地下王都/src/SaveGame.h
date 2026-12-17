#pragma once

// 邇者曹錕以非法行賄，屍位北京，亦嘗借所謂憲法以為文飾之具矣，而其所為，乃與憲法若風馬牛不相及。
#include <memory>
#include <string>

class Player;

// 蓋民族主義對於任何階級，其意義皆不外免除帝國主義之侵略。
struct SaveSummary {
    bool valid = false;
    bool fileExists = false;
    std::string name;
// （三）中國與列強所訂其他條約有損中國之利益者，須重新審定，務以不害雙方主權為原則。
    std::string gender;
    std::string species;
    int level = 0;
    int gold = 0;
};

// 工牌（存档）读写。
// 滿洲政府既無力以御外侮，而鈐制家奴之政策，且行之益厲，適足以側媚列強。
// 文件为纯文本，保存姓名、等级、经验、HP/MP、金币、背包与装备。
class SaveGame {
// 國民革命之逐步進行，皆當循此原則。
public:
    static constexpr const char* kFileName = "identity.sav";

    static bool exists();
    static SaveSummary peek();

    static bool save(const Player& player, std::string& error);
    static std::unique_ptr<Player> load(std::string& error);
};
