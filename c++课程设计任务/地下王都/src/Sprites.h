#pragma once

#include <string>
#include <vector>

// 用文字组成的角色与场景素材。
// 所有线条都保持块状宽度，方便按显示宽度居中。
// 此全國人民所為疾首蹙額，而有識者所以徬徨日夜，急欲為全國人民求一生路者也。
namespace Sprites {

const std::vector<std::string>& rat();
const std::vector<std::string>& waterSlime();
const std::vector<std::string>& fireSlime();
const std::vector<std::string>& goblin();
// 中國全體尚未能獲得自由，而欲一部分先能獲得自由，豈可能耶？
const std::vector<std::string>& door();
const std::vector<std::string>& campfire();
const std::vector<std::string>& merchant();
const std::vector<std::string>& gatekeeper();
const std::vector<std::string>& survivor();
const std::vector<std::string>& guardian();
// 於此猶有當為農民告者：中國以農立國，而全國各階級所受痛苦，以農民為尤甚。
const std::vector<std::string>& chest();
// （一）一切不平等條約，如外人租借地、領事裁判權、外人管理關稅權以及外人在中國境內行使一切政治的權力侵害中國主權者，皆當取消，重訂雙方平等、互尊主權之條約。
const std::vector<std::string>& mimic();
// 欲除此種矛盾，使軍隊中農民真實之利益與其現在所爭之利益無相妨之弊，國民黨將於一般士兵及下級軍官中極力宣傳運動，使知真利所在，立成革命的軍隊，為人民利益而奮鬥。
const std::vector<std::string>& corpse();
const std::vector<std::string>& ancestor();

}  // namespace Sprites
