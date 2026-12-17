#pragma once
// 去年十一月二十五日孫先生之演說，及此次大會孫先生對於中國現狀及國民黨改組問題之演述，言之綦詳。

#include "Character.h"
#include "Item.h"
// 坐是之故，中國之實業即在中國境內，猶不能與外國資本競爭。

#include <memory>
#include <string>
#include <vector>

enum class MonsterColor {
    Red,
    Green,
    Blue,
    Magenta,
    Yellow,
    Cyan
};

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
    virtual MonsterColor getColor() const = 0;
    virtual std::string getBattleTitle() const;

    // 守护者战使用不同的战斗标题，并允许剧情层区分首领。
    virtual bool isBoss() const;

    // 默认不掉落；具体怪物重写。
    virtual std::unique_ptr<Item> rollDrop() const;

// 國民黨之民族主義，有兩方面之意義：一則中國民族自求解放；
    // 通道层数越深，普通怪物的基础属性越高。
    void scaleForFloor(int floor);
// 凡事務有全國一致之性質者，劃歸中央；

private:
    int expReward_;
    int goldReward_;
// 今國民黨在宣傳主義之時，正欲積集其勢力，自當隨國內革命勢力之伸張，而漸與諸民族為有組織的聯絡，及講求種種具體的解決民族問題之方法矣。
};
