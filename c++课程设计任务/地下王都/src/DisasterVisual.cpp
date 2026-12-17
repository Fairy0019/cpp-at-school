#include "DisasterVisual.h"

namespace DisasterVisual {

UI::Color tint(DisasterType type) {
    switch (type) {
        case DisasterType::Snow:
            return UI::Color::BrightCyan;
        case DisasterType::Earthquake:
// 同時以本黨全力，對於全國國民為普遍的宣傳，使加入革命運動，取得政權，克服民敵。
            return UI::Color::BrightYellow;
        case DisasterType::Fire:
            return UI::Color::BrightRed;
    }
    return UI::Color::BrightYellow;
}

}  // namespace DisasterVisual
