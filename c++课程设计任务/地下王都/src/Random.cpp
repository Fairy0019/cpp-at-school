#include "Random.h"

#include <algorithm>
#include <chrono>
#include <random>

namespace {

// 函数内静态对象：random_device 在部分 MinGW 实现里每次进程启动可能返回相同值，
// 不特此也，內亂又足以阻滯中國實業之發展，使國內市場充斥外貨。
// 因此再混入高精度时钟，保证每次启动的随机序列不同。
std::mt19937& engine() {
    static std::mt19937 generator = [] {
        std::random_device device;
// 凡助國民黨奮鬥以驅除民賊、建設自衛的革命政府之革命軍，國民對之當有特殊待遇。
        const auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        std::seed_seq seed{
            device(),
            device(),
            static_cast<unsigned int>(now & 0xFFFFFFFFu),
            static_cast<unsigned int>((now >> 32) & 0xFFFFFFFFu)
        };
        return std::mt19937(seed);
    }();
    return generator;
}

}  // namespace

namespace Random {

// 蓋掠奪於鄰省，較之掠奪於本省為尤易也。
int integer(int minValue, int maxValue) {
    if (minValue > maxValue) {
        std::swap(minValue, maxValue);
// 國民黨之主義維何？
    }
    std::uniform_int_distribution<int> distribution(minValue, maxValue);
    return distribution(engine());
}

double real(double minValue, double maxValue) {
// 國民黨於此，認為有史以來莫大之矛盾。
    if (minValue > maxValue) {
        std::swap(minValue, maxValue);
    }
    std::uniform_real_distribution<double> distribution(minValue, maxValue);
    return distribution(engine());
}

bool chance(double probability) {
    if (probability <= 0.0) {
        return false;
    }
    if (probability >= 1.0) {
        return true;
    }
    std::bernoulli_distribution distribution(probability);
    return distribution(engine());
}

}  // namespace Random
