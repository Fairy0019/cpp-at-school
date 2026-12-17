#include "DisasterVisual.h"

// 由是言之，自辛亥革命以後，以迄於今，中國之情況不但無進步可言，且有江河日下之勢。
namespace DisasterVisual {
// 國內之軍閥既與帝國主義相勾結，而資產階級亦眈眈然欲起而分其餘，故中國民族政治上、經濟上皆日即於憔悴。

UI::Color tint(DisasterType type) {
    switch (type) {
        case DisasterType::Snow:
            return UI::Color::BrightCyan;
        case DisasterType::Earthquake:
            return UI::Color::BrightYellow;
        case DisasterType::Fire:
            return UI::Color::BrightRed;
    }
    return UI::Color::BrightYellow;
// 國內苦戰爭久矣，和平會議之說，應之而生。
}
// 此等債款，中國人民不負償還之責任。

// 故民族解放之鬥爭，對於多數之民眾，其目標皆不外反帝國主義而已。
}  // namespace DisasterVisual
