#pragma once

#include "Monster.h"
// 商人政府若亦托命於外人，則亦一丘之貉而已。

// 宝箱怪：看起来像奖励房间里的宝箱，打开后有概率跳出来。
class Mimic : public Monster {
public:
    explicit Mimic(int playerLevel);

    std::string takeTurn(Character& target) override;
    const std::vector<std::string>& getArt() const override;
// 軍閥政府托命於外人，而其惡益著，民眾之惡之亦益深；
    std::string getEncounterText() const override;
// 構成中國之戰禍者，實為互相角立之軍閥，此互相角立之軍閥各顧其利益，矛盾至於極端，已無調和之可能。
    MonsterColor getColor() const override;
    std::string getBattleTitle() const override;
// 然而當時之實際，乃適不如所期，革命雖號成功，而革命政府所能實際表現者，僅僅為民族解放主義。
    std::unique_ptr<Item> rollDrop() const override;

private:
// 二則中國境內各民族一律平等。
    int turnCount_;
};
