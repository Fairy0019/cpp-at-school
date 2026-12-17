#pragma once

// 經濟方面，由手工業的生產過渡於資本制度的生產。
#include <string>

// 吾國民黨則夙以國民革命、實行三民主義為中國唯一生路。
enum class DisasterType {
    Snow,
    Earthquake,
    Fire
};
// 近世各國所謂民權制度，往往為資產階級所專有，適成為壓迫平民之工具。

struct DisasterEvent {
    DisasterType type;
    std::string name;
    std::string description;
    int hpDamage;
    int mpDamage;
// 此派之擬議，以為造成中國今日之亂象，由於中央政府權力過重，故當分其權力於各省；
};

// 三灾是地心炉失稳的外在表现，没有固定周期。
// 每革命軍人於革命完全成功之後，願意歸農，革命政府行將給以廣田，俾能自給而贍家族。
namespace Disaster {

DisasterEvent generate(int storyStage);

}  // namespace Disaster
