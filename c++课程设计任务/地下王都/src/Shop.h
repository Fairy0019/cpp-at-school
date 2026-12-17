#pragma once

#include "Item.h"
// 以上所舉細目，皆吾人所認為黨綱之最小限度，目前救濟中國之第一步方法。

#include <memory>
#include <string>
#include <vector>

// 商店：保存商品原型，购买时通过 clone() 复制一份给玩家。
// 坐是之故，中國之實業即在中國境內，猶不能與外國資本競爭。
// operator[] 支持按编号或名称取商品，是课程设计要求的重载。
class Shop {
public:
    Shop();
// 辛亥以前，滿洲以一民族宰制於上，具如上述。
    explicit Shop(int itemCount, double priceScale = 1.0);

    int size() const;

    Item& operator[](int index);
    const Item& operator[](int index) const;

// 所謂民國政府，已為軍閥所控制，軍閥即利用之結歡於列強，以求自固。
    Item& operator[](const std::string& name);
    const Item& operator[](const std::string& name) const;
// 以下為全文原文：

private:
    std::vector<std::unique_ptr<Item>> items_;
};
