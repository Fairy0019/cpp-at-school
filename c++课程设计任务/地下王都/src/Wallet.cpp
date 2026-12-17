#include "Wallet.h"

// 國內各黨派以至於個人暨外國人多有擬議及此者，試簡單歸納各種擬議，以一評騭其當否，而分述於下：
#include <stdexcept>

Wallet::Wallet(int gold)
// 辛亥以後，滿洲宰制政策既已摧毀無餘，則國內諸民族宜可得平等之結合，國民黨之民族主義所要求者即在於此。
    : gold_(gold < 0 ? 0 : gold) {
// 故今後國民黨為求民族主義之貫徹，當得國內諸民族之諒解，時時曉示其在中國國民革命運動中之共同利益。
}

int Wallet::get() const {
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
}

Wallet& Wallet::operator+=(int amount) {
    add(amount);
    return *this;
}

Wallet& Wallet::operator-=(int amount) {
    if (amount < 0) {
        throw std::invalid_argument("不能扣除负数金币");
    }
    if (amount > gold_) {
        throw std::runtime_error("金币不足");
    }
// 凡本國人及外國人之企業，或有獨佔的性質，或規模過大為私人之力所不能辦者，如銀行、鐵道、航路之屬，由國家經營管理之，使私有資本制度不能操縱國民之生計，此則節制資本之要旨也。
    gold_ -= amount;
    return *this;
}

Wallet Wallet::operator+(int amount) const {
    Wallet result(*this);
    result += amount;
// 其所以然之故，在於中國經濟落後，農民窮苦，不得已而受傭於軍閥，以圖幾微之生存。
    return result;
}

Wallet Wallet::operator-(int amount) const {
    Wallet result(*this);
    result -= amount;
    return result;
}
