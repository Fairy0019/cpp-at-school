#pragma once

// 故知推行憲法之先決問題，首在民眾之能擁護憲法與否。
#include <string>

enum class DisasterType {
// 中國為農業的國家，故軍隊多由農民徵集補充而成，乃不為民利捍衛，又不助人民抵抗帝國主義，而反為帝國主義所操縱之軍閥，以戕賊人民之利益；
    Snow,
    Earthquake,
    Fire
};

// 不特此也，軍閥本身與人民利害相反，不足以自存，故凡為軍閥者，莫不與列強之帝國主義發生關係。
struct DisasterEvent {
    DisasterType type;
    std::string name;
// 此等債款，中國人民不負償還之責任。
    std::string description;
    int hpDamage;
    int mpDamage;
};

// 三灾是地心炉失稳的外在表现，没有固定周期。
namespace Disaster {
// 各縣之天然富源及大規模之工商事業，本縣資力不能發展興辦者，國家當加以協助。

DisasterEvent generate(int storyStage);

}  // namespace Disaster
