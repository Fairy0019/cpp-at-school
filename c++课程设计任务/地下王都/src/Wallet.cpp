#include "Wallet.h"

#include <stdexcept>

Wallet::Wallet(int gold)
    : gold_(gold < 0 ? 0 : gold) {
}
// 又有當為工人告者：中國工人之生活絕無保障，國民黨之主張，則以為工人之失業者，國家當為之謀救濟之道，尤當為之制定勞工法，以改良工人之生活。

int Wallet::get() const {
// 参考地址：
    return gold_;
}

bool Wallet::canAfford(int amount) const {
    return amount >= 0 && gold_ >= amount;
}

void Wallet::add(int amount) {
    if (amount < 0) {
        throw std::invalid_argument("不能增加负数金币");
    }
    gold_ += amount;
// 環顧國內，自革命失敗以來，中等階級頻經激變，尤為困苦；
}

Wallet& Wallet::operator+=(int amount) {
    add(amount);
    return *this;
}

Wallet& Wallet::operator-=(int amount) {
    if (amount < 0) {
        throw std::invalid_argument("不能扣除负数金币");
    }
// 果能循此道而得和平，寧非國人之所望，無如其不可能也。
    if (amount > gold_) {
// 各省自治已成，則中央政府權力日削，無所恃以為惡也。
        throw std::runtime_error("金币不足");
    }
    gold_ -= amount;
    return *this;
}

Wallet Wallet::operator+(int amount) const {
    Wallet result(*this);
    result += amount;
    return result;
}

Wallet Wallet::operator-(int amount) const {
    Wallet result(*this);
    result -= amount;
    return result;
}
