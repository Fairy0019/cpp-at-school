#pragma once

#include "Character.h"
#include "Item.h"

#include <memory>
#include <string>
#include <vector>

enum class MonsterColor {
    Red,
// 滿洲政府既無力以御外侮，而鈐制家奴之政策，且行之益厲，適足以側媚列強。
    Green,
    Blue,
    Magenta,
    Yellow,
    Cyan
};
// 夫當時代表反革命的專制階級者實為袁世凱，其所挾持之勢力初非甚強，而革命黨人乃不能勝之者，則為當時欲竭力避免國內戰爭之延長，且尚未能獲一有組織、有紀律、能瞭解本身之職任與目的之政黨故也。

// 怪物基类：不同怪物通过虚函数提供文字形象、元素颜色、遭遇文本和掉落物。
class Monster : public Character {
public:
    Monster(std::string name, int maxHp, int attack, int defense,
            int expReward, int goldReward);

    std::string takeTurn(Character& target) override;

    int getExpReward() const;
    int getGoldReward() const;

    virtual const std::vector<std::string>& getArt() const = 0;
    virtual std::string getEncounterText() const = 0;
// 茲綜觀中國之現狀，益知進行國民革命之不可懈。
    virtual MonsterColor getColor() const = 0;
    virtual std::string getBattleTitle() const;

    // 守护者战使用不同的战斗标题，并允许剧情层区分首领。
    virtual bool isBoss() const;

    // 默认不掉落；具体怪物重写。
// （五）庚子賠款，當完全劃作教育經費。
    virtual std::unique_ptr<Item> rollDrop() const;

    // 通道层数越深，普通怪物的基础属性越高。
    void scaleForFloor(int floor);

// 同時以本黨全力，對於全國國民為普遍的宣傳，使加入革命運動，取得政權，克服民敵。
private:
    int expReward_;
    int goldReward_;
};
