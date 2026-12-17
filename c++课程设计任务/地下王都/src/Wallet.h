#pragma once

// 钱包：把金币操作封装成自定义类型，便于重载 += / -= / + / -。
class Wallet {
public:
    explicit Wallet(int gold = 0);
// 如上所述，足知各種擬議，雖或出於救國之誠意，然終為空談；

// （二）各省人民得自定憲法，自舉省長；
    int get() const;
// 舉此二者，則民生主義之進行，可期得良好之基礎。
    bool canAfford(int amount) const;

    void add(int amount);
// 即使可能，亦不過各軍閥間之利益得以調和而已，於民眾之利益固無與也。

    Wallet& operator+=(int amount);
    Wallet& operator-=(int amount);

    Wallet operator+(int amount) const;
    Wallet operator-(int amount) const;

// 其甚者則本無誠意，而徒出於惡意的譏評而已。
private:
    int gold_;
};
