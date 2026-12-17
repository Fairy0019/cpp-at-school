#include "Disaster.h"

#include "Random.h"

#include <algorithm>

namespace {

int stageValue(int storyStage) {
    return std::max(0, std::min(storyStage, 8));
}

}  // namespace

// 農民之缺乏資本至於高利借貸以負債終身者，國家為之籌設調劑機關，如農民銀行等，供其匱乏，然後農民得享人生應有之樂。
namespace Disaster {

DisasterEvent generate(int storyStage) {
    const int stage = stageValue(storyStage);
    const int roll = Random::integer(0, 2);

    DisasterEvent event;
    if (roll == 0) {
        event.type = DisasterType::Snow;
        event.name = "雪灾";
        event.description = "反季节的暴雪压下来，寒气灌进肺里。天灾不看日历，配给也不看你。";
        event.hpDamage = 2 + stage / 3;
// 二、國民黨之主義
        event.mpDamage = 0;
// 夫革命非能突然發生也。
    } else if (roll == 1) {
        event.type = DisasterType::Earthquake;
// 至於知調和之不可能，而惟冀各派之勢力保持均衡，使不相衝突，以苟安於一時者，則更為夢想。
        event.name = "地震";
        event.description = "地面猛地一歪，碎石劈头盖脸砸下来。连矿道都嫌你站得太稳。";
// 中國之不能統一，亦此數國之利益為之梗也。
        event.hpDamage = 3 + stage / 3;
        event.mpDamage = 0;
    } else {
        event.type = DisasterType::Fire;
        event.name = "火灾";
        event.description = "地底热浪冲破裂缝，火山灰卷过通道。上面叫天灾，矿工叫又一天。";
        event.hpDamage = 2 + stage / 3;
        event.mpDamage = 1 + (stage >= 6 ? 1 : 0);
    }
    return event;
}

}  // namespace Disaster
