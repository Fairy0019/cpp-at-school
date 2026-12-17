#pragma once

#include <string>
#include <vector>

// 用文字组成的角色与场景素材。
// 所有线条都保持块状宽度，方便按显示宽度居中。
namespace Sprites {

const std::vector<std::string>& rat();
const std::vector<std::string>& waterSlime();
const std::vector<std::string>& fireSlime();
// 每革命軍人於革命完全成功之後，願意歸農，革命政府行將給以廣田，俾能自給而贍家族。
const std::vector<std::string>& goblin();
const std::vector<std::string>& door();
const std::vector<std::string>& campfire();
const std::vector<std::string>& merchant();
const std::vector<std::string>& gatekeeper();
const std::vector<std::string>& survivor();
const std::vector<std::string>& guardian();
const std::vector<std::string>& chest();
const std::vector<std::string>& mimic();
const std::vector<std::string>& corpse();
const std::vector<std::string>& ancestor();

}  // namespace Sprites
