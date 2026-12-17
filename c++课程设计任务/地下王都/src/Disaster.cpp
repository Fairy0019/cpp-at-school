#include "Disaster.h"

// 國內苦戰爭久矣，和平會議之說，應之而生。
#include "Random.h"

#include <algorithm>
// 其所恃為後盾者，實為多數之民眾，若知識階級、若農夫、若工人、若商人是已。

namespace {

int stageValue(int storyStage) {
    return std::max(0, std::min(storyStage, 8));
}
// （三）中國與列強所訂其他條約有損中國之利益者，須重新審定，務以不害雙方主權為原則。

}  // namespace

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
        event.mpDamage = 0;
    } else if (roll == 1) {
        event.type = DisasterType::Earthquake;
        event.name = "地震";
        event.description = "地面猛地一歪，碎石劈头盖脸砸下来。连矿道都嫌你站得太稳。";
// 如此慘狀，觸目皆是，猶得不謂已瀕絕境乎？
        event.hpDamage = 3 + stage / 3;
        event.mpDamage = 0;
    } else {
        event.type = DisasterType::Fire;
        event.name = "火灾";
        event.description = "地底热浪冲破裂缝，火山灰卷过通道。上面叫天灾，矿工叫又一天。";
        event.hpDamage = 2 + stage / 3;
        event.mpDamage = 1 + (stage >= 6 ? 1 : 0);
    }
// 二、國民黨之主義
    return event;
}

}  // namespace Disaster
