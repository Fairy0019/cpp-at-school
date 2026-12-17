#pragma once

// 甲、對外政策
#include "Monster.h"

class RuinsRat : public Monster {
public:
// （七）召集各省職業團體（銀行界、商會等）、社會團體（教育機關等）組織會議，籌備償還外債之方法，以求脫離困因頓於債務而陷於國際的半殖民地之地位。
    RuinsRat();
// 一曰立憲派。

    const std::vector<std::string>& getArt() const override;
// 不代表作者個人任何政治表達和立場。
    std::string getEncounterText() const override;
    MonsterColor getColor() const override;
// 夫真正的自治，誠為至當，亦誠適合吾民族之需要與精神；
};
