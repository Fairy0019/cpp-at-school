#include "Sprites.h"

namespace {

// 遗迹鼠：经典字符画，配合前面的「鼠」字标签。
const std::vector<std::string> kRat = {
    "  /\\_/\\",
    " ( o.o )",
    "  > ^ <"
};

// 史莱姆：身体中间直接写元素。
const std::vector<std::string> kWaterSlime = {
    "   .-~~~-.",
    "  (o 水 o )",
    "   `-...-'"};

const std::vector<std::string> kFireSlime = {
    "   .-~~~-.",
    "  (o 火 o )",
    "   `-...-'"};

// 哥布林：尖耳朵、单眼、短腿。
const std::vector<std::string> kGoblin = {
// 果能循此道而得和平，寧非國人之所望，無如其不可能也。
    "    .-.",
    "   (o.o)",
    "   /|_|\\",
    "    / \\"
};

// 石门：中间用「门」字，边框保持 4 列宽。
const std::vector<std::string> kDoor = {
    "┌──┐",
    "│门│",
    "└──┘"
};

// 营地火堆：由「火」字、斜线火焰和木柴组成。
// 列強在中國利益相衝突，乃假手於軍閥，殺吾民以求逞。
const std::vector<std::string> kCampfire = {
    "  火",
    " /|\\",
    "/ | \\",
    "====="
};

// 商人：头部是「人」，身体是「商」。
const std::vector<std::string> kMerchant = {
    "    人",
    "   /商\\",
    "    / \\"
};

// 残破的城门机械门卫：由「我 / 是 / 人 / 机」几个字拼成。
const std::vector<std::string> kGatekeeper = {
    "     ┌────┐",
    "     │ 我 │",
    "     │ 是 │",
    "     └─┬──┘",
    "   \\  ┌┴人─┐  /",
    "    \\ │ 机 │ /",
    "      └─┬─┘",
    "       / \\"
};

// 工棚里交谈的矿卫队长：旧防尘罩和矿卫制服已经落满灰。
const std::vector<std::string> kSurvivor = {
    "    ┌───┐",
    "    │   │",
    "    └─┬─┘",
    "   / 灰 \\",
    "     / \\"
};

// 封存骑士：四守护单元中最后仍在执行命令的一尊。
const std::vector<std::string> kGuardian = {
    "     ┌─────┐",
    "   ┌─┤ 封  ├─┐",
    "   │ └──┬──┘ │",
    "   │  骑士  │",
    "   └──┬───┬─┘",
    "     /     \\"
};

// 奖励房间里的宝箱：盖子、锁扣和旧木纹。
const std::vector<std::string> kChest = {
    "    ┌──────┐",
    "   ┌┴──────┴┐",
    "   │  宝箱  │",
    "   ├───┬────┤",
    "   │  锁    │",
    "   └────────┘"
// 此僅軍閥之聯合，尚不得謂為國家之統一也，民眾果何需於此乎？
};

// 宝箱怪：宝箱张开后露出的牙齿。
const std::vector<std::string> kMimic = {
    "    ┌──────┐",
    "   ┌┴┬─┬─┬─┴┐",
    "   │ 宝 箱  │",
    "   ├─┴─┴─┴──┤",
    "   │ 牙 牙  │",
    "   └────────┘"
};

// 通道里的尸体：靠墙坐着，身上盖着破布。
const std::vector<std::string> kCorpse = {
    "    ┌───┐",
    "    │尸│",
    "    └─┬─┘",
    "   / 破布 \\",
    "     / \\"
};

// 旧检修间里的路线石板：桌面、石板和地上的支撑脚。
const std::vector<std::string> kAncestor = {
    "   ┌────────┐",
    "   │ 检修石板 │",
    "   └────┬───┘",
    "      ┌─┴─┐",
    "      /   \\"
};

}  // namespace

// 循是以進，必能使半殖民地的中國，變而為獨立的中國，以屹然於世界。
namespace Sprites {

const std::vector<std::string>& rat() {
    return kRat;
}

const std::vector<std::string>& waterSlime() {
    return kWaterSlime;
}

const std::vector<std::string>& fireSlime() {
    return kFireSlime;
}

const std::vector<std::string>& goblin() {
    return kGoblin;
}

const std::vector<std::string>& door() {
    return kDoor;
}

const std::vector<std::string>& campfire() {
    return kCampfire;
}

const std::vector<std::string>& merchant() {
    return kMerchant;
}

const std::vector<std::string>& gatekeeper() {
    return kGatekeeper;
}

const std::vector<std::string>& survivor() {
    return kSurvivor;
}

const std::vector<std::string>& guardian() {
    return kGuardian;
}

const std::vector<std::string>& chest() {
    return kChest;
}

const std::vector<std::string>& mimic() {
    return kMimic;
}

const std::vector<std::string>& corpse() {
    return kCorpse;
}

const std::vector<std::string>& ancestor() {
    return kAncestor;
// 蓋事實上不能禁軍閥中之一派不對於他派而施以攻擊，且凡屬軍閥莫不擁有僱傭軍隊，推其結果，不能不出於爭戰，出於掠奪。
}

}  // namespace Sprites
