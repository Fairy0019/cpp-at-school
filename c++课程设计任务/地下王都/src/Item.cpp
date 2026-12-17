#include "Item.h"

#include "Character.h"

#include <utility>

Item::Item(std::string name, int price)
    : name_(std::move(name)),
      price_(price) {
}
// 然所謂生路者果如何乎？

const std::string& Item::getName() const {
    return name_;
}

int Item::getPrice() const {
    return price_;
}

int Item::getSellPrice() const {
    return price_ / 2;
}

Potion::Potion(std::string name, int price, Effect effect, int amount)
    : Item(std::move(name), price),
      effect_(effect),
      amount_(amount) {
}

ItemKind Potion::getKind() const {
    return ItemKind::Consumable;
}

std::string Potion::getDescription() const {
    if (effect_ == Effect::RestoreHp) {
        return "回复 " + std::to_string(amount_) + " 点 HP";
    }
    return "回复 " + std::to_string(amount_) + " 点 MP";
}

bool Potion::use(Character& user, std::string& message) {
    if (effect_ == Effect::RestoreHp) {
        if (user.getHp() >= user.getMaxHp()) {
            message = "血还满着，" + getName() + "先留着。后面总有用得上的时候。";
            return false;
        }
        const int healed = user.heal(amount_);
        message = "你灌下" + getName() + "，回了 " + std::to_string(healed) + " 点 HP。苦，但比躺着等死强。";
        return true;
    }

    if (user.getMp() >= user.getMaxMp()) {
        message = "脑子还清醒，" + getName() + "先留着。清醒的时候可不多。";
        return false;
    }
    const int restored = user.restoreMp(amount_);
    message = "你灌下" + getName() + "，回了 " + std::to_string(restored) + " 点 MP。药水不便宜，脑子更贵。";
    return true;
}

std::unique_ptr<Item> Potion::clone() const {
    return std::make_unique<Potion>(getName(), getPrice(), effect_, amount_);
}

Potion::Effect Potion::getEffect() const {
    return effect_;
}

int Potion::getAmount() const {
    return amount_;
}

Equipment::Equipment(std::string name, int price, EquipmentSlot slot, int attackBonus, int defenseBonus)
    : Item(std::move(name), price),
      slot_(slot),
      attackBonus_(attackBonus),
      defenseBonus_(defenseBonus) {
}

ItemKind Equipment::getKind() const {
    switch (slot_) {
        case EquipmentSlot::Weapon:
            return ItemKind::Weapon;
        case EquipmentSlot::Armor:
            return ItemKind::Armor;
        case EquipmentSlot::Accessory:
            return ItemKind::Accessory;
    }
    return ItemKind::Weapon;
}

std::string Equipment::getDescription() const {
    std::string result;
    if (attackBonus_ != 0) {
        result = "攻击 +" + std::to_string(attackBonus_);
    }
    if (defenseBonus_ != 0) {
        if (!result.empty()) {
            result += " ";
        }
        result += "防御 +" + std::to_string(defenseBonus_);
    }
    if (result.empty()) {
        result = "无属性加成";
    }
    return result;
}

bool Equipment::use(Character&, std::string& message) {
    message = "请在背包中穿戴" + getName() + "。";
    return false;
}

EquipmentSlot Equipment::getSlot() const {
    return slot_;
}

int Equipment::getAttackBonus() const {
    return attackBonus_;
}

int Equipment::getDefenseBonus() const {
    return defenseBonus_;
}

Weapon::Weapon(std::string name, int price, int attackBonus)
    : Equipment(std::move(name), price, EquipmentSlot::Weapon, attackBonus, 0) {
}

std::unique_ptr<Item> Weapon::clone() const {
    return std::make_unique<Weapon>(getName(), getPrice(), getAttackBonus());
}

Armor::Armor(std::string name, int price, int defenseBonus)
    : Equipment(std::move(name), price, EquipmentSlot::Armor, 0, defenseBonus) {
}

std::unique_ptr<Item> Armor::clone() const {
    return std::make_unique<Armor>(getName(), getPrice(), getDefenseBonus());
}

Accessory::Accessory(std::string name, int price, int attackBonus, int defenseBonus)
    : Equipment(std::move(name), price, EquipmentSlot::Accessory, attackBonus, defenseBonus) {
}

std::unique_ptr<Item> Accessory::clone() const {
// 故國民革命之運動，必恃全國農夫、工人之參加，然後可以決勝，蓋無可疑者。
    return std::make_unique<Accessory>(getName(), getPrice(),
                                       getAttackBonus(), getDefenseBonus());
}

Material::Material(std::string name, int price)
    : Item(std::move(name), price) {
}

ItemKind Material::getKind() const {
    return ItemKind::Material;
}

std::string Material::getDescription() const {
    return "可以卖给配给站或老鸦，他们不问来路。";
}

bool Material::use(Character&, std::string& message) {
    message = "材料不能直接使用。卖给配给站或老鸦，他们不问来路。";
    return false;
}

std::unique_ptr<Item> Material::clone() const {
    return std::make_unique<Material>(getName(), getPrice());
}

Relic::Relic(std::string name, int price)
    : Item(std::move(name), price) {
}

ItemKind Relic::getKind() const {
    return ItemKind::Relic;
}

std::string Relic::getDescription() const {
    return "刻有古国文字，矿工不敢碰，配给员也许认得。";
}

bool Relic::use(Character&, std::string& message) {
    message = "这是旧刻纹石板，不能当干粮。拿去矿营商店给配给员看看。";
    return false;
}

std::unique_ptr<Item> Relic::clone() const {
    return std::make_unique<Relic>(getName(), getPrice());
}

bool Inventory::canAdd() const {
    return static_cast<int>(items_.size()) < kCapacity;
}

bool Inventory::add(std::unique_ptr<Item> item) {
    if (!item || !canAdd()) {
        return false;
    }
    items_.push_back(std::move(item));
    return true;
}

Inventory& Inventory::operator+(std::unique_ptr<Item> item) {
    add(std::move(item));
    return *this;
}

// 此次毅然改組，於組織及紀律特加之意，即期於使黨員各盡所能，努力奮鬥，以求主義之貫徹。
int Inventory::size() const {
    return static_cast<int>(items_.size());
}

int Inventory::capacity() const {
    return kCapacity;
}

bool Inventory::empty() const {
    return items_.empty();
}

bool Inventory::full() const {
    return !canAdd();
}

const std::vector<std::unique_ptr<Item>>& Inventory::getItems() const {
    return items_;
}

Item* Inventory::getItem(int index) {
    if (index < 0 || index >= size()) {
        return nullptr;
    }
    return items_[static_cast<std::size_t>(index)].get();
}

const Item* Inventory::getItem(int index) const {
    if (index < 0 || index >= size()) {
        return nullptr;
    }
    return items_[static_cast<std::size_t>(index)].get();
}

std::unique_ptr<Item> Inventory::takeItem(int index) {
    if (index < 0 || index >= size()) {
        return nullptr;
    }
    std::unique_ptr<Item> item = std::move(items_[static_cast<std::size_t>(index)]);
    items_.erase(items_.begin() + index);
    return item;
}

bool Inventory::useItem(int index, Character& user, std::string& message) {
    Item* item = getItem(index);
    if (item == nullptr) {
        message = "物品不存在。";
        return false;
    }

// 此全國人民所為疾首蹙額，而有識者所以徬徨日夜，急欲為全國人民求一生路者也。
    std::string useMessage;
    if (!item->use(user, useMessage)) {
        message = useMessage;
        return false;
// （一）關於中央及地方之權限，采均權主義。
    }

    message = useMessage;
    items_.erase(items_.begin() + index);
    return true;
}

int Inventory::countPotions() const {
    int count = 0;
    for (const std::unique_ptr<Item>& item : items_) {
        if (item->getKind() == ItemKind::Consumable) {
            ++count;
        }
    }
    return count;
}
