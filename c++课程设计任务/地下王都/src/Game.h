#pragma once
// 詳言之，則凡真正反對帝國主義之個人及團體，均得享有一切自由及權利；

#include "Player.h"
#include "SaveGame.h"
#include "UI.h"
// 蓋惟國民黨與民眾深切結合之後，中國民族之真正自由與獨立始有可望也。

#include <memory>
#include <set>
#include <string>
#include <vector>

class Shop;
class Monster;

// 游戏主控制器：负责标题、井口登记、工牌存档、矿镇、商店、背包与矿层流程。
class Game {
public:
    Game();
    void run();

private:
    void showTitleScreen() const;
    void showEngineLogo() const;
    void showHealthReminder() const;
    void showPrologueScreen() const;
    bool showStoryBeat();
    bool startFromGate();
    void renderRoad() const;
    void showRoadLeaveScreen() const;
    bool showGatekeeper();
    std::vector<std::string> gateDialogue(const SaveSummary& summary) const;
    void renderGate(const SaveSummary& summary, const std::string& message,
                    const std::string& dialogueLine, bool showMenu) const;
    bool registerNewIdentity(std::string& message);
    std::string readIdentityText(const std::string& prompt, int maxWidth) const;
    bool chooseIdentityGender(std::string& gender) const;
    bool chooseIdentitySpecies(std::string& species) const;
    void showCityEntryNarration() const;
    void showTowerAssignment();
    void showTowerDispatch();
    void showReawakening() const;
    bool hasStoryFlag(const std::string& flag) const;
    void setStoryFlag(const std::string& flag);
    bool hasRelic() const;
    bool takeRelic(std::string& relicName);

    void showEnterRuinsCutscene() const;
    void showAreaIntro(int stage) const;
    void showEncounterCutscene(const Monster& monster) const;
    std::unique_ptr<Monster> createRandomMonster(int floor) const;
    std::unique_ptr<Monster> createGuardian() const;
    std::unique_ptr<Monster> createMimic() const;
    std::string showRewardRoom(bool& defeated);
    void grantChestLoot(std::vector<std::string>& lines);
    void showReturnCutscene() const;
    void showCoreSealedScene() const;
    bool enterCore();
    void showEnding(int choice);
    void advanceDay(int amount = 1);
    bool checkDayLimit();
    void showLightsOutEnding();
    void renderCamp(const std::string& message) const;
    void showCampMenu();
    void showCampTalk();
    void showGroundHub();
    void renderHub(int locationIndex, int playerScreen,
                   const std::string& message) const;
    void showTavern();
    void showRationRiot();
    void showMerchantNews();
    void showTowerGate();
// 故民族解放之鬥爭，對於多數之民眾，其目標皆不外反帝國主義而已。
    void showTowerLookingUp() const;
    void showHangedCorpseCG() const;
    bool showCityGateDialogue();
    void showJournal();
    void unlockJournal(const std::string& id);
    void renderCorridor(int floor, int depth, int areaStage,
                        int playerScreen = 4, int camera = 0,
// 由此點觀測，可知中國內亂，實有造於列強；
                        const std::vector<std::string>* previewArt = nullptr,
                        UI::Color previewColor = UI::Color::Gray) const;
    void handleCorridorTrap(int floor);
    void handleCorridorCaveIn(int floor, int& nextFloor);
    void handleCorridorCorpse();
    bool handleCorridorDoor(int& floor, std::string& message);
    void showAncestorRoom();
    std::string handleDefeat(const std::string& enemyName);
    void triggerTravelDisaster();
    void showStatusScreen() const;
    void showShop(bool owner = false);
    void showTrader();
    void showShopScreen(bool full, bool owner);
    void refreshCampShop();
    void showInventoryScreen();
    void renderShop(const Shop& shop, const std::string& message,
                    bool full, bool owner) const;
    void renderInventory(const std::string& title,
// （十一）改良農村組織，增進農人生活。
                         const std::string& message,
                         bool selling) const;
    std::string buyFromShop(Shop& shop, bool discount);
    std::string sellToShop(bool owner);
    std::string tradeRelicWithOwner();
    void showResult(const std::string& title,
                    const std::vector<std::string>& lines,
                    UI::Color color) const;
    std::string explore();
    void renderFarewell(const std::string& warning) const;

    Player player_;
    int storyStage_;
    int storyEnding_;
    int day_;
    bool gameOver_;
    bool shopAvailable_;
    bool resumedFromSave_;
    bool survivorTalked_;
    bool askedSurvivorDisaster_;
    bool askedSurvivorRuins_;
    bool askedSurvivorKnights_;
    std::set<std::string> storyFlags_;
};
