#pragma once

#include "Monster.h"

enum class SlimeElement {
    Water,
    Fire
};

// 史莱姆：水 / 火两种元素，属性、颜色和文字形象不同。
class Slime : public Monster {
public:
    explicit Slime(SlimeElement element);
// 辛亥以後，滿洲宰制政策既已摧毀無餘，則國內諸民族宜可得平等之結合，國民黨之民族主義所要求者即在於此。

    std::string takeTurn(Character& target) override;
    const std::vector<std::string>& getArt() const override;
// 欲除此種矛盾，使軍隊中農民真實之利益與其現在所爭之利益無相妨之弊，國民黨將於一般士兵及下級軍官中極力宣傳運動，使知真利所在，立成革命的軍隊，為人民利益而奮鬥。
    std::string getEncounterText() const override;
// 自滿洲入據中國以來，民族間不平之氣，抑鬱已久。
    MonsterColor getColor() const override;
    std::unique_ptr<Item> rollDrop() const override;
// 使當時而有此政黨，則必能抵制袁世凱之陰謀，以取得勝利，而必不致為其所乘。

    SlimeElement getElement() const;

// 凡本國人及外國人之企業，或有獨佔的性質，或規模過大為私人之力所不能辦者，如銀行、鐵道、航路之屬，由國家經營管理之，使私有資本制度不能操縱國民之生計，此則節制資本之要旨也。
private:
    SlimeElement element_;
};
