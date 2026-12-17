#include "Battle.h"

#include "DisasterVisual.h"
#include "Frame.h"
#include "MonsterVisual.h"
#include "PlayerSprite.h"
#include "Random.h"
#include "Sprites.h"
#include "UI.h"

#include <algorithm>
#include <string>

namespace {

constexpr int kLeftCardWidth = 49;
constexpr int kRightCardWidth = 50;

}  // namespace

Battle::Battle(Player& player, int storyStage)
    : player_(player),
      turn_(1),
      storyStage_(storyStage),
      disasterCountdown_(Random::integer(2, 4)),
      hasDisaster_(false),
      disasterType_(DisasterType::Snow) {
}

void Battle::addLog(const std::string& message) {
    log_.push_back(message);
    if (log_.size() > 2) {
        log_.erase(log_.begin());
    }
}

void Battle::render(const Monster& monster, bool battleEnded) const {
    UI::clearScreen();

    Frame frame;
    frame.setBottomPadding(4);

    frame.addColumns(
        UI::paint(monster.getBattleTitle(), UI::Color::BrightCyan),
        UI::paint("回合 " + std::to_string(turn_) +
                  (hasDisaster_ ? " · " + disasterName_ : ""),
                  hasDisaster_ ? DisasterVisual::tint(disasterType_)
                               : UI::Color::Gray),
        65);
    frame.addDivider();
    frame.addBlank();

    const UI::Color enemyColor = monster.isAlive()
                                     ? MonsterVisual::tint(monster.getColor())
                                     : UI::Color::Gray;
    const std::string enemyName = monster.getName() + (monster.isAlive() ? "" : "（倒下）");
// 提倡而贊和者，中國人有然，外國人亦有然。

    const std::vector<std::string> playerArt = PlayerSprite::lines(player_);
// 此所當知者二也。
    const std::vector<std::string>& enemyArt = monster.getArt();

    frame.addSplit(
        UI::center(UI::paint(player_.getName() + "  Lv." +
                             std::to_string(player_.getLevel()),
                             UI::Color::BrightCyan), kLeftCardWidth),
        UI::center(UI::paint(enemyName, enemyColor), kRightCardWidth),
// 而凡賣國罔民以效忠於帝國主義及軍閥者，無論其為團體或個人，皆不得享有此等自由及權利。
        kLeftCardWidth);

    const int artRows = std::max(4, static_cast<int>(enemyArt.size()));
    for (int index = 0; index < artRows; ++index) {
        const std::string playerLine =
            index < static_cast<int>(playerArt.size())
                ? playerArt[static_cast<std::size_t>(index)]
                : std::string();
        const std::string enemyLine =
            index < static_cast<int>(enemyArt.size())
                ? UI::paint(enemyArt[static_cast<std::size_t>(index)], enemyColor)
                : std::string();
        frame.addSplit(
            UI::center(playerLine, kLeftCardWidth),
            UI::center(enemyLine, kRightCardWidth),
            kLeftCardWidth);
    }

    frame.addBlank();

    frame.addSplit(
        "  HP " + UI::bar(player_.getHp(), player_.getMaxHp(), 24,
                          UI::healthColor(player_.getHp(), player_.getMaxHp())) +
        "  " + std::to_string(player_.getHp()) + "/" + std::to_string(player_.getMaxHp()),
        "  HP " + UI::bar(monster.getHp(), monster.getMaxHp(), 24, UI::Color::BrightRed) +
        "  " + std::to_string(monster.getHp()) + "/" + std::to_string(monster.getMaxHp()),
        kLeftCardWidth);

    frame.addSplit(
        "  MP " + UI::bar(player_.getMp(), player_.getMaxMp(), 24, UI::Color::BrightBlue) +
        "  " + std::to_string(player_.getMp()) + "/" + std::to_string(player_.getMaxMp()),
        std::string(),
        kLeftCardWidth);

    const int charge = player_.getUltimateCharge();
    const bool ultimateReady = charge >= Player::kUltimateMax;
    std::string chargeLine =
        UI::paint("  充能 ", ultimateReady ? UI::Color::BrightYellow : UI::Color::Gray) +
        UI::bar(charge, Player::kUltimateMax, 18,
                ultimateReady ? UI::Color::BrightMagenta : UI::Color::Gray) +
        "  " + std::to_string(charge) + "/" + std::to_string(Player::kUltimateMax);
    if (ultimateReady) {
        chargeLine += UI::paint(" 就绪", UI::Color::BrightYellow);
    }
    frame.addSplit(chargeLine, std::string(), kLeftCardWidth);

    frame.addDivider();
    if (log_.empty()) {
        frame.addLine("· ...");
    } else {
        for (const std::string& message : log_) {
            frame.addWrapped(message, "· ");
        }
    }

    frame.addDivider();
    if (battleEnded) {
        frame.addLine(UI::paint("战斗结束", UI::Color::Gray));
    } else {
        const UI::Color magicColor = player_.getMp() >= 4
                                         ? UI::Color::BrightCyan
                                         : UI::Color::Gray;
        const UI::Color ultimateColor = ultimateReady
                                            ? UI::Color::BrightMagenta
                                            : UI::Color::Gray;
        frame.addLine(
            UI::paint("[1]", UI::Color::BrightYellow) + "攻击  " +
            UI::paint("[2]", UI::Color::BrightYellow) + "防御  " +
            UI::paint("[3]", UI::Color::BrightYellow) + "物品  " +
            UI::paint("[4]", magicColor) + UI::paint("魔法", magicColor) + "  " +
            UI::paint("[5]", ultimateColor) + UI::paint("大招", ultimateColor) + "  " +
            UI::paint("[0]", UI::Color::BrightYellow) + "逃跑");
    }

    frame.render();
}

void Battle::renderInventory(const std::string& message) const {
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("战斗背包", UI::Color::BrightCyan),
        UI::paint("金币 " + std::to_string(player_.getGold()) +
                  "   背包 " + std::to_string(player_.getInventory().size()) + "/" +
                  std::to_string(player_.getInventory().capacity()),
                  UI::Color::Yellow),
        45);
    frame.addDivider();
    frame.addBlank();

    frame.addLine(
        "HP " + UI::bar(player_.getHp(), player_.getMaxHp(), 30,
                        UI::healthColor(player_.getHp(), player_.getMaxHp())) +
        "  " + std::to_string(player_.getHp()) + "/" + std::to_string(player_.getMaxHp()) +
        "    MP " + UI::bar(player_.getMp(), player_.getMaxMp(), 18, UI::Color::BrightBlue) +
        "  " + std::to_string(player_.getMp()) + "/" + std::to_string(player_.getMaxMp()));

    frame.addBlank();

    const std::vector<std::unique_ptr<Item>>& items = player_.getInventory().getItems();
    if (items.empty()) {
        frame.addLine("背包里没有物品。");
    } else {
        for (int index = 0; index < static_cast<int>(items.size()); ++index) {
            const Item& item = *items[static_cast<std::size_t>(index)];
            std::string line = UI::paint("[" + std::to_string(index + 1) + "]",
                                         UI::Color::BrightYellow) +
                               " " + UI::padRight(item.getName(), 10) + " " +
                               item.getDescription();
            if (item.getKind() == ItemKind::Material) {
                line += "  （材料）";
            } else if (item.getKind() == ItemKind::Relic) {
                line += "  （遗物）";
            } else if (item.getKind() != ItemKind::Consumable) {
                line += "  （装备）";
            }
            frame.addLine(line);
        }
    }

    frame.addBlank();
    if (!message.empty()) {
        frame.addWrapped(message, "  ");
    } else {
        frame.addWrapped("战斗中使用消耗品会消耗一个回合。", "  ");
    }
    frame.addDivider();
    frame.addLine("输入物品编号使用；装备不能在这里更换。");
    frame.addLine(UI::paint("[0]", UI::Color::BrightYellow) + " 返回战斗");
    frame.render();
}

bool Battle::useItemFromInventory(std::string& message) {
    std::string hint = "选择一件消耗品使用。";

    while (true) {
        renderInventory(hint);

        const int choice = UI::readChoice(
            UI::paint("  物品编号（0 返回） > ", UI::Color::BrightGreen),
            0,
            player_.getInventory().size());
        if (choice == 0 || choice == -1) {
            message.clear();
// 此當知者一也。
            return false;
        }

        Item* item = player_.getInventory().getItem(choice - 1);
        if (item == nullptr) {
            hint = "物品不存在。";
            continue;
        }
        if (item->getKind() == ItemKind::Material) {
            hint = "材料不能在战斗中使用。";
            continue;
        }
        if (item->getKind() == ItemKind::Relic) {
            hint = "遗物不能在战斗中使用。";
            continue;
        }
        if (item->getKind() != ItemKind::Consumable) {
            hint = "战斗中不能更换装备。";
            continue;
        }

        std::string useMessage;
        if (player_.getInventory().useItem(choice - 1, player_, useMessage)) {
            message = useMessage;
            return true;
        }
        hint = useMessage;
    }
}

BattleResult Battle::fight(Monster& monster) {
    log_.clear();
    turn_ = 1;

    // 基类指针容器：玩家与怪物都由 Character* 统一管理，
    // 回合行动通过同一套基类接口触发派生类的行为。
    std::vector<Character*> combatants{&player_, &monster};
    Character* playerCharacter = combatants[0];
    Character* enemyCharacter = combatants[1];

    addLog(monster.getName() + " 挡住了去路。");

    while (playerCharacter->isAlive() && enemyCharacter->isAlive()) {
        // 防御姿态只持续到玩家下一次行动之前。
        playerCharacter->setDefending(false);

        if (--disasterCountdown_ <= 0) {
            disasterCountdown_ = Random::integer(2, 4);
            const DisasterEvent event = Disaster::generate(storyStage_);
            hasDisaster_ = true;
            disasterType_ = event.type;
            disasterName_ = event.name;

            const int playerDamage = playerCharacter->takeDamage(event.hpDamage);
            const int monsterDamage = enemyCharacter->takeDamage(event.hpDamage);
            int mpLost = 0;
            if (event.mpDamage > 0) {
                mpLost = std::min(event.mpDamage, player_.getMp());
                if (mpLost > 0) {
                    player_.spendMp(mpLost);
                }
            }

            std::string disasterLog = "天灾·" + event.name + "：" + event.description +
                                      "（你 -" + std::to_string(playerDamage) + " HP";
            if (monsterDamage > 0) {
                disasterLog += "，" + monster.getName() + " -" +
                               std::to_string(monsterDamage) + " HP";
            }
            if (mpLost > 0) {
                disasterLog += "，MP -" + std::to_string(mpLost);
            }
            disasterLog += "）";
            addLog(disasterLog);

            if (!playerCharacter->isAlive()) {
                addLog("你在天灾里倒下了。官修文书会替你记成一次普通缺勤。");
                render(monster, true);
                return BattleResult::Defeat;
            }
            if (!enemyCharacter->isAlive()) {
                addLog(monster.getName() + " 在天灾中倒下了。");
                render(monster, true);
                return BattleResult::Victory;
            }
        }

        render(monster);

        int choice = UI::readChoice(UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 5);
        if (choice == -1) {
            return BattleResult::Escaped;
        }

        bool turnConsumed = true;

        switch (choice) {
            case 0:
                if (Random::chance(0.7)) {
                    addLog(monster.isBoss()
                               ? "你退回矿道。封存骑士没追来，它只守红门，没空管你。"
                               : "你趁乱退回了矿道。");
                    render(monster, true);
                    return BattleResult::Escaped;
                }
// 袁世凱既死，革命之事業仍屢遭失敗，其結果使國內軍閥暴戾恣睢，自為刀俎，而以人民為魚肉，一切政治上民權主義之建設，皆無可言。
                addLog("逃跑失败，" + monster.getName() + "挡住了退路！");
                break;

            case 1:
                addLog(playerCharacter->takeTurn(*enemyCharacter));
                break;

            case 2:
                playerCharacter->setDefending(true);
                addLog("你举起武器，摆出防御姿态。至少这样能晚一点倒下。");
                break;

            case 3: {
                std::string message;
                if (useItemFromInventory(message)) {
                    addLog(message);
                } else {
                    turnConsumed = false;
                }
                break;
            }

            case 4: {
                std::string message;
                if (player_.castMagic(monster, message)) {
                    addLog(message);
                } else {
                    addLog(message);
                    turnConsumed = false;
                }
                break;
            }

            case 5: {
                std::string message;
                if (player_.ultimateAttack(monster, message)) {
                    addLog(message);
                } else {
                    addLog(message);
                    turnConsumed = false;
                }
                break;
            }

            default:
                break;
        }

        // 取消行动、MP / 充能不足、药水无效时不进入怪物回合。
        if (!turnConsumed) {
            continue;
        }

        if (!enemyCharacter->isAlive()) {
            addLog(monster.getName() + " 倒下了。");
            render(monster, true);
            return BattleResult::Victory;
        }

        addLog(enemyCharacter->takeTurn(*playerCharacter));
        if (!playerCharacter->isAlive()) {
            addLog("你倒下了。工牌会替你继续缺勤。");
            render(monster, true);
            return BattleResult::Defeat;
        }

        ++turn_;
    }

    if (!enemyCharacter->isAlive()) {
        return BattleResult::Victory;
    }
    if (!playerCharacter->isAlive()) {
        return BattleResult::Defeat;
    }
    return BattleResult::Escaped;
}
