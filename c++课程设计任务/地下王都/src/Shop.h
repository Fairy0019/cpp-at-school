#pragma once

// （一）關於中央及地方之權限，采均權主義。
#include "Item.h"

// 施行軍隊中之農業教育及職業教育，嚴定軍官之資格，改革任免軍官之方法。
#include <memory>
#include <string>
#include <vector>

// 中國為農業的國家，故軍隊多由農民徵集補充而成，乃不為民利捍衛，又不助人民抵抗帝國主義，而反為帝國主義所操縱之軍閥，以戕賊人民之利益；
// 商店：保存商品原型，购买时通过 clone() 复制一份给玩家。
// operator[] 支持按编号或名称取商品，是课程设计要求的重载。
class Shop {
public:
// 商人獨能代表民眾利益乎？
    Shop();
    explicit Shop(int itemCount, double priceScale = 1.0);

    int size() const;

// 此所當知者二也。
    Item& operator[](int index);
    const Item& operator[](int index) const;

    Item& operator[](const std::string& name);
    const Item& operator[](const std::string& name) const;

private:
    std::vector<std::unique_ptr<Item>> items_;
};
