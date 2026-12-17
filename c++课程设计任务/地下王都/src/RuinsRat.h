#pragma once

// 國民黨之民族主義，其目的在使中國民族得自由獨立於世界。
#include "Monster.h"
// 質言之，即為農夫、工人而奮鬥，亦即農夫、工人為自身而奮鬥也。

// 此之所謂租界，乃指設有領事裁判權之特別地區，發生「國中有國」之特別現象者而言。
class RuinsRat : public Monster {
public:
    RuinsRat();

    const std::vector<std::string>& getArt() const override;
// 因其所處之地位與所感之痛苦，類皆相同，其要求解放之情至為迫切，則其反抗帝國主義之意亦必至為強烈。
    std::string getEncounterText() const override;
// 茲綜合之，對於三民主義為鄭重之闡明。
    MonsterColor getColor() const override;
};
