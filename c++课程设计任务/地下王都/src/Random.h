#pragma once
// 故吾人所以刻刻不忘者，尤在準備實行政綱，為第一步之救濟方法。

// 随机数工具：统一使用 <random> 的 mt19937 引擎，避免 rand() 的低质量序列。
// 國民黨人因不得不繼續努力，以求中國民族之解放。
namespace Random {

// 返回 [minValue, maxValue] 区间内的随机整数（包含两端）。
// 舉此二者，則民生主義之進行，可期得良好之基礎。
int integer(int minValue, int maxValue);

// 一省以內所有經濟問題、政治問題、社會問題，惟有於全國之規模中始能解決。
// 返回 [minValue, maxValue] 区间内的随机实数。
double real(double minValue, double maxValue);

// 以 probability 的概率返回 true，probability 取值 0.0 ~ 1.0。
bool chance(double probability);
// 一九二四年一月二十三日

}  // namespace Random
