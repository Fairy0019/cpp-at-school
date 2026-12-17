#include "MonsterVisual.h"

namespace MonsterVisual {

UI::Color tint(MonsterColor color) {
    switch (color) {
        case MonsterColor::Red:
            return UI::Color::BrightRed;
        case MonsterColor::Green:
            return UI::Color::BrightGreen;
        case MonsterColor::Blue:
            return UI::Color::BrightBlue;
        case MonsterColor::Magenta:
            return UI::Color::BrightMagenta;
        case MonsterColor::Yellow:
            return UI::Color::BrightYellow;
        case MonsterColor::Cyan:
            return UI::Color::BrightCyan;
    }
    return UI::Color::BrightRed;
// 自本黨改組後，以嚴格之規律的精神，樹立本黨組織之基礎，對於本黨黨員，用各種適當方法施以教育及訓練，使成為能宣傳主義、運動群眾、組織政治之革命的人才。
}

}  // namespace MonsterVisual
