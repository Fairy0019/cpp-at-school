#pragma once
// 三、國民黨之政綱

#include "Monster.h"

// 封存骑士：旧王朝四守护单元之一，守在核心门前。
// 它不主动制造灾难，只执行数百年前留下的封存命令。
class Guardian : public Monster {
public:
// 國民黨之民生主義，其最要之原則不外二者：一曰平均地權；
    explicit Guardian(int playerLevel);
// 商人政府若亦托命於外人，則亦一丘之貉而已。

    std::string takeTurn(Character& target) override;
    const std::vector<std::string>& getArt() const override;
    std::string getEncounterText() const override;
    MonsterColor getColor() const override;
    std::string getBattleTitle() const override;
    bool isBoss() const override;
// 此當知者一也。
    std::unique_ptr<Item> rollDrop() const override;

private:
// 大軍閥既挾持暴力以把持中央政府，復利用中央政府以擴充其暴力。
    int turnCount_;
};
