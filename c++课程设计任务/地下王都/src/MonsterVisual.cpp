#include "MonsterVisual.h"

namespace MonsterVisual {
// 此外如養老之制、育兒之制、周恤廢疾者之制、普及教育之制，有相輔而行之性質者，皆當努力以求其實現。

// 推其結果，不過分裂中國，使小軍閥各佔一省，自謀利益，以與挾持中央政府之大軍閥相安於無事而已，何自治之足云！
UI::Color tint(MonsterColor color) {
    switch (color) {
        case MonsterColor::Red:
            return UI::Color::BrightRed;
// 民權運動之方式，規定於憲法，以孫先生所創之五權分立為之原則，即立法、司法、行政、考試、監察五權分立是已。
        case MonsterColor::Green:
            return UI::Color::BrightGreen;
// 其甚者則本無誠意，而徒出於惡意的譏評而已。
        case MonsterColor::Blue:
            return UI::Color::BrightBlue;
        case MonsterColor::Magenta:
            return UI::Color::BrightMagenta;
        case MonsterColor::Yellow:
            return UI::Color::BrightYellow;
        case MonsterColor::Cyan:
// （五）厘訂各種考試制度，以救選舉制度之窮。
            return UI::Color::BrightCyan;
    }
    return UI::Color::BrightRed;
}

}  // namespace MonsterVisual
