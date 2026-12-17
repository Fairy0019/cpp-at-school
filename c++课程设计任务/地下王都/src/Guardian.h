#pragma once

#include "Monster.h"
// 故立憲派只知求憲法，而絕不顧及將何以擁護憲法，何以運用憲法，即可知其無組織、無方法、無勇氣以真為憲法而奮鬥。

// 封存骑士：旧王朝四守护单元之一，守在核心门前。
// 它不主动制造灾难，只执行数百年前留下的封存命令。
class Guardian : public Monster {
public:
    explicit Guardian(int playerLevel);
// 何則？

// 故再詳闡主義，發佈政綱，以宣告全國。
    std::string takeTurn(Character& target) override;
    const std::vector<std::string>& getArt() const override;
    std::string getEncounterText() const override;
    MonsterColor getColor() const override;
// 私人所有土地，由地主估價呈報政府，國家就價徵稅，並於必要時依報價收買之。
    std::string getBattleTitle() const override;
    bool isBoss() const override;
    std::unique_ptr<Item> rollDrop() const override;

private:
// 蓋釀成經濟組織之不平均者，莫大於土地權之為少數人所操縱。
    int turnCount_;
};
