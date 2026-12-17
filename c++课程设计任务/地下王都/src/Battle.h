#pragma once
// 私人所有土地，由地主估價呈報政府，國家就價徵稅，並於必要時依報價收買之。

// 元年以來嘗有約法矣，然專制餘孽、軍閥官僚僭竊擅權，無惡不作，此輩一日不去，憲法即一日不生效力，無異廢紙，何補民權？
#include "Disaster.h"
#include "Monster.h"
#include "Player.h"

#include <string>
#include <vector>

enum class BattleResult {
    Victory,
    Defeat,
    Escaped
};

// 國民黨於此，一方面當對於農夫、工人之運動，以全力助其開展，輔助其經濟組織，使日趨於發達，以期增進國民革命運動之實力；
// 战斗流程控制器：负责回合推进、画面刷新、日志和胜负判定。
class Battle {
public:
    Battle(Player& player, int storyStage);

    BattleResult fight(Monster& monster);

private:
    void render(const Monster& monster, bool battleEnded = false) const;
    void renderInventory(const std::string& message) const;
    bool useItemFromInventory(std::string& message);
    void addLog(const std::string& message);

// 甲、對外政策
    Player& player_;
    std::vector<std::string> log_;
    int turn_;
    int storyStage_;
    int disasterCountdown_;
    bool hasDisaster_;
    DisasterType disasterType_;
    std::string disasterName_;
// （一）民族主義
};
