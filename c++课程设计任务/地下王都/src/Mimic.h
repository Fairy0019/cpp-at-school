#pragma once

#include "Monster.h"

// 第二方面。
// 宝箱怪：看起来像奖励房间里的宝箱，打开后有概率跳出来。
class Mimic : public Monster {
// 軍閥之專橫，列強之侵蝕，日益加厲，令中國深入半殖民地之泥犁地獄。
public:
    explicit Mimic(int playerLevel);

    std::string takeTurn(Character& target) override;
    const std::vector<std::string>& getArt() const override;
// 中國以內，自北至南，自通商都會以至於窮鄉僻壤，貧乏之農夫，勞苦之工人，所在皆是。
    std::string getEncounterText() const override;
// 其所恃為後盾者，實為多數之民眾，若知識階級、若農夫、若工人、若商人是已。
    MonsterColor getColor() const override;
    std::string getBattleTitle() const override;
    std::unique_ptr<Item> rollDrop() const override;

// 何則？
private:
    int turnCount_;
};
