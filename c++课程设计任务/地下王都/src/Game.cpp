#include "Game.h"

#include "Battle.h"
#include "Disaster.h"
#include "DisasterVisual.h"
#include "Frame.h"
#include "Item.h"
#include "Mimic.h"
#include "Monster.h"
#include "MonsterVisual.h"
#include "PlayerSprite.h"
#include "Random.h"
#include "RuinsRat.h"
#include "Shop.h"
#include "Slime.h"
#include "Sprites.h"
#include "Goblin.h"
#include "Guardian.h"
#include "UI.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr const char* kStoryProgressFile = "story_progress.sav";
constexpr int kStoryClueCount = 8;

const std::vector<std::string>& hubLocationNames() {
    static const std::vector<std::string> names = {"井口登记处", "矿营商店", "工棚", "大灶", "风塔"};
    return names;
}

const std::vector<int>& hubLocationPositions() {
    static const std::vector<int> positions = {14, 34, 54, 74, 90};
    return positions;
}

struct StoryProgress {
    int stage = 0;
    int ending = 0;
    int day = 21;
    int ore = 25;
    std::set<std::string> flags;
};

StoryProgress loadStoryProgress(const std::string& playerName) {
    std::ifstream input(kStoryProgressFile);
    std::string savedName;
    int stage = 0;
    if (!std::getline(input, savedName) || savedName != "name=" + playerName ||
        !(input >> stage) || stage < 0 || stage > kStoryClueCount + 1) {
        return StoryProgress{};
    }

    StoryProgress progress;
    progress.stage = stage;

    std::string line;
    while (std::getline(input, line)) {
        if (line.rfind("ending=", 0) == 0) {
            try {
                const int ending = std::stoi(line.substr(7));
                if (ending >= 1 && ending <= 4) {
                    progress.ending = ending;
                }
            } catch (const std::exception&) {
                // 旧存档或损坏字段：保留默认结局标记。
            }
        } else if (line.rfind("day=", 0) == 0) {
            try {
                progress.day = std::max(21, std::min(36, std::stoi(line.substr(4))));
            } catch (const std::exception&) {
                progress.day = 21;
            }
        } else if (line.rfind("ore=", 0) == 0) {
            try {
                progress.ore = std::max(0, std::min(100, std::stoi(line.substr(4))));
            } catch (const std::exception&) {
                progress.ore = 25;
            }
        } else if (line.rfind("flag=", 0) == 0 && line.size() > 5) {
            progress.flags.insert(line.substr(5));
        }
    }
    return progress;
}

void saveStoryProgress(const std::string& playerName, int stage, int ending,
                       const std::set<std::string>& flags, int day, int ore) {
    std::ofstream output(kStoryProgressFile, std::ios::out | std::ios::trunc);
    if (output) {
        output << "name=" << playerName << "\n" << stage << "\n";
        if (ending >= 1 && ending <= 4) {
            output << "ending=" << ending << "\n";
        }
        output << "day=" << std::max(21, std::min(36, day)) << "\n";
        output << "ore=" << std::max(0, std::min(100, ore)) << "\n";
        for (const std::string& flag : flags) {
            output << "flag=" << flag << "\n";
        }
    }
}

// 每个采掘面对应一个探索区域。线索在下井后发现，不按工日排章节。
struct AreaInfo {
    std::string act;
    std::string name;
    std::vector<std::string> intro;
    std::vector<std::string> travel;
};

const std::vector<AreaInfo>& areas() {
    static const std::vector<AreaInfo> data = {
        {
            "采掘面一", "裂口",
            {
                "矿道在第七十米处断开，露出旧王都的屋顶。",
                "测路班最后一次交班信号停在这里，终端只显示“待交班”。",
                "你认得这种支护和矿车轨道；这里仍是矿工的工地。"
            },
            {
                "你沿矿车轨道往下。\n头灯的光只够照亮前面三步。",
                "旧城屋顶上有一个缺角炉形记号。\n旁边叠着测路班和其他矿工的路线箭头。",
                "前厅尽头没有门，只有一道向下的裂缝。\n风从裂缝深处吹上来。"
            }
        },
        {
            "采掘面二", "冻仓",
            {
                "旧城粮仓冷得像冬天，矿工叫这里冻仓。",
                "旧封条和新国的配给编号压在一起，最近一批日期却是空的。",
                "这里没有救援物资，只有早已冻硬的旧粮袋。"
            },
            {
                "霜层下埋着来不及运走的粮袋。\n每一袋都冻得像石头。",
                "旧账和新国的封井清单写在同一面墙上。\n新清单只记了封仓，没有记补给何时送来。",
                "后门被冰封死。\n门缝里吹出的风带着地下深处的潮气。"
            }
        },
        {
            "采掘面三", "铜盘站",
            {
                "中区的观测站半塌进地里。铜盘断裂，指针却仍指着地下。",
                "旧地图把矿道、风塔井架和中央塔基画在同一条竖线上。",
                "矿工叫它铜盘站。终端叫它观测站。"
            },
            {
                "铜盘歪向一侧，指针却死死指着地下。\n它已经断了，仍在指。",
                "地面出现细长的裂缝。\n裂缝每次张开，煤灰就向上跳一下。",
                "一张旧地图铺在桌上。\n几处旧震中都落在矿场和中央塔基的下方。"
            }
        },
        {
            "采掘面四", "热炉",
            {
                "东区的工坊被高温烧穿。管道垂在半空，空气里有铁和硫的味道。",
                "旧管线被新国改接过，墙上的检修警告仍叫人停机。",
                "另一张工单却要求继续提高产量。"
            },
            {
                "管道表面还留着高温烧过的颜色。\n靴底踩上去，发出脆响。",
                "一份旧检修单写着“关闭此段管线”。\n新国的产量单把同一段标成“不得停机”。",
                "工坊尽头被铁水封住。\n你无法判断事故从哪一条管线开始。"
            }
        },
        {
            "采掘面五", "纸库",
            {
                "旧城文书库被水泡过。矿工叫它纸库。",
                "书架倒成一片，潮湿的工单粘在地上。",
                "你在墙边看见一名没有交班的送件员。"
            },
            {
                "书架倒成一片。\n纸页被水泡过，字迹却比石头更固执。",
                "一份伤亡报告夹在旧文件袋里。\n几名矿工的名字后面都写着“等待中央确认”。",
                "送件员的交接栏没有签名。\n没有记录说明这份报告是否到过高塔。"
            }
        },
        {
            "采掘面六", "倒街",
            {
                "下层没有路，只有半座陷进地底的街区。",
                "你踩着屋顶往下走，像在走过一座倒置的城市。",
                "旧公告、派系海报和临时避难记号挤在同一面墙上。"
            },
            {
                "你踩着倾斜的屋顶往下走。\n脚下的街道原本在几十尺之上。",
                "一只水桶和几卷药布留在门边。\n有人给陌生人让过路，也有人翻过空掉的官署。",
                "墙上的几张纸互相指责。\n没有哪一张能代表整条街的人。"
            }
        },
        {
            "采掘面七", "铁人廊",
            {
                "回廊两侧留着四种守护单元的基座，几处已经停摆。",
                "墙上的维护记录反复出现“权限冲突”和“上级无回应”。",
                "最后一尊封存骑士仍守在红门附近。"
            },
            {
                "回廊两侧各立着三尊空基座。\n第四尊基座上还连着断裂的锁链。",
                "一块损坏的记录板只剩几行字：\n“控制节点冲突／清理开始／上级无回应”。",
                "粉笔箭头和高塔维护标记指向同一条旧通道。\n它早于新国的矿道。"
            }
        },
        {
            "采掘面八", "红门",
            {
                "门厅里没有风。头灯的光却一直朝门内倾斜。",
                "门上的旧识别装置读过工牌，随后亮起一行“权限不足”。",
                "门后留有本地维护接口；它不连接中央调度。"
            },
            {
                "门厅里没有风。\n头灯的光却一直朝门内倾斜。",
                "装置读出工牌里的旧签名，确认格式有效。\n它没有授予你替任何人发令的权限。",
                "维护接口仍能打开。\n接口后面的旧记录没有说明谁该替矿区作决定。"
            }
        }
    };
    return data;
}

struct StoryClue {
    std::string location;
    std::vector<std::string> discovery;
    std::vector<std::string> record;
    std::vector<std::string> reaction;
};

const std::vector<StoryClue>& storyClues() {
    static const std::vector<StoryClue> data = {
        {
            "裂口",
            {
                "你停在裂缝前。测路班留下的粉笔箭头从井下转向旧城。",
                "碎石下露出一段旧王都的屋顶和支撑梁。"
            },
            {
                "缺角炉形记号刻在旧城屋顶边缘，旁边有几代矿工留下的路线箭头。",
                "箭头绕开塌方，边上写着一串测路日期，指向更深的旧巷。",
                "粉笔箭头绕过塌方，指向还能通行的巷道。"
            },
            {
                "你沿着箭头认出一条能继续走的矿道。",
                "有人先来过，也有人把路留给了下一班。"
            }
        },
        {
            "冻仓",
            {
                "粮仓的门被冰封住。门上叠着旧封条和新国配给编号。",
                "最近一批应急物资的日期栏是空的。"
            },
            {
                "旧仓单记录着粮袋、修缮和封存日期。",
                "新国清单只写了封井，没有写出下一批粮什么时候到。",
                "仓里的旧粮早已冻坏，不能顶替中央应急配给。"
            },
            {
                "两套封条贴在同一扇门上，最后都没有替里面的人送来粮。",
                "你把空白日期记下来，准备交给还在等批复的人。"
            }
        },
        {
            "铜盘站",
            {
                "观测站的铜盘已经断裂，几支指针仍停在矿场下方。",
                "桌上摊着一张旧地图，风塔井架和中央塔基落在同一条竖线上。"
            },
            {
                "几处旧震中都落在矿场下方，地图边缘标着一条通往高塔地基的通道。",
                "图上还画着风道、升降笼和中央塔的旧维护口。",
                "不同年份的测量符号互相叠着，无法说明所有震动来自同一原因。"
            },
            {
                "地图让你看清矿场与高塔本来连在一起。",
                "它没有告诉你中央现在由谁负责。"
            }
        },
        {
            "热炉",
            {
                "工坊的管道烧得变形，旧检修单要求关闭一段管线。",
                "新国的产量工单却写着：不得停机。"
            },
            {
                "旧管线图被新国的采掘线路改过，几处接头没有做完整标记。",
                "检修员写着“必须停机检查”，生产表却要求继续增产。",
                "旁边还有矿工用粉笔补的警告：不要在热管附近拆矿。",
                "这些记录能证明有人忽视过风险，不能说明每次灾害的全部原因。"
            },
            {
                "新国的产量表很清楚，矿工的伤亡只在边栏里。",
                "你咳出一口灰，知道这份工单不会替你把肺里的矿尘拿走。"
            }
        },
        {
            "纸库",
            {
                "文书库的书架倒成一片。墙边靠着一名穿旧工装的死者。",
                "他身边的文件袋没有送到窗口，封口已经泡开。"
            },
            {
                "死者的工种栏写着“送件员”，不是测路班的人。",
                "报告末页列着几名矿工的姓名和伤情，下面盖着“等待中央确认”。",
                "交接栏没有签名；文件没有说明这份等待持续了多久。",
                "报告只记录他们的伤亡，没有替他们写下结局。"
            },
            {
                "这名送件员和你一样，只是被派来把纸送到另一个窗口。",
                "他的名字进了报告，却没能等到一个签收人。"
            }
        },
        {
            "倒街",
            {
                "半座街区陷进地底。你踩着屋顶往下走，像在走过一座倒置的城市。",
                "旧公告、派系海报和临时避难记号留在同一面墙上。",
                "它们互相冲突，没有哪一张能代表所有住户。"
            },
            {
                "有的公告把灾害称作天灾，有的传单追问矿场为何不停工。",
                "店铺仍有开门的，另一家在门口写着不接待病工；有人把水和药布留给避难者。",
                "一份官署清单把矿工伤亡写成产量损耗，旁边有人写下“矿害也是灾”。",
                "同一条街上，有人救人、有人找家人，也有人趁乱搬走官署的粮。"
            },
            {
                "王都没有一个人能替整条街说明发生了什么。",
                "你能带回去的，是看见过的事，不是替所有幸存者下的结论。"
            }
        },
        {
            "铁人廊",
            {
                "回廊的维护板记录着控制、防卫、配给和封存四种单元。",
                "控制单元的条目比其他几种新，最后状态仍在变化。"
            },
            {
                "记录残片写着：“清理重复权限记录”。",
                "下一行变成：“中央控制链冲突；控制单元启动清理；等待上级确认”。",
                "没有记录说明谁下令停止，也没有任何一项把矿工工牌列为中央授权。",
                "封存骑士仍挡在红门前，按自己的旧职责行动。"
            },
            {
                "这几行字和你在高塔里看到的清洗痕迹对得上。",
                "记录没有替任何一个活人免去责任，也没有替机器说明善恶。"
            }
        },
        {
            "红门",
            {
                "门上的识别装置亮起，读出工牌里那段旧签名。",
                "它确认格式有效，随后显示“无中央授权”。",
                "旁边的维护接口仍能在本地开启。"
            },
            {
                "新国劳动账户复制过旧系统的低级通行签名；许多工牌都有同样的格式。",
                "门认出签名，却不承认你能替中央或矿区发令。",
                "维护接口只处理眼前的设备，不会替地上的人决定是否继续下井。"
            },
            {
                "工牌让你走到这里，不会把你变成另一个人。",
                "红门后没有能替矿镇签字的人，只有仍在运转的旧设备。"
            }
        }
    };
    return data;
}

struct JournalEntry {
    std::string id;
    std::string category;
    std::string title;
    std::vector<std::string> lines;
};

const std::vector<JournalEntry>& journalEntries() {
    static const std::vector<JournalEntry> data = [] {
        std::vector<JournalEntry> entries;
        const std::vector<StoryClue>& clues = storyClues();
        for (int index = 0; index < static_cast<int>(clues.size()); ++index) {
            const StoryClue& clue = clues[static_cast<std::size_t>(index)];
            JournalEntry entry;
            entry.id = "clue." + std::to_string(index + 1);
            entry.category = "主线";
            entry.title = clue.location;
            entry.lines = clue.record;
            entry.lines.push_back("");
            entry.lines.insert(entry.lines.end(), clue.reaction.begin(), clue.reaction.end());
            entries.push_back(entry);
        }

        entries.push_back({
            "main.assignment", "工单", "霍队的送件工单",
            {
                "封井期满后，霍队仍不敢越权打开中央应急仓。",
                "他让你把矿况报告和配给申请送到风塔上层的调度窗口。",
                "文件袋里还夹着一封给他妻女的家书；他没有说要你一定送到谁手里。"
            }
        });
        entries.push_back({
            "tower.cleaning", "现场", "中央塔的清洗",
            {
            "高塔的终端记录：清理重复权限记录；中央控制链冲突；控制单元开始清理。",
            "会议速记写着：指挥密钥互相冲突，先恢复调度，再确认谁有权签字。",
            "一名低级文书说，他只按上级指示点了确认，以为是在整理账户。",
                "有人主动打开侧门，有人救助伤者，也有人趁乱搬走官署物资。",
                "清洗杀死了聚在塔内的中央掌权者；幸存者各有各的理由和去处。"
            }
        });
        entries.push_back({
            "tower.receipt", "主线", "空白回执",
            {
                "你把矿况报告和配给申请递到窗口，终端打印出一张没有签收人的回执。",
                "授权状态：无法核验。请等待上级确认。",
                "你把它带回矿区。机器还在发亮，中央已经没有人接件。"
            }
        });
        entries.push_back({
            "main.survey", "工单", "失踪测路班",
            {
                "返矿后，霍队把下一件事写成“巡检”，不写“逃亡”。",
                "上一班测路工没有回来，终端只显示“待交班”。",
                "霍队让你找回测路图，确认旧检修通道还能不能走。"
            }
        });
        entries.push_back({
            "talk.disaster", "传闻", "队长的封井广播",
            {
                "霍队照着最后一道命令播报：封井 21 天，等待救援。",
                "工日 021，救援没有出现；终端先显示“封存到期”。",
                "他仍是矿卫队里的一名低级负责人，却有钥匙和武器，能替矿工排班。"
            }
        });
        entries.push_back({
            "talk.ruins", "暗线", "队长办公室的家书",
            {
                "霍队的妻女住在地面。女儿阿萤感染灰肺后在家休养，由妻子照看。",
                "她的病来自长期直接接触矿石，不会在人与人之间传染。",
                "妻子最后一封信写着“别回来，上面不安全”；霍队仍把信读了很多遍。"
            }
        });
        entries.push_back({
            "talk.knights", "传闻", "铁人廊的传说",
            {
                "矿工知道旧城里有四种守护单元，不一定知道它们为何行动。",
                "铁人廊残片反复写着“权限冲突”“清理开始”“上级无回应”。",
                "封存骑士仍守在红门前；它不会替矿区签发配给。"
            }
        });
        entries.push_back({
            "ancestor.room", "地点", "第五层的检修间",
            {
                "塌陷矿道尽头有一间旧检修休息室。",
                "桌上留着冷掉的饭盒、路线石板和一截磨损的绳索。",
                "墙上几代人补过的粉笔箭头，指向风塔地基。"
            }
        });
        entries.push_back({
            "ancestor.truth", "路线", "旧检修石板",
            {
                "休息室里没有遗骸，只有旧路线图和一张被水泡坏的交接条。",
                "矿工们曾用这里躲塌方、修灯和换班。",
                "路线图标出了通往风塔地基的维护口，能解释这条路为何还通着。"
            }
        });
        entries.push_back({
            "corpse.report", "物证", "未送达的伤亡报告",
            {
                "纸库的死者是低级送件员，不是你的亲属，也不是测路班的同伴。",
                "他携带的伤亡报告列着矿工姓名，处理栏停在“等待中央确认”。",
                "工牌记录没有交接；报告也没有签收人的名字。"
            }
        });
        entries.push_back({
            "relic.slate", "古物", "刻纹石板",
            {
                "配给员认出这是一块旧城检修石板。",
                "上面记着第五层的一条旧矿道和一间休息室，没有提到你的工牌。",
                "配给员读过几年旧文字，收下石板并给了你九折优惠。"
            }
        });
        entries.push_back({
            "tavern.ash", "传闻", "大灶的灰肺传闻",
            {
                "陆医官说，灰肺来自长期直接接触矿石粉尘，不会在人与人之间传染。",
                "没有特效药，药物只能缓解；有人仍避开病工，也有人照常留座、递水。",
                "矿工把因采掘和封井造成的伤亡叫作“第四灾”，没有统一说法。"
            }
        });
        entries.push_back({
            "tower.gate", "地点", "风塔的升降索",
            {
                "矿工熟悉的是风塔下层的井架、风道和升降笼；上层曾是新国矿务署与中央调度处。",
                "主升降笼停在半空，旧检修路仍能通往高塔下方。",
                "霍队每天在升降索旁等家信，也守着仓库钥匙和班次表。"
            }
        });
        entries.push_back({
            "event.ration", "事件", "大灶争粮",
            {
                "中央应急仓仍锁着，厨房里的矿工要求先拿到今天的粮。",
                "矿卫举枪，老锤站在两边中间；霍队没有立刻下令。",
                "你帮着分粮、维持秩序，或站在中间劝开了人群。"
            }
        });
        entries.push_back({
            "event.merchant", "事件", "老鸦带来的王都消息",
            {
                "老鸦只敢确认王都中央塔的掌权者死于清洗，中央命令链已经断了。",
                "他不知道外地是否也失控，更不肯替任何地方下结论。",
                "他看着你的回执说：“机器还在吐纸，可没人能替它签名。”"
            }
        });
        entries.push_back({
            "ore.lung", "状态", "灰肺",
            {
                "矿工把矿石病叫灰肺。长期直接接触矿石和粉尘会增加病情；它不会在人与人之间传染。",
                "没有特效药，药物只能缓解。咳嗽、胸闷、咳灰，越往深处接触矿石越重。",
                "有人用矿石换药，有人用命换灯。"
            }
        });
        return entries;
    }();
    return data;
}

const AreaInfo& areaForStage(int stage) {
    const std::vector<AreaInfo>& data = areas();
    if (stage < 0) {
        stage = 0;
    }
    if (stage >= static_cast<int>(data.size())) {
        stage = static_cast<int>(data.size()) - 1;
    }
    return data[static_cast<std::size_t>(stage)];
}

int rationDays(int day) {
    if (day >= 36) {
        return 0;
    }
    return 36 - day + 1;
}

std::string oreStageName(int ore) {
    if (ore >= 100) {
        return "危重";
    }
    if (ore >= 80) {
        return "晚期";
    }
    if (ore >= 60) {
        return "中期";
    }
    if (ore >= 30) {
        return "咳嗽";
    }
    return "轻微";
}

std::string endingObjective(int ending) {
    switch (ending) {
        case 1:
            return "旧城维护口已封";
        case 2:
            return "空白回执已公开";
        case 3:
            return "矿样与药已带回";
        case 4:
            return "你已独自离开";
        default:
            return "终幕已完成";
    }
}

std::string endingCampLine(int ending) {
    switch (ending) {
        case 1:
            return "通往深层的路封住了。终端仍在报工日。";
        case 2:
            return "空白回执已经摊开；矿镇没有因此得到统一答案。";
        case 3:
            return "粮和缓解药多撑一阵；灰肺没有治愈。";
        case 4:
            return "你已离开矿镇；留下的人仍要自己处理配给。";
        default:
            return "矿镇的最后一班已经结束。";
    }
}

std::string endingCoreLine(int ending) {
    switch (ending) {
        case 1:
            return "通往深层的维护口封住了；旧设备仍在门后运转。";
        case 2:
            return "空白回执和清洗记录已经带回矿镇。";
        case 3:
            return "你带走了矿样，旧设备仍在发热。";
        case 4:
            return "你沿旧检修路离开，没有替矿镇作决定。";
        default:
            return "维护接口关闭；中央授权仍然缺席。";
    }
}

// 统一的故事页：标题居中，短句居中，长句自动换行。
void showStoryPage(const std::string& title,
                   const std::vector<std::string>& lines,
                   UI::Color color,
                   const std::string& prompt) {
    UI::clearScreen();

    Frame frame(105);
    frame.addCentered(UI::paint(title, color, true));
    frame.addBlank();

    for (const std::string& line : lines) {
        if (line.empty()) {
            frame.addBlank();
        } else if (UI::displayWidth(line) <= 88) {
            frame.addCentered(line);
        } else {
            frame.addWrapped(line, "  ");
        }
    }

    frame.addBlank();
    frame.addBlank();
    frame.renderTypewriter();

    UI::waitForEnter(UI::paint(prompt, UI::Color::BrightGreen));
}

std::string atColumn(const std::string& text, int column) {
    if (column <= 0) {
        return text;
    }
    return std::string(static_cast<std::size_t>(column), ' ') + text;
}

void appendAtColumn(std::string& line, const std::string& text, int column) {
    const int usedWidth = UI::displayWidth(line);
    if (usedWidth < column) {
        line.append(static_cast<std::size_t>(column - usedWidth), ' ');
    }
    line += text;
}

// 在同一行放置左右两段文字，用于拼出赶路场景。
std::string sceneRow(const std::string& left,
                     int leftColumn,
                     const std::string& right,
                     int rightColumn) {
    std::string line = atColumn(left, leftColumn);
    const int usedWidth = UI::displayWidth(line);
    if (usedWidth < rightColumn) {
        line.append(static_cast<std::size_t>(rightColumn - usedWidth), ' ');
    }
    line += right;
    return line;
}

std::string floorLine(int width) {
    std::string result;
    result.reserve(static_cast<std::size_t>(width) * 3);
    for (int index = 0; index < width; ++index) {
        result += "─";
    }
    return result;
}

std::string repeatText(const std::string& unit, int count) {
    std::string result;
    for (int index = 0; index < count; ++index) {
        result += unit;
    }
    return result;
}

std::vector<std::string> stretchArtToCanvas(const std::vector<std::string>& art,
                                            int width, int height) {
    if (art.empty() || width <= 0 || height <= 0) {
        return {};
    }

    int sourceWidth = 0;
    for (const std::string& line : art) {
        sourceWidth = std::max(sourceWidth, static_cast<int>(line.size()));
    }
    if (sourceWidth <= 0) {
        return {};
    }

    std::vector<std::string> result(static_cast<std::size_t>(height));
    for (int row = 0; row < height; ++row) {
        const int sourceRow = std::min(
            static_cast<int>(art.size()) - 1,
            row * static_cast<int>(art.size()) / height);
        const std::string& source = art[static_cast<std::size_t>(sourceRow)];
        result[static_cast<std::size_t>(row)].reserve(
            static_cast<std::size_t>(width));
        for (int column = 0; column < width; ++column) {
            const int sourceColumn = std::min(
                sourceWidth - 1, column * sourceWidth / width);
            result[static_cast<std::size_t>(row)] +=
                sourceColumn < static_cast<int>(source.size())
                    ? source[static_cast<std::size_t>(sourceColumn)]
                    : ' ';
        }
    }
    return result;
}

int priceForDay(int basePrice, int day, bool discounted) {
    int price = std::max(1, basePrice);
    if (day >= 28) {
        price = price * 125 / 100;
    } else if (day >= 24) {
        price = price * 110 / 100;
    }
    if (discounted) {
        price = std::max(1, price * 9 / 10);
    }
    return price;
}

std::string shopItemLine(int index, const Item& item, bool discounted, int day) {
    const int price = priceForDay(item.getPrice(), day, discounted);
    return UI::paint("[" + std::to_string(index) + "]", UI::Color::BrightYellow) + " " +
           UI::padRight(item.getName(), 8) + "  " +
           UI::padRight(std::to_string(price) + " 金币", 8) + "  " +
           item.getDescription();
}

std::string inventoryItemLine(int index, const Item& item, bool selling) {
    std::string line = UI::paint("[" + std::to_string(index) + "]", UI::Color::BrightYellow) +
                       " " + UI::padRight(item.getName(), 10) + " " +
                       item.getDescription();
    if (item.getKind() == ItemKind::Material) {
        line += "  [材料]";
    } else if (item.getKind() == ItemKind::Relic) {
        line += "  [遗物]";
    } else if (item.getKind() != ItemKind::Consumable) {
        line += "  [装备]";
    }
    if (selling) {
        line += "    售价 " + std::to_string(item.getSellPrice()) + " 金币";
    }
    return line;
}

std::string equipmentLabel(const Equipment* equipment) {
    if (equipment == nullptr) {
        return "无";
    }
    return equipment->getName() + "（" + equipment->getDescription() + "）";
}

std::string joinNames(const std::vector<std::string>& names) {
    std::string result;
    for (const std::string& name : names) {
        if (!result.empty()) {
            result += "、";
        }
        result += name;
    }
    return result;
}

std::string corpseHint(int stage) {
    switch (stage) {
        case 0:
            return "先看箭头，再看支护。旧路不是给一个人留的。";
        case 1:
            return "旧封条和新编号都在，补给日期却空着。";
        case 2:
            return "地图把风塔井架和中央塔基画在同一条线上。";
        case 3:
            return "检修单要停机，产量单却不许停。";
        case 4:
            return "伤亡报告还在等中央确认，送件栏没有签名。";
        case 5:
            return "街上的告示互相冲突，没人能替所有人说话。";
        case 6:
            return "权限冲突，清理开始，上级无回应。";
        case 7:
            return "签名有效，中央授权缺席。";
        default:
            return "纸上的记录没有替任何人签收。";
    }
}

std::string trimText(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

std::string cardBorder(bool top) {
    std::string line = top ? "┌" : "└";
    for (int index = 0; index < 20; ++index) {
        line += "─";
    }
    line += top ? "┐" : "┘";
    return line;
}

std::string cardLine(const std::string& text) {
    return "│ " + UI::padRight(text, 18) + " │";
}

}  // namespace

Game::Game()
    : player_("旅人"), storyStage_(0), storyEnding_(0), day_(21),
      gameOver_(false), shopAvailable_(Random::chance(0.5)),
      resumedFromSave_(false), survivorTalked_(false),
      askedSurvivorDisaster_(false), askedSurvivorRuins_(false),
      askedSurvivorKnights_(false) {
    // 真正的初始物品在井口登记工牌时发放。
}

void Game::run() {
    showTitleScreen();
    showEngineLogo();
    showHealthReminder();
    showPrologueScreen();

    if (!startFromGate()) {
        return;
    }

    const StoryProgress progress = loadStoryProgress(player_.getName());
    storyStage_ = progress.stage;
    storyEnding_ = progress.ending;
    day_ = progress.day;
    player_.setOreDisease(progress.ore);
    storyFlags_ = progress.flags;
    survivorTalked_ = hasStoryFlag("talk.survivor");
    askedSurvivorDisaster_ = hasStoryFlag("talk.disaster");
    askedSurvivorRuins_ = hasStoryFlag("talk.ruins");
    askedSurvivorKnights_ = hasStoryFlag("talk.knights");

    if (resumedFromSave_) {
        showReawakening();
        if (storyStage_ == 0 && !hasStoryFlag("main.assignment")) {
            showTowerAssignment();
        }
    } else {
        showCityEntryNarration();
        showTowerAssignment();
    }

    showGroundHub();
}

void Game::showTitleScreen() const {
    UI::clearScreen();

    Frame frame;
    const std::vector<std::string> cover = {
        "╔════════════════════════════════════════════════════════════════════╗",
        "║                                                                    ║",
        "║     ╱╲                     沉   没   王   都                      ║",
        "║    ╔══╗            ╔══╗        ╔══╗        ╔══╗                    ║",
        "║    ║██║            ║██║        ║██║        ║██║                    ║",
        "║    ║██║╔═══════════╣██╠════════╣██╠════════╣██╠═══════════╗        ║",
        "║    ║▪▪║║██  ██  ██  ║██║  ██  ██║██║██  ██  ║██║  ██  ██  ██║        ║",
        "║    ╚══╝╚═══════════╩══╩════════╩══╩════════╩══╩═══════════╝        ║",
        "║▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀║",
        "║▓▓▓▓║██║▓▓▓▓  ║██║  ▓▓▓▓▓▓▓▓▓▓  ║██║  ▓▓▓▓▓▓▓▓▓▓  ║██║  ▓▓▓▓▓▓▓▓▓▓▓▓║",
        "║░░░░║░░║░░░░  ║██║  ░░░░░░░░░░  ║██║  ░░░░░░░░░░  ║██║  ░░░░░░░░░░░░║",
        "║▒▒▒▒╚══╝▒▒▒▒  ╚══╝  ▒▒▒▒▒▒▒▒▒▒  ╚══╝  ▒▒▒▒▒▒▒▒▒▒  ╚══╝  ▒▒▒▒▒▒▒▒▒▒▒▒║",
        "║      ╲   ╳   ╱      ╲   ╳   ╱      ╲   ╳   ╱                  ║",
        "║        ╲ ╱            ╲ ╱            ╲ ╱                    ║",
        "║                                                                           ║",
        "║            כאן טמון זוהר העבר, ועתה נכנסות עצמות חדשות.            ║",
        "╚════════════════════════════════════════════════════════════════════╝"
    };

    const auto colorCoverLine = [](const std::string& line) {
        std::string painted;
        painted.reserve(line.size() * 12);
        for (std::size_t index = 0; index < line.size();) {
            const unsigned char first = static_cast<unsigned char>(line[index]);
            std::size_t bytes = 1;
            if ((first & 0x80) == 0) {
                bytes = 1;
            } else if ((first & 0xE0) == 0xC0) {
                bytes = 2;
            } else if ((first & 0xF0) == 0xE0) {
                bytes = 3;
            } else {
                bytes = 4;
            }
            const std::string glyph = line.substr(index, bytes);
            index += bytes;
            if (glyph == " ") {
                painted += ' ';
                continue;
            }

            int red = 220;
            int green = 190;
            int blue = 120;
            if (glyph == "█") {
                red = 42; green = 36; blue = 30;
            } else if (glyph == "▓") {
                red = 92; green = 86; blue = 76;
            } else if (glyph == "░") {
                red = 150; green = 145; blue = 130;
            } else if (glyph == "▒") {
                red = 120; green = 115; blue = 104;
            } else if (glyph == "▀") {
                red = 60; green = 55; blue = 48;
            } else if (glyph == "╱" || glyph == "╲" || glyph == "╳") {
                red = 100; green = 75; blue = 55;
            } else if (glyph == "▪") {
                red = 180; green = 80; blue = 60;
            } else if (glyph == "╔" || glyph == "╗" || glyph == "╚" ||
                       glyph == "╝" || glyph == "║" || glyph == "═" ||
                       glyph == "╠" || glyph == "╣" || glyph == "╩" ||
                       glyph == "╦" || glyph == "╬" || glyph == "╤" ||
                       glyph == "╧") {
                red = 150; green = 150; blue = 140;
            }
            painted += UI::paintRgb(glyph, red, green, blue);
        }
        return painted;
    };

    for (const std::string& raw : cover) {
        std::string line;
        if (raw.rfind("╔", 0) == 0) {
            line = "╔" + repeatText("═", 68) + "╗";
        } else if (raw.rfind("╚", 0) == 0) {
            line = "╚" + repeatText("═", 68) + "╝";
        } else {
            std::string content = raw;
            if (content.rfind("║", 0) == 0) {
                content.erase(0, 3);
            }
            if (content.size() >= 3 &&
                content.compare(content.size() - 3, 3, "║") == 0) {
                content.erase(content.size() - 3);
            }
            content = UI::fit(content, 68);
            while (!content.empty() && content.back() == ' ') {
                content.pop_back();
            }
            line = "║" + UI::fit(content, 68) + "║";
        }
        frame.addCentered(colorCoverLine(line));
    }
    frame.render();

    UI::waitForEnter(UI::paint("  按回车 > ", UI::Color::BrightGreen));
}

void Game::showEngineLogo() const {
    UI::clearScreen();

    Frame frame;
    frame.addCentered(UI::paint("沉 没 王 都  ·  |引 擎|", UI::Color::Gray));
    frame.addBlank();

    // 按 README 里的不规则 0/9 外框还原：0 在左，9 在右。
    const std::vector<std::string> logo = {
        "                                0000000000000000000000000000000000000000",
        "                       0000000000000000000000000000000000000000000000000000000000",
        "                   00000000000000000000000000000000000000000000000000000000000000000000000000000",
        "                 000000 ██████ ╗ 00000000000000000000000000000000000000000000000000000000",
        "               00000 ██ ╔═════╝ 999999 █ ╗ 999999 █ ╗ 99999999999999999999999999999999999999999999999",
        "              000000 ██ ║ 999999999 ███████ ║9 ███████ ║ 99999999999999999999999999999999999999999",
        "              000000 ██ ║ 99 ██ 9999 ╚ █ ╔╝ 999 ╚ █ ╔╝ 9999999999999999999999999999999999999999999",
        "               00000 ╚██████ ╔═╝ 9999 ╚═╝ 999999 ╚═╝ 9999999999999999999999999999999999999999999999",
        "                000000 ╚═════╝ 000000000000000000000000000000000000000000000000000000000000",
        "                  000000000000000000000000000000000000000000000000000000000000000000000000",
        "                     0000000000000000000000000000000000000000000000000000000000",
        "                              0000000000000000000000000000000000000000"
    };

    const auto colorLogoLine = [](const std::string& raw) {
        // 去掉两个前导空格，最长的一行刚好收进 99 列内容区。
        std::string line = raw;
        for (int trim = 0; trim < 2 && !line.empty() && line.front() == ' '; ++trim) {
            line.erase(line.begin());
        }
        std::string result;
        int column = 0;
        for (std::size_t index = 0; index < line.size();) {
            const unsigned char first = static_cast<unsigned char>(line[index]);
            std::size_t bytes = 1;
            if ((first & 0x80) == 0) {
                bytes = 1;
            } else if ((first & 0xE0) == 0xC0) {
                bytes = 2;
            } else if ((first & 0xF0) == 0xE0) {
                bytes = 3;
            } else {
                bytes = 4;
            }
            const std::string glyph = line.substr(index, bytes);
            const double t = std::min(1.0, static_cast<double>(column) / 98.0);
            if (glyph == "0") {
                // 0 始终是紫色：左侧深紫，向右逐渐变亮。
                const int red = 88 + static_cast<int>((178 - 88) * t);
                const int green = 12 + static_cast<int>((96 - 12) * t);
                const int blue = 198 + static_cast<int>((255 - 198) * t);
                result += UI::paintRgb(glyph, red, green, blue);
            } else if (glyph == "9") {
                // 9 始终是白色：左侧带一点淡紫，向右到纯白。
                const int red = 218 + static_cast<int>((255 - 218) * t);
                const int green = 202 + static_cast<int>((255 - 202) * t);
                result += UI::paintRgb(glyph, red, green, 255);
            } else if (glyph == " ") {
                result += ' ';
            } else {
                result += UI::paint(glyph, UI::Color::BrightYellow);
            }
            ++column;
            index += bytes;
        }
        return result;
    };

    for (const std::string& line : logo) {
        frame.addLine(colorLogoLine(line));
    }

    frame.addBlank();
    frame.addCentered(UI::paint("帝王引擎：C++", UI::Color::BrightYellow));
    frame.addBlank();
    const std::string windowsTop =
        UI::paint("██", UI::Color::BrightRed) + " " +
        UI::paint("██", UI::Color::BrightGreen);
    const std::string windowsBottom =
        UI::paint("██", UI::Color::BrightBlue) + " " +
        UI::paint("██", UI::Color::BrightYellow) + "  " +
        UI::paint("Microsoft Windows", UI::Color::Gray);
    const int windowsWidth = std::max(UI::displayWidth(windowsTop),
                                      UI::displayWidth(windowsBottom));
    frame.addCentered(UI::padRight(windowsTop, windowsWidth));
    frame.addCentered(windowsBottom);

    const std::vector<std::string> decor = {
        "           ||    ||    ||   D     ===          ||                     ___",
        "            || ||  || ||    |   ||   ||    ====||  ||===||  || | ||  |___",
        "             ||     ||      |   ||   ||   ||___||  ||___||   || ||   ___|"
    };
    frame.addBlank();
    for (const std::string& line : decor) {
        frame.addCentered(UI::paint(line, UI::Color::Gray));
    }

    frame.render();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::showHealthReminder() const {
    UI::clearScreen();

    Frame frame;
    frame.addCentered(UI::paint("温 馨 提 醒", UI::Color::BrightYellow, true));
    frame.addBlank();

    const std::vector<std::string> heart = {
        "  ♥     ♥  ",
        " ♥       ♥ ",
        "♥         ♥",
        "♥         ♥",
        " ♥       ♥ ",
        "  ♥     ♥  ",
        "    ♥ ♥    ",
        "     ♥     "
    };
    for (const std::string& line : heart) {
        frame.addCentered(UI::paint(line, UI::Color::BrightRed));
    }

    frame.addBlank();
    frame.addCentered("长时间游玩请记得休息。");
    frame.addCentered("如果出现头晕、眼花、恶心、心悸或手部麻木，请立即停止游戏。");
    frame.addCentered("到通风处坐一会儿，喝点水；症状持续或加重，请及时就医。");
    frame.addBlank();
    frame.addCentered(UI::paint("游戏可以重来，身体只有一次。",
                                UI::Color::BrightYellow));
    frame.addCentered(UI::paint("愿你在王都里走得远，也记得回到地面。",
                                UI::Color::Gray));
    frame.render();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::showPrologueScreen() const {
    showStoryPage(
        "序章 · 封井第 21 天",
        {
            "新国最后的命令是：封井 21 天，等待救援。",
            "今天是第 21 天。井口没有救援，只有终端在重复广播。",
            "你是被强制征来的普通矿工。工牌还在打卡，肺里已经积了灰。",
            "你会的基础术式来自个人天赋和练习；灰肺只会让呼吸更难。"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");

    showStoryPage(
        "蒙太奇 · 第 0—20 天",
        {
            "第 0 天，封井令送到矿场：等 21 天，等救援。",
            "第 3 天，配给减半。有人开始藏粮。",
            "第 7 天，长期接触矿石的工人开始咳嗽。陆医官说病不会传染，也治不好。",
            "第 12 天，霍队反复读妻子的信：女儿阿萤在地面确诊灰肺，在家休养。",
            "第 18 天，风塔的灯第一次中断。井下只收到“线路检修中”。",
            "第 20 天夜里，高塔广播断了。矿区没人知道上面发生了什么。"
        },
        UI::Color::BrightMagenta,
        "  按回车继续 > ");

    showStoryPage(
        "第 21 天 · 没有救援",
        {
            "天亮时，井口没有救援队。日常班次却照旧排了出来。",
            "终端把‘救援倒计时’切成‘封存到期’。",
            "矿工们照常修轨、领粥、检查风道；没人能说清高塔为什么失联。",
            "霍队按名册派出一名矿工，带着报告去问中央要下一步命令。"
        },
        UI::Color::BrightYellow,
        "  按回车继续 > ");
}

bool Game::startFromGate() {
    while (true) {
        renderRoad();

        const int choice = UI::readChoice(UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 1);
        if (choice == 0) {
            showRoadLeaveScreen();
            return false;
        }
        if (choice == -1) {
            return false;
        }

        if (showGatekeeper()) {
            return true;
        }
    }
}

void Game::showRoadLeaveScreen() const {
    UI::clearScreen();

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint("不过，你没有下井。", UI::Color::Gray));
    frame.addBlank();
    frame.addCentered("矿灯在身后慢慢熄灭。");
    frame.addCentered("七号矿场继续等下一班。");
    frame.addBlank();
    frame.renderTypewriter();

    UI::waitForEnter(UI::paint("  按回车离开 > ", UI::Color::Green));
}

void Game::renderRoad() const {
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("下井道 · 井口", UI::Color::BrightCyan),
        UI::paint("工牌：待检验", UI::Color::Gray),
        65);
    frame.addDivider();
    frame.addBlank();

    const std::vector<std::string> playerArt = PlayerSprite::defaultLines();
    const std::vector<std::string>& gateArt = Sprites::door();
    for (int index = 0; index < 4; ++index) {
        const std::string gateLine =
            index < 3
                ? UI::paint(gateArt[static_cast<std::size_t>(index)], UI::Color::Yellow)
                : UI::paint("（我是井口）", UI::Color::Gray);
        frame.addLine(sceneRow(playerArt[static_cast<std::size_t>(index)], 10, gateLine, 84));
    }
    frame.addLine(UI::paint(floorLine(92), UI::Color::Gray));
    frame.addLine(sceneRow(
        UI::paint("矿工", UI::Color::BrightCyan), 10,
        UI::paint("井口", UI::Color::Yellow), 84));

    frame.addBlank();
    frame.addWrapped("冷风从下井道往上灌。井口外堆着没运走的矿石。", "  ");
    frame.addWrapped("井口半塌，门后没有灯。一个残破的工牌机仍守着入口。", "  ");
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 下井   " +
        UI::paint("[0]", UI::Color::BrightYellow) + " 离开游戏");
    frame.render();
}

bool Game::showGatekeeper() {
    std::string message;

    const SaveSummary introSummary = SaveGame::peek();
    const std::vector<std::string> dialogue = gateDialogue(introSummary);
    for (const std::string& line : dialogue) {
        renderGate(introSummary, "", line, false);
        UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
    }

    while (true) {
        const SaveSummary summary = SaveGame::peek();
        renderGate(summary, message, "", true);

        if (summary.valid) {
            const int choice = UI::readChoice(
                UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 2);
            if (choice == 0 || choice == -1) {
                return false;
            }

            if (choice == 1) {
                std::string error;
                std::unique_ptr<Player> loaded = SaveGame::load(error);
                if (loaded) {
                    player_ = std::move(*loaded);
                    resumedFromSave_ = true;
                    return true;
                }
                message = "工牌读取失败：" + error;
                continue;
            }

            std::string registerMessage;
            if (registerNewIdentity(registerMessage)) {
                return true;
            }
            message = registerMessage;
            continue;
        }

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 1);
        if (choice == 0 || choice == -1) {
            return false;
        }

        std::string registerMessage;
        if (registerNewIdentity(registerMessage)) {
            return true;
        }
        message = registerMessage;
    }
}

void Game::renderGate(const SaveSummary& summary, const std::string& message,
                      const std::string& dialogueLine, bool showMenu) const {
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("井口登记处 · 工牌机", UI::Color::BrightCyan),
        UI::paint("工牌检测", UI::Color::Gray),
        65);
    frame.addDivider();
    frame.addBlank();

    std::string cardStatus;
    std::string cardName;
    std::string cardGender;
    std::string cardSpecies;
    std::string cardLevel;
    std::string cardGold;

    if (summary.valid) {
        cardStatus = "临时";
        cardName = summary.name;
        cardGender = summary.gender;
        cardSpecies = summary.species;
        cardLevel = "Lv." + std::to_string(summary.level);
        cardGold = std::to_string(summary.gold);
    } else if (summary.fileExists) {
        cardStatus = "损坏";
        cardName = "无法识别";
        cardGender = "??";
        cardSpecies = "??";
        cardLevel = "--";
        cardGold = "--";
    } else {
        cardStatus = "无";
        cardName = "未登记";
        cardGender = "未登记";
        cardSpecies = "未登记";
        cardLevel = "--";
        cardGold = "--";
    }

    std::vector<std::string> rightRows;
    rightRows.push_back(std::string());
    rightRows.push_back(UI::center(cardBorder(true), 54));
    rightRows.push_back(UI::center(cardLine("工牌  " + cardStatus), 54));
    rightRows.push_back(UI::center(cardLine("工日  021"), 54));
    rightRows.push_back(UI::center(cardLine("姓名  " + cardName), 54));
    rightRows.push_back(UI::center(cardLine("性别  " + cardGender), 54));
    rightRows.push_back(UI::center(cardLine("自报物种  " + cardSpecies), 54));
    rightRows.push_back(UI::center(cardLine("等级  " + cardLevel), 54));
    rightRows.push_back(UI::center(cardLine("金币  " + cardGold), 54));
    rightRows.push_back(UI::center(cardBorder(false), 54));

    const std::vector<std::string>& robot = Sprites::gatekeeper();
    const int robotRows = static_cast<int>(robot.size()) + 1;
    const int rowCount = std::max(robotRows, static_cast<int>(rightRows.size()));

    for (int row = 0; row < rowCount; ++row) {
        std::string left;
        if (row < static_cast<int>(robot.size())) {
            left = UI::center(UI::paint(robot[static_cast<std::size_t>(row)],
                                        UI::Color::Gray), 45);
        } else if (row == static_cast<int>(robot.size())) {
            left = UI::center(UI::paint("工牌机", UI::Color::Yellow), 45);
        }

        const std::string right =
            row < static_cast<int>(rightRows.size())
                ? rightRows[static_cast<std::size_t>(row)]
                : std::string();
        frame.addSplit(left, right, 45);
    }

    frame.addBlank();
    std::vector<int> typedRows;
    if (!dialogueLine.empty()) {
        const int start = frame.rowCount();
        frame.addWrapped(dialogueLine, "  ");
        for (int index = start; index < frame.rowCount(); ++index) {
            typedRows.push_back(index);
        }
    }
    if (!message.empty()) {
        const int start = frame.rowCount();
        frame.addWrapped(message, "  ");
        for (int index = start; index < frame.rowCount(); ++index) {
            typedRows.push_back(index);
        }
    }
    frame.addBlank();
    frame.addDivider();

    if (showMenu) {
        if (summary.valid) {
            frame.addLine(
                UI::paint("[1]", UI::Color::BrightYellow) + " 出示工牌   " +
                UI::paint("[2]", UI::Color::BrightYellow) + " 重新登记工牌   " +
                UI::paint("[0]", UI::Color::BrightYellow) + " 返回下井道");
        } else if (summary.fileExists) {
            frame.addLine(
                UI::paint("[1]", UI::Color::BrightYellow) + " 重新登记工牌   " +
                UI::paint("[0]", UI::Color::BrightYellow) + " 返回下井道");
        } else {
            frame.addLine(
                UI::paint("[1]", UI::Color::BrightYellow) + " 登记工牌   " +
                UI::paint("[0]", UI::Color::BrightYellow) + " 返回下井道");
        }
    }

    if (typedRows.empty()) {
        frame.render();
    } else {
        frame.renderTypewriter(typedRows);
    }
}

std::vector<std::string> Game::gateDialogue(const SaveSummary& summary) const {
    if (summary.valid) {
        return {
            "工牌机：>「工牌登录」<",
            "「新国矿业总局第七矿场，工日 021。」",
            "「封井第 21 天。救援状态：未更新。」",
            "「工牌采用旧式通行签名副本。权限等级：矿区临时劳动户。请上工。」"
        };
    }
    if (summary.fileExists) {
        return {
            "工牌机：>「工牌损坏」<",
            "「劳动账户无法读取。请重新登记。」",
            "「这次别再弄丢了。」"
        };
    }
    return {
        "工牌机：>「没有工牌」<",
        "「新国矿业总局第七矿场。登记劳动账户。」",
        "「姓名、性别、自报物种。工号由系统分配。」"
    };
}

bool Game::registerNewIdentity(std::string& message) {
    const std::string name = readIdentityText("  登记工牌姓名（直接回车取消） > ", 10);
    if (name.empty()) {
        message = "工牌登记取消。";
        return false;
    }

    std::string gender;
    if (!chooseIdentityGender(gender)) {
        message = "工牌登记取消。";
        return false;
    }

    std::string species;
    if (!chooseIdentitySpecies(species)) {
        message = "工牌登记取消。";
        return false;
    }

    Player newPlayer(name);
    newPlayer.setIdentity(gender, species);
    newPlayer.getInventory().add(
        std::make_unique<Potion>("红药水", 8, Potion::Effect::RestoreHp, 15));
    newPlayer.getInventory().add(
        std::make_unique<Potion>("红药水", 8, Potion::Effect::RestoreHp, 15));

    std::string error;
    if (!SaveGame::save(newPlayer, error)) {
        message = "工牌登记失败：" + error;
        return false;
    }

    day_ = 21;
    gameOver_ = false;
    saveStoryProgress(newPlayer.getName(), 0, 0, {}, day_, newPlayer.getOreDisease());
    storyFlags_.clear();

    player_ = std::move(newPlayer);
    resumedFromSave_ = false;
    return true;
}

std::string Game::readIdentityText(const std::string& prompt, int maxWidth) const {
    while (true) {
        std::cout << UI::paint(prompt, UI::Color::BrightGreen);

        std::string line;
        if (!std::getline(std::cin, line)) {
            return std::string();
        }

        const std::string text = trimText(line);
        if (text.empty()) {
            return std::string();
        }
        if (UI::displayWidth(text) > maxWidth) {
            std::cout << "  内容太长，最多 " << maxWidth << " 个显示列。\n";
            continue;
        }
        return text;
    }
}

bool Game::chooseIdentityGender(std::string& gender) const {
    while (true) {
        std::cout << "\n  性别登记：\n";
        std::cout << "  1 男    2 女    3 不明    4 自定义    0 取消\n";

        const int choice = UI::readChoice(
            UI::paint("  选择性别 > ", UI::Color::BrightGreen), 0, 4);
        if (choice == 0 || choice == -1) {
            return false;
        }

        switch (choice) {
            case 1:
                gender = "男";
                return true;
            case 2:
                gender = "女";
                return true;
            case 3:
                gender = "不明";
                return true;
            case 4: {
                const std::string custom =
                    readIdentityText("  自定义性别（留空返回菜单） > ", 6);
                if (custom.empty()) {
                    std::cout << "  自定义性别不能为空。\n";
                    continue;
                }
                gender = custom;
                return true;
            }
            default:
                break;
        }
    }
}

bool Game::chooseIdentitySpecies(std::string& species) const {
    while (true) {
        std::cout << "\n  物种登记：\n";
        std::cout << "  1 人类   2 精灵   3 兽人   4 机械   5 亡灵   6 自定义   0 取消\n";

        const int choice = UI::readChoice(
            UI::paint("  选择物种 > ", UI::Color::BrightGreen), 0, 6);
        if (choice == 0 || choice == -1) {
            return false;
        }

        switch (choice) {
            case 1:
                species = "人类";
                return true;
            case 2:
                species = "精灵";
                return true;
            case 3:
                species = "兽人";
                return true;
            case 4:
                species = "机械";
                return true;
            case 5:
                species = "亡灵";
                return true;
            case 6: {
                const std::string custom =
                    readIdentityText("  自定义物种（留空返回菜单） > ", 10);
                if (custom.empty()) {
                    std::cout << "  自定义物种不能为空。\n";
                    continue;
                }
                species = custom;
                return true;
            }
            default:
                break;
        }
    }
}

void Game::showCityEntryNarration() const {
    UI::clearScreen();

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint("工日 021 · 七号矿场", UI::Color::BrightCyan));
    frame.addBlank();
    frame.addCentered("你不是自愿报名的矿工；征工名册把你送进了七号井。");
    frame.addCentered("有人修轨，有人领粥，商店照常开门，风塔的维修铃却没有回音。");
    frame.addCentered("矿工之间用名字说话，终端只认工牌和班次。");
    frame.addCentered("灰肺是长期直接接触矿石留下的病，不会在人与人之间传染。");
    frame.addCentered("有人避开咳嗽的病工，也有人把水壶递过去；矿镇并不是一种声音。");
    frame.addBlank();
    frame.addCentered(UI::paint(player_.getName() + "，欢迎上工。",
                                UI::Color::BrightYellow));
    frame.addCentered(UI::paint("工牌：" + player_.getName() + " · " +
                                player_.getGender() + " · " + player_.getSpecies(),
                                UI::Color::Gray));
    frame.addBlank();
    frame.renderTypewriter();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::showTowerAssignment() {
    if (hasStoryFlag("main.assignment")) {
        return;
    }

    showStoryPage(
        "工单 · 最后一份申请",
        {
            "这班轮到你送件。霍队把矿况报告、应急配给申请和一封家书装进文件袋。",
            "霍队：把报告送到风塔上层的调度窗口，拿回调度印。应急仓才算能开。",
            "你：要是没人签呢？",
            "霍队：那就把空白带回来。让我知道，是没人签，不是你没去。",
            "家书是妻子寄来的。阿萤在地面的家里休养，接触矿石后得了灰肺；妻子照看她。",
            "霍队没说这封信一定要送到谁手里，只把文件袋递给了你。"
        },
        UI::Color::BrightYellow,
        "  按回车继续 > ");
    setStoryFlag("main.assignment");
    unlockJournal("main.assignment");
}

void Game::showReawakening() const {
    showStoryPage(
        "梦 · 停在半空的升降笼",
        {
            "你梦见风塔的升降笼停在半空，铃绳轻轻晃，却没有响。",
            "矿灯照见一张没填完的工单，名字栏里写着你的名字。",
            "没有人从梦里叫你回去；只有终端一遍遍报着工日。"
        },
        UI::Color::BrightMagenta,
        "  按回车继续 > ");

    showStoryPage(
        "醒来 · 工棚",
        {
            "你在工棚的铺位上醒来。矿灯快灭了，工牌压在胸口。",
            "梦里的铃声没有变成真的。你的工牌只是劳动账户，不替你作决定。",
            "今天是第 " + std::to_string(day_) + " 天。救援没来，配给只剩 " +
                std::to_string(rationDays(day_)) + " 天。",
            "你咳了一声，掌心有灰。"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");

    std::vector<std::string> memory = {
        "你想起井口登记处、工牌机和那个还在报工日的终端。",
        "工牌记下了你做过的工，却没有替你签下一张命令。",
        "你可以停下，也可以继续；每个选择都要由活着的人承担。"
    };

    if (storyStage_ >= kStoryClueCount + 1) {
        memory.push_back("你记得自己已经在红门前作出选择，旧机器仍在运转。");
    } else if (storyStage_ == kStoryClueCount) {
        memory.push_back("你记得红门已经打开，维护接口仍在本地运行。");
    } else if (storyStage_ > 0) {
        memory.push_back("你记得自己已经往下走过 " + std::to_string(storyStage_) +
                         " 个采掘面。");
    } else {
        memory.push_back(hasStoryFlag("main.receipt")
                             ? "你记得空白回执已经带回矿区，测路班仍没有交班。"
                             : "你记得文件袋里的报告，还没有送到高塔。");
    }
    memory.push_back("矿灯噼啪响了一声。你站起来，先看今天的工单。");

    showStoryPage("回忆 · 来时的路", memory, UI::Color::BrightYellow,
                  "  按回车继续 > ");
}

void Game::showEnterRuinsCutscene() const {
    UI::clearScreen();

    Frame frame(105);
    frame.addBlank();
    frame.addBlank();
    frame.addCentered(UI::paint(storyStage_ == 0 ? "你推开工棚后的矿道门。" : "你再次推开矿道门。",
                                UI::Color::BrightCyan));
    frame.addBlank();

    const std::vector<std::string> playerArt = PlayerSprite::lines(player_);
    const std::vector<std::string>& doorArt = Sprites::door();
    for (int index = 0; index < 4; ++index) {
        const std::string doorLine =
            index < 3 ? UI::paint(doorArt[static_cast<std::size_t>(index)], UI::Color::Yellow)
                      : std::string();
        frame.addColumns(
            UI::center(playerArt[static_cast<std::size_t>(index)], 49),
            UI::center(doorLine, 50),
            49);
    }

    frame.addBlank();
    frame.addCentered("潮湿的冷风从地底吹来，头灯猛地朝深处倾斜。");
    frame.addCentered("矿车轨道在脚下震了一下。你沿巷道走进旧王都矿层。");
    frame.addCentered(storyStage_ == 0
                          ? "霍队让你找测路图；这份工单写的是巡检，不是逃亡。"
                          : "矿壁浮灰落在手套上。口罩挡不住每一粒，灰肺不会因此变轻。");
    frame.addCentered("矿石粉尘沾在袖口，长期直接接触会加重病情。");
    frame.addBlank();
    frame.addBlank();
    frame.render();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

bool Game::showStoryBeat() {
    if (storyStage_ >= kStoryClueCount) {
        return false;
    }

    const StoryClue& clue = storyClues()[static_cast<std::size_t>(storyStage_)];
    const std::string title = "线索 " + std::to_string(storyStage_ + 1) + "/" +
                              std::to_string(kStoryClueCount) + " · " + clue.location;

    showStoryPage(title, clue.discovery, UI::Color::BrightCyan,
                  "  按回车查看残存记录 > ");

    std::vector<std::string> record = clue.record;
    record.push_back("");
    record.insert(record.end(), clue.reaction.begin(), clue.reaction.end());
    showStoryPage("残存记录 · " + clue.location, record, UI::Color::BrightYellow,
                  "  按回车继续 > ");

    ++storyStage_;
    player_.addOre(2);
    if (player_.getOreDisease() >= 30) {
        unlockJournal("ore.lung");
    }
    saveStoryProgress(player_.getName(), storyStage_, storyEnding_, storyFlags_,
                      day_, player_.getOreDisease());
    unlockJournal("clue." + std::to_string(storyStage_));
    return true;
}

bool Game::hasStoryFlag(const std::string& flag) const {
    return storyFlags_.find(flag) != storyFlags_.end();
}

void Game::setStoryFlag(const std::string& flag) {
    if (storyFlags_.insert(flag).second) {
        saveStoryProgress(player_.getName(), storyStage_, storyEnding_, storyFlags_,
                          day_, player_.getOreDisease());
    }
}

bool Game::hasRelic() const {
    const auto& items = player_.getInventory().getItems();
    for (const std::unique_ptr<Item>& item : items) {
        if (item->getKind() == ItemKind::Relic) {
            return true;
        }
    }
    return false;
}

bool Game::takeRelic(std::string& relicName) {
    Inventory& inventory = player_.getInventory();
    for (int index = 0; index < inventory.size(); ++index) {
        const Item* item = inventory.getItem(index);
        if (item != nullptr && item->getKind() == ItemKind::Relic) {
            relicName = item->getName();
            inventory.takeItem(index);
            return true;
        }
    }
    return false;
}

void Game::showAreaIntro(int stage) const {
    const AreaInfo& area = areaForStage(stage);
    showStoryPage(area.act + " · " + area.name, area.intro, UI::Color::BrightCyan,
                  "  按回车深入 > ");
}

void Game::showCoreSealedScene() const {
    std::vector<std::string> lines;
    lines.push_back(endingCoreLine(storyEnding_));
    lines.push_back("你站在红门前。识别装置已经熄灭，维护接口不再响应。");

    if (storyEnding_ == 4) {
        lines.push_back("你已经走出王都，没有回头确认矿镇后来怎么决定。");
    } else if (storyEnding_ == 2) {
        lines.push_back("空白回执留在大灶桌上；每个人仍要自己回答下一班怎么办。");
    } else if (storyEnding_ == 3) {
        lines.push_back("带回去的粮和药只能缓一阵，灰肺仍不可逆。");
    } else {
        lines.push_back("矿镇的灯还亮着，仓钥匙仍在霍队手里。");
    }

    showStoryPage("核心 · 终幕之后", lines, UI::Color::Gray,
                  "  按回车返回工棚 > ");
}

void Game::advanceDay(int amount) {
    if (amount <= 0) {
        return;
    }
    day_ = std::min(36, day_ + amount);
    saveStoryProgress(player_.getName(), storyStage_, storyEnding_, storyFlags_,
                      day_, player_.getOreDisease());
}

bool Game::checkDayLimit() {
    if (day_ >= 36 && storyStage_ < kStoryClueCount) {
        showLightsOutEnding();
        return true;
    }
    return false;
}

void Game::showLightsOutEnding() {
    std::vector<std::string> lines = {
        "工日 036。配给与备用电源耗尽。",
        "风塔的灯灭了。终端最后一条广播是：请保持工牌登录。"
    };
    if (hasStoryFlag("main.receipt")) {
        lines.push_back("空白回执留在矿镇，中央没有派来新的命令。");
    } else {
        lines.push_back("送往高塔的报告还没有拿到回执，矿镇也没有等到救援。");
    }
    lines.push_back("留下的人必须在黑暗里处理仓库、班次和下一条路。");

    showStoryPage(
        "终端 · 熄灯",
        lines,
        UI::Color::Gray,
        "  按回车结束 > ");
    gameOver_ = true;
}

bool Game::enterCore() {
    showStoryPage(
        "终幕 · 红门",
        {
            "红门在你面前打开。热浪让空气变得扭曲。",
            "大厅中央是一台仍在运转的旧设备，管线接进王都地基深处。",
            "墙上的记录没有给出完整解释；只有震动、故障和一次次维护请求。"
        },
        UI::Color::BrightRed,
        "  按回车继续 > ");

    showStoryPage(
        "旧系统留下的声音",
        {
            "一段旧录音从墙内终端播放出来，没有叫你的名字。",
            "“封存状态失效。可选操作：熄灭、稳定、摧毁、离开。”",
            "“任何操作都不代表地面的人已经同意。”",
            "识别装置补充：签名有效；中央授权缺失。"
        },
        UI::Color::BrightYellow,
        "  按回车走到红门前 > ");

    while (true) {
        UI::clearScreen();

        Frame frame;
        frame.addBlank();
        frame.addCentered(UI::paint("终幕 · 你能带走什么", UI::Color::BrightYellow, true));
        frame.addBlank();
        frame.addWrapped("旧录音没有认出你。封存骑士挡在控制台前，仍按它的旧职责行动。", "  ");
        frame.addWrapped("工牌只让你走到这里，没有给你替矿区或王都发令的权力。", "  ");
        frame.addBlank();
        frame.addLine("[1] 封井：封住通往旧城深处的维护口，暂时不公开高塔所见");
        frame.addLine("[2] 公开：把空白回执、清洗记录和伤亡报告带回矿镇");
        frame.addLine("[3] 带药/带矿：带回矿样，换粮与缓解病痛的药");
        frame.addLine("[4] 独自离开：沿旧检修路离开王都，不替矿镇作决定");
        frame.addLine("[0] 暂时离开");
        frame.addBlank();
        frame.render();

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 4);
        if (choice == 0 || choice == -1) {
            return false;
        }

        if (choice == 3) {
            player_.addOre(10);
        }
        showEnding(choice);
        storyEnding_ = choice;
        storyStage_ = kStoryClueCount + 1;
        saveStoryProgress(player_.getName(), storyStage_, storyEnding_, storyFlags_,
                          day_, player_.getOreDisease());
        return true;
    }
}

void Game::showEnding(int choice) {
    std::string title;
    std::string epilogueTitle;
    std::string terminalState;
    UI::Color color = UI::Color::BrightYellow;
    std::vector<std::string> first;
    std::vector<std::string> second;

    switch (choice) {
        case 1:
            title = "结局 · 封井";
            epilogueTitle = "尾声 · 封井";
            terminalState = "状态：封井 / 备注：等待中央回执";
            color = UI::Color::BrightYellow;
            first = {
                "你协助封住通往旧王都维护区的路，没有公开高塔里的清洗记录。",
                "霍队接过空白回执，收回钥匙；没有调度印，他仍不敢打开应急仓。",
                "他没有再说“中央会批准”。下一班仍由他亲自排。"
            };
            second = {
                "矿镇暂时照旧分配剩下的口粮，封井只挡住了更深的路。",
                "有人继续服从，有人不再相信；霍队仍把信写给地面的妻女。",
                "没有回信，不等于你知道她们后来怎样。"
            };
            break;

        case 2:
            title = "结局 · 公开";
            epilogueTitle = "尾声 · 公开";
            terminalState = "状态：公开 / 备注：中央无回应";
            color = UI::Color::BrightCyan;
            first = {
                "你把空白回执、控制单元的清洗记录和纸库伤亡报告摊在大灶桌上。",
                "有人要求开仓，有人追问霍队为什么还排班，也有人只想带家人离开。",
                "霍队没有宣布新规，也没有把枪交出去；他承认中央已经没人替他签字。"
            };
            second = {
                "有人留下来分粮，有人离开，有人仍不信这份报告。",
                "矿镇没有因为知道真相就变成一个声音。",
                "终端还在报工日，中央没有回应。"
            };
            break;

        case 3:
            title = "结局 · 带药/带矿";
            epilogueTitle = "尾声 · 带药/带矿";
            terminalState = "状态：带矿 / 备注：灰肺不可逆";
            color = UI::Color::BrightRed;
            first = {
                "你带回一批矿样。粉尘透过手套，灰肺又重了一些。",
                "老鸦拿粮、灯油和只能缓解症状的药来换；没有人说那是治愈。",
                "矿镇的灯能多亮一阵，你的咳嗽不会因此消失。"
            };
            second = {
                "霍队把一包药和一封信交给老鸦，请他带去地面。",
                "老鸦没有保证能找到阿萤；她的病也不会因这包药痊愈。",
                "矿镇多了些口粮，旧设备仍在运转，下一班是否继续由留下的人决定。"
            };
            break;

        default:
            title = "结局 · 独自离开";
            epilogueTitle = "尾声 · 独自离开";
            terminalState = "状态：离开 / 备注：收件人缺席";
            color = UI::Color::Gray;
            first = {
                "你沿旧检修路回到地面，没有替矿镇作决定。",
                "霍队没有追来；他还要管仓库、班次和留下的人。",
                "你带着那张空白回执走向王都外的第一段路。"
            };
            second = {
                "故事停在城外，路上有什么没有被写下来。",
                "终端把你的劳动账户标成“离岗”，收件人一栏仍是空的。",
                "霍队、妻女和矿镇的后续，都留在你不知道的那一边。"
            };
            break;
    }

    showStoryPage(title, first, color, "  按回车继续 > ");
    showStoryPage(epilogueTitle, second, color, "  按回车查看终端 > ");
    showStoryPage(
        "终端记录",
        {
            "工日 " + std::to_string(day_) + "。",
            terminalState + "。",
            "灰肺 " + std::to_string(player_.getOreDisease()) + "/100（" +
                oreStageName(player_.getOreDisease()) + "）。"
        },
        UI::Color::Gray,
        "  按回车返回工棚 > ");
}

void Game::renderCamp(const std::string& message) const {
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("矿镇 · 工棚", UI::Color::BrightCyan),
        UI::paint("金币 " + std::to_string(player_.getGold()) +
                  "    背包 " + std::to_string(player_.getInventory().size()) + "/" +
                  std::to_string(player_.getInventory().capacity()),
                  UI::Color::Yellow),
        65);
    frame.addDivider();
    frame.addBlank();

    const std::vector<std::string> playerArt = PlayerSprite::lines(player_);
    const std::vector<std::string>& fireArt = Sprites::campfire();
    for (int index = 0; index < 4; ++index) {
        frame.addColumns(
            UI::center(playerArt[static_cast<std::size_t>(index)], 49),
            UI::center(UI::paint(fireArt[static_cast<std::size_t>(index)],
                                 UI::Color::BrightYellow), 49),
            49);
    }
    frame.addColumns(
        UI::center(UI::paint(player_.getName(), UI::Color::BrightCyan), 49),
        UI::center(UI::paint("矿灯", UI::Color::Yellow), 49),
        49);

    frame.addBlank();

    frame.addLine(UI::paint(player_.getName(), UI::Color::BrightCyan) +
                  "  Lv." + std::to_string(player_.getLevel()));
    frame.addLine(
        "HP " + UI::bar(player_.getHp(), player_.getMaxHp(), 30,
                        UI::healthColor(player_.getHp(), player_.getMaxHp())) +
        "  " + std::to_string(player_.getHp()) + "/" + std::to_string(player_.getMaxHp()));
    frame.addLine(
        "MP " + UI::bar(player_.getMp(), player_.getMaxMp(), 30, UI::Color::BrightBlue) +
        "  " + std::to_string(player_.getMp()) + "/" + std::to_string(player_.getMaxMp()));
    frame.addLine(
        "EXP " + UI::bar(player_.getExperience(), player_.getExperienceToNextLevel(), 30,
                         UI::Color::BrightMagenta) +
        "  " + std::to_string(player_.getExperience()) + "/" +
        std::to_string(player_.getExperienceToNextLevel()));
    frame.addLine("工日 " + std::to_string(day_) + " / 36    配给 " +
                  std::to_string(rationDays(day_)) + " 天    灰肺 " +
                  std::to_string(player_.getOreDisease()) + "/100");

    std::string objective;
    if (storyStage_ >= kStoryClueCount + 1) {
        objective = endingObjective(storyEnding_);
    } else if (storyStage_ == kStoryClueCount) {
        objective = "红门已开启";
    } else if (storyStage_ == 0 && !hasStoryFlag("main.receipt")) {
        objective = "送矿况报告到风塔调度处";
    } else if (storyStage_ == 0 && hasStoryFlag("main.receipt")) {
        objective = "巡检：寻找失踪测路班的路线图";
    } else {
        objective = "下一层：" + areaForStage(storyStage_).name;
    }
    frame.addLine("矿层线索 " + std::to_string(std::min(storyStage_, kStoryClueCount)) +
                  "/" + std::to_string(kStoryClueCount) + "    " + objective);
    frame.addLine(UI::paint(shopAvailable_ ? "今日：老鸦从风塔进来，带了货。"
                                           : "今日：老鸦没来，只有配给站。",
                            UI::Color::Gray));

    frame.addDivider();
    frame.addLine(UI::paint("工棚记事", UI::Color::Gray));
    std::vector<int> typedRows;
    if (message.empty()) {
        if (storyStage_ >= kStoryClueCount + 1) {
            frame.addLine(endingCampLine(storyEnding_));
        } else if (storyStage_ == kStoryClueCount) {
            frame.addLine("红门已经打开。你可以进去做出选择。");
        } else if (storyStage_ == kStoryClueCount - 1) {
            frame.addLine("封存骑士守在红门前。它还在等。");
        } else if (storyStage_ == 0 && !hasStoryFlag("main.receipt")) {
            frame.addLine("霍队的文件袋还在你手里。先把报告送到风塔上层。");
        } else if (storyStage_ == 0 && hasStoryFlag("main.receipt")) {
            frame.addLine("空白回执压在桌上。霍队要你找回测路图，确认旧检修路。");
        } else if (player_.getOreDisease() >= 60) {
            frame.addLine("陆医官说：只能缓解，不能治。");
        } else {
            frame.addLine("矿灯噼啪作响，井口就在不远处。");
        }
    } else {
        const int start = frame.rowCount();
        frame.addWrapped(message, "· ");
        for (int index = start; index < frame.rowCount(); ++index) {
            typedRows.push_back(index);
        }
    }

    frame.addDivider();
    const std::string shopLabel = shopAvailable_ ? "配给站" : "黑市交易";
    const UI::Color talkColor =
        survivorTalked_ ? UI::Color::Gray : UI::Color::BrightYellow;
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 查看状态   " +
        UI::paint("[2]", UI::Color::BrightYellow) + " 背包   " +
        UI::paint("[3]", UI::Color::BrightYellow) + " " + shopLabel + "   " +
        UI::paint("[4]", talkColor) + " " + UI::paint("交谈", talkColor));

    std::string exploreLabel = "下井";
    if (storyStage_ >= kStoryClueCount + 1) {
        exploreLabel = "回望红门";
    } else if (storyStage_ == kStoryClueCount) {
        exploreLabel = "进入核心";
    }
    frame.addLine(
        UI::paint("[5]", UI::Color::BrightYellow) + " 见闻   " +
        UI::paint("[6]", UI::Color::BrightYellow) + " " + exploreLabel + "   " +
        UI::paint("[7]", UI::Color::BrightYellow) + " 歇一班   " +
        UI::paint("[0]", UI::Color::BrightYellow) + " 返回中庭（自动存档）");

    if (typedRows.empty()) {
        frame.render();
    } else {
        frame.renderTypewriter(typedRows);
    }
}

void Game::renderCorridor(int floor, int depth, int areaStage,
                          int playerScreen, int camera,
                          const std::vector<std::string>* previewArt,
                          UI::Color previewColor) const {
    UI::clearScreen();

    const AreaInfo& area = areaForStage(areaStage);

    Frame frame;
    frame.addColumns(
        UI::paint(area.act + " · " + area.name + " · 第 " +
                      std::to_string(floor) + " 层",
                  UI::Color::BrightCyan),
        UI::paint("深度 " + std::to_string(depth) + "    线索 " +
                      std::to_string(std::min(storyStage_, kStoryClueCount)) +
                      "/" + std::to_string(kStoryClueCount),
                  UI::Color::Gray),
        60);
    frame.addDivider();
    frame.addBlank();

    const std::vector<std::string> playerArt = PlayerSprite::lines(player_);

    // 6 行通道画面：0—1 火把，2—5 角色 / 事件，随后是地面横线。
    constexpr int kSceneRows = 6;
    std::vector<std::string> scene(kSceneRows);

    const auto put = [&](int row, int column, const std::string& text) {
        if (row < 0 || row >= kSceneRows || column < 0 || column >= 99) {
            return;
        }
        appendAtColumn(scene[static_cast<std::size_t>(row)], text, column);
    };

    // 三支火把把画面分成四块：15 / 45 / 75 为世界坐标，镜头移动时整体左移。
    for (int worldX = 15; worldX < 300; worldX += 30) {
        const int screenX = worldX - camera;
        if (screenX < 0 || screenX >= 99) {
            continue;
        }
        put(0, screenX, UI::paint("火", UI::Color::Yellow));
        put(1, screenX, UI::paint("把", UI::Color::Yellow));
    }

    // 角色从第二行开始，避开头和火把“把”字共行造成的错位。
    for (int index = 0; index < 4; ++index) {
        put(2 + index, playerScreen, playerArt[static_cast<std::size_t>(index)]);
    }

    // 预显示事件画在右侧，底部贴着地面横线；陷阱和塌方不预显示。
    if (previewArt != nullptr && !previewArt->empty()) {
        int artWidth = 0;
        for (const std::string& line : *previewArt) {
            artWidth = std::max(artWidth, UI::displayWidth(line));
        }
        const int previewX = 90 - camera - artWidth / 2;
        const int artRows = static_cast<int>(previewArt->size());
        const int startRow = 6 - artRows;
        if (previewX >= 0 && previewX + artWidth < 99) {
            for (int index = 0; index < artRows; ++index) {
                const int row = startRow + index;
                if (row < 0 || row >= 6) {
                    continue;
                }
                put(row, previewX,
                    UI::paint(UI::center(
                                  (*previewArt)[static_cast<std::size_t>(index)],
                                  artWidth),
                              previewColor));
            }
        }
    }

    for (const std::string& row : scene) {
        frame.addLine(row);
    }

    frame.addLine(UI::paint(floorLine(92), UI::Color::Gray));
    frame.addLine(sceneRow(
        UI::paint(player_.getName(), UI::Color::BrightCyan), playerScreen,
        UI::paint("通道", UI::Color::Yellow), 84));

    frame.addBlank();
    frame.addWrapped("头灯照亮一截湿冷的矿道。前面没有固定的门，只有更深处的黑暗。", "  ");
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 继续前进   " +
        UI::paint("[2]", UI::Color::BrightYellow) + " 查看状态   " +
        UI::paint("[3]", UI::Color::BrightYellow) + " 背包   " +
        UI::paint("[4]", UI::Color::BrightYellow) + " 返回工棚");

    frame.render();
}

void Game::handleCorridorTrap(int floor) {
    const int rawDamage = 2 + std::max(0, floor) + Random::integer(0, 2);
    const int hpBefore = player_.getHp();
    const int damage = std::min(rawDamage, std::max(0, hpBefore - 1));
    const int lost = player_.takeDamage(damage);

    showStoryPage(
        "通道 · 陷阱",
        {
            "脚下的石板突然下陷，锈蚀的尖刺从缝里刺出来。",
            "你损失了 " + std::to_string(lost) + " 点 HP。",
            lost == 0 ? "你勉强避开了要害。" : "伤口不深，但血腥味会招来东西。"
        },
        UI::Color::BrightRed,
        "  按回车继续 > ");
}

void Game::handleCorridorCaveIn(int floor, int& nextFloor) {
    nextFloor = floor + 1;
    const int rawDamage = 3 + std::max(0, floor) + Random::integer(0, 2);
    const int hpBefore = player_.getHp();
    const int damage = std::min(rawDamage, std::max(0, hpBefore - 1));
    const int lost = player_.takeDamage(damage);

    showStoryPage(
        "通道 · 塌方",
        {
            "头顶的支撑结构发出断裂声。你来不及后退。",
            "碎石把你推向下一层。你损失了 " + std::to_string(lost) + " 点 HP。",
            "灰尘散去时，你落在第 " + std::to_string(nextFloor) + " 层。"
        },
        UI::Color::BrightYellow,
        "  按回车继续 > ");
}

void Game::showHangedCorpseCG() const {
    UI::clearScreen();

    Frame frame;
    const std::vector<std::string> art = {
        "hbddbbbbhhhabaahaaaaaaaaaaaaaaaaaaaaaaahaabhhhahhkkhhkkkkbbkkkkbkkhkkkhhkkahhahahhaahaaaaakkppddkbd",
        "ddhbdkbdkhkakaaaaaaaaaaahhkaaaaaaaaaaaahhabbkhhbdpdbbbpbbpbkbadpbdbdbbkkddaaahkaaahakahhhkkkkdqqhbp",
        "wdppdhbqkhdhbaakhaaaaaakhkhkhaaaaaaaaaahdkpdddbqmpqwqwqqqpdhkbdmZqpmqpdpbdhhaahkaahhhhkkhbkbpqwmkbb",
        "dbqpqwpqhkdbdaakdaahaakbkahkkkbhahaaaahbhbpqwpqqOJOmOwqZmkwkbmw0QXOmZqqhqbdbkbkbhdhhhkbbpbkpwbbqmqb",
        "pppqwpqmkkpbphkbkakhhakkbdbdbbbkhkkkkZphbdqOmqwpLQJZQQOQ0Zmp0qLCciJ0CCQqqppdbbbbhkkkhdbqddkkpmqpwwb",
        "hbmwqwqOmkwddakpbhbabhbdbdddbddkkkbqbZbkkdmQp0pZQCc0QL0QOXQZC0JvrU|YcZQkmwqqppppbkbdkpddbmdbbQwwOmd",
        "dq0ZmwwbqkwdqkbddahaaakbdbhkbppdkbwwbqhkdwbZqdZOYYCqLzJXC0Z0UvJYunhOv00LpqkkkddkhkkhbppqkmbbwLOpqZd",
        "ZwLZLqqwqbwbppmwbddaaakZdOdqbpdpdpmdwmOkdppkOqphUJOmJYQuOUCZmp0zx0hhLLOZwqphhqpddadkqdpZbOkbOOOwqdm",
        "QmULJCmwpbUbOqbbpbhbakhwpZpLbwqqmwZ0pwwmbQmCJZ0Lm0wZQJQJ0OwwOL0QOpdpqw0ZpkOphdbmwhdbqpwZpmbbqOOmCkm",
        "cczYCi-wwbZhOpZdwqkhhdbbwQZdwpOqLqLmdZcnmZm00ppqmw0CQ0U0ZQLUfwhkdZqbZmOhkabpahbpwbqwpqZZbZqqZ1ZQLdp",
        "XYvL~zmQZOmbOOQmdpdhhqqZJmkhwZZQXQ00pphqOLcjzqhkkkChj\\f/zJCkaaaahbdbbbpmpdhwpwOdmZwqkqz0pQwbZiuLjYJ",
        "00LLahO0Cd0tnjJw+dphqmmZwbqZZwOO+i{cQdhbbwpObpkkhkq\\fkwLmZkaahdhqpdqmbdZpbpkmpOwmZmQX0uYXzC00zzJxYX",
        "wpQOhq0LUbYUYzJ}YdbqOqwQZZpZqZOJbkuZOLbbhkkbdbqw0OvULqdbkhaqbkZdmdbbppdqhadwwbQC0qpm>0\\vnCC0wqawdqQ",
        "pdmabhkphppkpUdkpqZwqmqqZdmOdkOmpmwqqpqddmbbahaOQvcULahbbdwdmkOq0mddqdOqkpbm0O0pLq0OhZCOddLCQObhkap",
        "mkhhbbqdhdbhbp0kqwww00OmkwdbOpdbbbwdZbdqdmqpdhaL0YzcudpqOwqdpqkpdhbbhkw0bwqkmZZOwqbpbphZqmwmwwmadaw",
        "qqdwhdqbbmqkZpwqdqpdOqqwmwpqbbkhbbbkwqqmmbpkbhhXzCzfYObwwqhaQOdZphpbkkZmmhkmddqdwwkpbhkwmmqw0mmmmhp",
        "khahaaabdhbhpwqphmOqpwpmqmbdkppdqkkawdpwwqbbkhzuzfCUXCqmmpbdpmbwmhkhhddwm0wqpkmdbZbmbdhbqwkwdqmqaah",
        "bqkpaakhqahhwddkkhdkqdwwmbbddpddkddbwhpbZpphbkCuQzUuvmpO0QkapqkqpahpadZmqqpaaaaadwwbbdabQhaaahbZdbd",
        "pbdkaawhpapwhdbhkhhhdappdbdbbwdpphpqhaqbdbwqbhZvzaCuQpmbhkaaqpppbpkdaapbOaahhkdkkahdakk0ZaabppZdpdb",
        "hdkbaaadhdkpqpdkbkhakakdbdpphbpbkkkdaapbqddbahhmmaCYakpdhbaapwkdwkpqpqqwpahdZppbpbpddkdwkaawqqmaqkb",
        "hkhkhaqkbbhqabhhdhhahdqbhhqpddpbbpdqppkpbqhpkkahpahpabwhkpdqwpdwdhkdawmZhhdqpmqdpqhhahqqkaamOZdakkk",
        "dakdaaaahaaaaaaahpadpwbhkkbddpddkbkbqbddpqddhaabZabOZhqbhpppqdqkddbdbbbdbhqqwppwqpkbkkbpddbwqphapqd",
        "kabaaaaaaaaaqaaahahkadbkkdbbhdkppdbbbbbppdOkhaahmadmhadhhppqbpbdkakbbdbhkapmppqZddhhhkkbdkhpqQbadkb",
        "habaaaaaaaaakaakaakhadkabhbkhqhhbbbkbhhpwkhdhhaaqhwqaahhhwbhppbkbhbbdbkkdaZhqkkkaaakhkhkbqbhppwdbbb",
        "hhhaaaaaaaaaaaahahahabkaaaahaaaaakkbkhhkahhhhaaabLZbabahkhbbdbdkkkpaqqhbbaaahhkdqkkhhahbhaadppbakkb",
        "khhaaaaaaaaaaaaahpdhahahahaaahahkhahhahhhhkaaaaaqk0haadhhhakhbkhkkkhhhhkkaabkhhbhkhhaakahaaahdbhhka",
        "hhaaaaaaaaaaaaaaakhhabkbbkkbbkbbkdbdkmmmqqqbhhaaakhahhhbhkdbkhkdqwpbkpqqdpddkdhhhkhhhhaahaaakbkakhh",
        "hhaaaaaaaaaaaaakaahbdddbwwpmqmppmZZZqOpZ0Zmb0bpppqqO0ZZmmpZqpmZZOZmwppmqmqqpmpqqwwpkdbkkkpbbahhahkh"
    };
    struct CorpseTone {
        int red;
        int green;
        int blue;
    };
    const auto corpseTone = [](char character) -> CorpseTone {
        // 火把、绳索和少量高光保留一点暖色。
        if (character == '\\' || character == '/' || character == '|' ||
            character == '{' || character == '}' || character == '>' ||
            character == '~' || character == '+' || character == '-' ||
            character == '1') {
            return {188, 118, 54};
        }

        double density = 0.55;
        switch (character) {
            case 'a': density = 0.08; break;
            case 'h': density = 0.16; break;
            case 'b': density = 0.26; break;
            case 'd': density = 0.32; break;
            case 'k': density = 0.38; break;
            case 'p': density = 0.46; break;
            case 'q': density = 0.54; break;
            case 'w': density = 0.62; break;
            case 'm': density = 0.68; break;
            case 'Z': density = 0.78; break;
            case 'O': density = 0.82; break;
            case 'Q': density = 0.90; break;
            case '0': density = 0.95; break;
            case 'L': density = 0.86; break;
            case 'C': density = 0.80; break;
            case 'J': density = 0.78; break;
            case 'Y': density = 0.74; break;
            case 'U': density = 0.72; break;
            default: break;
        }

        struct Stop {
            double at;
            int red;
            int green;
            int blue;
        };
        static const Stop stops[] = {
            {0.00, 26, 33, 29},
            {0.22, 42, 54, 44},
            {0.42, 64, 60, 46},
            {0.58, 88, 78, 60},
            {0.74, 120, 122, 110},
            {0.88, 158, 160, 148},
            {1.00, 190, 184, 160}
        };
        constexpr int kStopCount = static_cast<int>(sizeof(stops) / sizeof(stops[0]));
        for (int index = 0; index < kStopCount - 1; ++index) {
            if (density <= stops[index + 1].at) {
                const double span = stops[index + 1].at - stops[index].at;
                const double ratio = span > 0.0
                                         ? (density - stops[index].at) / span
                                         : 0.0;
                return {
                    stops[index].red +
                        static_cast<int>((stops[index + 1].red - stops[index].red) * ratio),
                    stops[index].green +
                        static_cast<int>((stops[index + 1].green - stops[index].green) * ratio),
                    stops[index].blue +
                        static_cast<int>((stops[index + 1].blue - stops[index].blue) * ratio)
                };
            }
        }
        return {stops[kStopCount - 1].red, stops[kStopCount - 1].green,
                stops[kStopCount - 1].blue};
    };

    for (const std::string& line : art) {
        std::string painted;
        painted.reserve(line.size() * 24);
        for (char character : line) {
            if (character == ' ') {
                painted += ' ';
                continue;
            }

            const CorpseTone tone = corpseTone(character);
            painted += UI::paintRgb(std::string(1, character),
                                    tone.red, tone.green, tone.blue);
        }
        frame.addLine(painted);
    }
    frame.render();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::handleCorridorCorpse() {
    const bool storyCorpse = !hasStoryFlag("corpse.story");
    showHangedCorpseCG();
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("通道 · 尸体", UI::Color::BrightCyan),
        UI::paint("搜索", UI::Color::Gray),
        65);
    frame.addDivider();
    frame.addBlank();

    for (const std::string& line : Sprites::corpse()) {
        frame.addCentered(UI::paint(line, UI::Color::Gray));
    }

    frame.addBlank();
    const int textStart = frame.rowCount();
    frame.addWrapped("尸体吊在纸库的旧梁下，工装上还挂着一只泡烂的文件袋。", "  ");
    frame.addWrapped("工牌上的工种栏写着“低级送件员”。你不认识他，也不是同一班组。", "  ");
    std::vector<int> typedRows;
    for (int index = textStart; index < frame.rowCount(); ++index) {
        typedRows.push_back(index);
    }
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 搜身   " +
        UI::paint("[0]", UI::Color::BrightYellow) + " 离开");
    frame.renderTypewriter(typedRows);

    const int choice = UI::readChoice(
        UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 1);
    if (choice == 0 || choice == -1) {
        return;
    }

    std::vector<std::string> lines;
    const int roll = Random::integer(0, 99);
    if (roll < 40) {
        const int gold = Random::integer(10, 30);
        player_.gainGold(gold);
        lines.push_back("尸体腰间的钱袋里还有 " + std::to_string(gold) + " 枚金币。");
    } else if (roll < 62) {
        std::unique_ptr<Item> item =
            std::make_unique<Potion>("红药水", 8, Potion::Effect::RestoreHp, 15);
        const std::string name = item->getName();
        if (player_.getInventory().canAdd()) {
            player_ + std::move(item);
            lines.push_back("你找到一瓶还没冻住的" + name + "。");
        } else {
            const int gold = item->getSellPrice();
            player_.gainGold(gold);
            lines.push_back("背包已满，你把" + name + "折成了 " +
                            std::to_string(gold) + " 枚金币。");
        }
    } else if (roll < 78) {
        std::unique_ptr<Item> item;
        if (Random::chance(0.5)) {
            item = std::make_unique<Weapon>("旧王都短剑", 30, 3);
        } else {
            item = std::make_unique<Armor>("旧王都护甲", 35, 3);
        }
        const std::string name = item->getName();
        if (player_.getInventory().canAdd()) {
            player_ + std::move(item);
            lines.push_back("你从他身下抽出一件" + name + "。");
        } else {
            const int gold = item->getSellPrice();
            player_.gainGold(gold);
            lines.push_back("背包已满，你把" + name + "折成了 " +
                            std::to_string(gold) + " 枚金币。");
        }
    } else {
        lines.push_back("他手里攥着一张被血浸透的纸条：");
        lines.push_back("‘" + corpseHint(storyStage_) + "’");
    }

    showResult("尸体 · 搜索", lines, UI::Color::Gray);

    if (storyCorpse) {
        showStoryPage(
            "第五层 · 未送达的报告",
            {
                "文件袋里有一份矿工伤亡报告，列着几个人的名字和伤情。",
                "处理栏停在“等待中央确认”，交接栏没有签名。",
                "终端把送件员记作“待交班”，没有记录他是否到过高塔。",
                "这只是一份没送到窗口的工单，名字栏里写着真实的矿工。"
            },
            UI::Color::Gray,
            "  按回车继续 > ");
        setStoryFlag("corpse.story");
        unlockJournal("corpse.report");
        player_.addOre(5);
        if (player_.getOreDisease() >= 30) {
            unlockJournal("ore.lung");
        }
    }
}

void Game::showAncestorRoom() {
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("旧检修间 · 地下五层", UI::Color::BrightCyan),
        UI::paint("路线石板", UI::Color::Gray),
        65);
    frame.addDivider();
    frame.addBlank();

    for (const std::string& line : Sprites::ancestor()) {
        frame.addCentered(UI::paint(line, UI::Color::Gray));
    }

    frame.addBlank();
    const int textStart = frame.rowCount();
    frame.addWrapped("塌陷矿道的尽头，有一间旧矿工用过的检修休息室。", "  ");
    frame.addWrapped("桌上留着饭盒、绳索和一块标过路线的石板。", "  ");
    frame.addWrapped("墙上有几代人补过的粉笔箭头，指向风塔地基。", "  ");
    std::vector<int> typedRows;
    for (int index = textStart; index < frame.rowCount(); ++index) {
        typedRows.push_back(index);
    }
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 检查石板   " +
        UI::paint("[0]", UI::Color::BrightYellow) + " 离开");
    frame.renderTypewriter(typedRows);

    setStoryFlag("ancestor.found");
    unlockJournal("ancestor.room");

    const int choice = UI::readChoice(
        UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 1);
    if (choice == 0 || choice == -1) {
        return;
    }

    showStoryPage(
        "调查 · 旧班组的记录",
        {
            "休息室没有遗骸，只有旧工具、磨损的绳索和一张坏掉的交接条。",
            "石板标出了旧城维护道，边上有不同班组添过的日期和箭头。",
            "石板上的日期和工具记号来自不同班组，说明这条路早就有人走过。",
            "路线可以帮助你避开一处塌方，也能让少量物资绕开主升降笼。"
        },
        UI::Color::Gray,
        "  按回车继续 > ");

    showStoryPage(
        "检修石板 · 一条可用的旧路",
        {
            "石板上的标记是通风、承重和井架的检修符号。",
            "它能说明这段路通向哪里，不能证明地面哪一派控制着出口。",
            "你把它收起来，准备交给配给员辨读；这是一份工具，不是身份凭证。"
        },
        UI::Color::BrightYellow,
        "  按回车继续 > ");

    if (!hasRelic()) {
        if (!player_.getInventory().canAdd()) {
            showStoryPage(
                "发现 · 检修石板",
                {
                    "你找到一块检修石板，但背包已经满了。",
                    "你记住了位置，决定下次再来取。"
                },
                UI::Color::BrightCyan,
                "  按回车继续 > ");
            return;
        }
        player_ + std::make_unique<Relic>("刻纹石板", 80);
        showStoryPage(
            "获得 · 检修石板",
            {
                "你把路线石板收进背包。上面刻着旧城维护标记和矿工补写的注记。",
                "矿营商店的配给员认识旧字，也许能读出被水泡掉的路线。"
            },
            UI::Color::BrightCyan,
            "  按回车继续 > ");
    }

    setStoryFlag("ancestor.read");
    unlockJournal("ancestor.truth");
}

bool Game::handleCorridorDoor(int& floor, std::string& message) {
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("通道 · 门", UI::Color::BrightCyan),
        UI::paint("第 " + std::to_string(floor) + " 层", UI::Color::Gray),
        65);
    frame.addDivider();
    frame.addBlank();

    for (const std::string& line : Sprites::door()) {
        frame.addCentered(UI::paint(line, UI::Color::Yellow));
    }

    frame.addBlank();
    const int textStart = frame.rowCount();
    frame.addWrapped("矿道尽头多了一扇门。门缝里没有光，也没有风。", "  ");
    frame.addWrapped("门后可能是旧矿点、废弃工棚，或者向下的石阶。", "  ");
    std::vector<int> typedRows;
    for (int index = textStart; index < frame.rowCount(); ++index) {
        typedRows.push_back(index);
    }
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 推门进入   " +
        UI::paint("[2]", UI::Color::BrightYellow) + " 继续沿通道前进");
    frame.renderTypewriter(typedRows);

    const int choice = UI::readChoice(
        UI::paint("  选择 > ", UI::Color::BrightGreen), 1, 2);
    if (choice == 2 || choice == -1) {
        return true;
    }

    const int roll = Random::integer(0, 99);
    if (roll < 35) {
        bool defeated = false;
        message = showRewardRoom(defeated);
        return !defeated;
    }

    if (roll < 75) {
        const int hpHeal = player_.heal(player_.getMaxHp() / 2);
        const int mpHeal = player_.restoreMp(player_.getMaxMp() / 2);
        showStoryPage(
            "房间 · 废弃工棚",
            {
                "门后是一间被遗弃的工棚。矿灯早灭了，但墙角还有干柴。",
                "你重新点亮矿灯，歇了一会儿。",
                "恢复了 " + std::to_string(hpHeal) + " 点 HP、" +
                    std::to_string(mpHeal) + " 点 MP。"
            },
            UI::Color::BrightYellow,
            "  按回车继续 > ");
        return true;
    }

    ++floor;
    showStoryPage(
        "通道 · 向下的石阶",
        {
            "门后没有房间，只有一段向下的石阶。",
            "你沿着石阶走进更深的一层。空气变得更热，回声也更近。",
            "你现在位于第 " + std::to_string(floor) + " 层。"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");
    return true;
}

std::string Game::handleDefeat(const std::string& enemyName) {
    const int lostGold = std::min(player_.getGold(), Random::integer(5, 15));
    if (lostGold > 0) {
        player_.spendGold(lostGold);
    }

    std::vector<std::string> lostItems;
    const int itemLoss = Random::integer(0, 2);
    for (int index = 0; index < itemLoss && !player_.getInventory().empty(); ++index) {
        const int pick = Random::integer(0, player_.getInventory().size() - 1);
        std::unique_ptr<Item> item = player_.getInventory().takeItem(pick);
        if (item) {
            lostItems.push_back(item->getName());
        }
    }

    player_.restoreAll();

    std::vector<std::string> lines;
    lines.push_back("你被" + enemyName + "击倒。");
    lines.push_back("醒来时，你回到了工棚。");
    if (lostGold > 0) {
        lines.push_back("丢失了 " + std::to_string(lostGold) + " 枚金币。");
    }
    if (!lostItems.empty()) {
        lines.push_back("丢失物品：" + joinNames(lostItems) + "。");
    } else {
        lines.push_back("背包里的东西还在。");
    }
    showResult("战  败", lines, UI::Color::BrightRed);

    return "你在工棚里醒来。检查损失后，准备再次下井。";
}

void Game::triggerTravelDisaster() {
    const DisasterEvent event = Disaster::generate(storyStage_);

    const int hpBefore = player_.getHp();
    const int damage = std::min(event.hpDamage, std::max(0, hpBefore - 1));
    const int hpLost = player_.takeDamage(damage);

    int mpLost = 0;
    if (event.mpDamage > 0) {
        mpLost = std::min(event.mpDamage, player_.getMp());
        if (mpLost > 0) {
            player_.spendMp(mpLost);
        }
    }

    UI::clearScreen();

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint("天灾 · " + event.name,
                                DisasterVisual::tint(event.type), true));
    frame.addBlank();
    frame.addWrapped(event.description, "  ");
    frame.addBlank();

    std::string loss = "你损失了 " + std::to_string(hpLost) + " 点 HP";
    if (mpLost > 0) {
        loss += "，" + std::to_string(mpLost) + " 点 MP";
    }
    loss += "。";
    frame.addCentered(loss);
    if (hpLost == 0) {
        frame.addCentered("你勉强撑住了。");
    }

    frame.addBlank();
    frame.render();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::showStatusScreen() const {
    UI::clearScreen();

    Frame frame;
    frame.addLine(UI::paint("角色状态", UI::Color::BrightCyan));
    frame.addDivider();

    for (const std::string& line : PlayerSprite::lines(player_)) {
        frame.addCentered(line);
    }
    frame.addCentered(UI::paint(player_.getName(), UI::Color::BrightCyan));
    frame.addCentered(UI::paint("终端按工牌登记；工友直接叫你的名字。", UI::Color::Gray));
    frame.addDivider();

    frame.addLine("姓名 " + player_.getName() +
                  "   性别 " + player_.getGender() +
                  "   物种 " + player_.getSpecies() +
                  "   等级 Lv." + std::to_string(player_.getLevel()));
    frame.addLine(
        "HP   " + UI::bar(player_.getHp(), player_.getMaxHp(), 30,
                          UI::healthColor(player_.getHp(), player_.getMaxHp())) +
        "  " + std::to_string(player_.getHp()) + "/" + std::to_string(player_.getMaxHp()));
    frame.addLine(
        "MP   " + UI::bar(player_.getMp(), player_.getMaxMp(), 30, UI::Color::BrightBlue) +
        "  " + std::to_string(player_.getMp()) + "/" + std::to_string(player_.getMaxMp()));
    frame.addLine(
        "EXP  " + UI::bar(player_.getExperience(), player_.getExperienceToNextLevel(), 30,
                          UI::Color::BrightMagenta) +
        "  " + std::to_string(player_.getExperience()) + "/" +
        std::to_string(player_.getExperienceToNextLevel()));
    frame.addLine("工日 " + std::to_string(day_) + " / 36    配给 " +
                  std::to_string(rationDays(day_)) + " 天    灰肺 " +
                  std::to_string(player_.getOreDisease()) + "/100（" +
                  oreStageName(player_.getOreDisease()) + "）");

    std::string storyLine = "矿层线索 " +
                            std::to_string(std::min(storyStage_, kStoryClueCount)) +
                            "/" + std::to_string(kStoryClueCount);
    if (storyStage_ >= kStoryClueCount + 1) {
        storyLine += "    已抵达终幕";
    } else if (storyStage_ == kStoryClueCount) {
        storyLine += "    红门已开启";
    } else {
        storyLine += "    下一层：" + areaForStage(storyStage_).name;
    }
    frame.addLine(storyLine);

    int attackBonus = 0;
    int defenseBonus = 0;
    if (player_.getWeapon() != nullptr) {
        attackBonus += player_.getWeapon()->getAttackBonus();
    }
    if (player_.getArmor() != nullptr) {
        defenseBonus += player_.getArmor()->getDefenseBonus();
    }
    if (player_.getAccessory() != nullptr) {
        attackBonus += player_.getAccessory()->getAttackBonus();
        defenseBonus += player_.getAccessory()->getDefenseBonus();
    }

    frame.addLine("攻击   " + std::to_string(player_.getAttack()) +
                  "  ( + " + std::to_string(attackBonus) + " )" +
                  "    防御   " + std::to_string(player_.getDefense()) +
                  "  ( + " + std::to_string(defenseBonus) + " )");

    const int criticalRate = static_cast<int>(Character::kCriticalChance * 100.0 + 0.5);
    const int criticalDamage =
        static_cast<int>((Character::kCriticalMultiplier - 1.0) * 100.0 + 0.5);
    frame.addLine("基础暴击率   " + std::to_string(criticalRate) +
                  "%    暴击伤害   " + std::to_string(criticalDamage) +
                  "%（伤害 ×1.5）");

    frame.addLine("金币   " + std::to_string(player_.getGold()) +
                  "    药水   " + std::to_string(player_.getInventory().countPotions()) + " 瓶");
    frame.addLine("武器   " + equipmentLabel(player_.getWeapon()));
    frame.addLine("防具   " + equipmentLabel(player_.getArmor()));
    frame.addLine("饰品   " + equipmentLabel(player_.getAccessory()));

    const int remaining = std::max(0, player_.getExperienceToNextLevel() - player_.getExperience());
    frame.addWrapped("距离下一次升级还需要 " + std::to_string(remaining) + " 点经验。");
    frame.render();

    UI::waitForEnter(UI::paint("  按回车返回 > ", UI::Color::BrightGreen));
}

void Game::showCampTalk() {
    std::string message = hasStoryFlag("main.receipt")
                              ? "霍队把空白回执压在桌角。‘你想问什么？’"
                              : "霍队把班次表压在桌上。‘你想问什么？’";

    while (true) {
        UI::clearScreen();

        Frame frame(105);
        frame.addColumns(
            UI::paint("工棚 · 矿灯旁", UI::Color::BrightCyan),
            UI::paint("矿层 " + std::to_string(std::min(storyStage_, kStoryClueCount)) +
                      "/" + std::to_string(kStoryClueCount),
                      UI::Color::Gray),
            85);
        frame.addDivider();
        frame.addBlank();

        for (const std::string& line : Sprites::survivor()) {
            frame.addCentered(UI::paint(line, UI::Color::Gray));
        }
        frame.addCentered(UI::paint("矿卫队长 · 霍队", UI::Color::Yellow));
        frame.addBlank();

        std::vector<int> typedRows;
        int start = frame.rowCount();
        frame.addWrapped(
            "他是矿卫队的低级负责人。制服让他能管人，钥匙和班次表也确实在他手里。",
            "  ");
        for (int index = start; index < frame.rowCount(); ++index) {
            typedRows.push_back(index);
        }
        frame.addBlank();
        start = frame.rowCount();
        frame.addWrapped(message, "  ");
        for (int index = start; index < frame.rowCount(); ++index) {
            typedRows.push_back(index);
        }

        frame.addDivider();
        const UI::Color disasterColor =
            askedSurvivorDisaster_ ? UI::Color::Gray : UI::Color::BrightYellow;
        const UI::Color ruinsColor =
            askedSurvivorRuins_ ? UI::Color::Gray : UI::Color::BrightYellow;
        const UI::Color knightsColor =
            askedSurvivorKnights_ ? UI::Color::Gray : UI::Color::BrightYellow;
        const UI::Color orderColor =
            hasStoryFlag("talk.order") ? UI::Color::Gray : UI::Color::BrightYellow;
        frame.addLine(
            UI::paint("[1]", disasterColor) + " " +
            UI::paint("问救援", disasterColor) + "   " +
            UI::paint("[2]", ruinsColor) + " " +
            UI::paint("问家书", ruinsColor) + "   " +
            UI::paint("[3]", knightsColor) + " " +
            UI::paint("问铁人廊", knightsColor) + "   " +
            UI::paint("[4]", orderColor) + " " +
            UI::paint("问工单", orderColor) + "   " +
            UI::paint("[0]", UI::Color::BrightYellow) + " 离开");
        frame.renderTypewriter(typedRows);

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 4);
        if (choice == 0 || choice == -1) {
            return;
        }

        switch (choice) {
            case 1:
                askedSurvivorDisaster_ = true;
                survivorTalked_ = true;
                setStoryFlag("talk.disaster");
                setStoryFlag("talk.survivor");
                unlockJournal("talk.disaster");
                if (storyStage_ >= kStoryClueCount + 1) {
                    if (storyEnding_ == 1) {
                        message = "路封住了，回执仍是空的。霍队没有再把排班说成中央命令。";
                    } else if (storyEnding_ == 2) {
                        message = "你把报告摊开了。有人要开仓，有人要走，没有一条声音压过所有人。";
                    } else if (storyEnding_ == 3) {
                        message = "药只能缓解，不能治好阿萤或你。矿镇暂时多了些粮。";
                    } else {
                        message = "你离开以后，霍队仍在矿镇排班；他没有收到妻女的回信。";
                    }
                } else if (hasStoryFlag("main.receipt")) {
                    message = "你把空白回执带回来了。没有中央命令，霍队也不再说“上面已经批了”。";
                } else if (storyStage_ >= 6) {
                    message = "终端仍播报等待救援。你已经走到够深的地方，能看见高塔的灯也在断续。";
                } else if (storyStage_ >= 3) {
                    message = "终端说救援今天到。配给只剩几天。";
                } else {
                    message = "封井第 21 天。救援没来，终端把倒计时切成了封存到期。";
                }
                break;

            case 2:
                askedSurvivorRuins_ = true;
                survivorTalked_ = true;
                setStoryFlag("talk.ruins");
                setStoryFlag("talk.survivor");
                unlockJournal("talk.ruins");
                if (storyStage_ >= kStoryClueCount + 1) {
                    if (storyEnding_ == 1) {
                        message = "霍队把信收回工牌夹层。上面写着阿萤在家休养，后面没有新消息。";
                    } else if (storyEnding_ == 2) {
                        message = "霍队留在矿镇。他把妻女的消息也放在桌上，没有说她们已经安全。";
                    } else if (storyEnding_ == 3) {
                        message = "药和信托给了老鸦，但没人能保证送到；灰肺没有特效药。";
                    } else {
                        message = "霍队的桌上还留着女儿画的风塔，没有新的回信。";
                    }
                } else if (hasStoryFlag("main.receipt")) {
                    message = "你把文件袋里的家书还给了他。阿萤在地面家中休养，妻子照看；灰肺不是传染病。";
                } else if (storyStage_ >= 3) {
                    message = "妻女住在地面。阿萤接触矿石后得了灰肺，在家休养；她母亲没有感染。";
                } else {
                    message = "我妻子说阿萤在家里休养。病是接触矿石得的，不是从我身上传过去的。";
                }
                break;

            case 3:
                askedSurvivorKnights_ = true;
                survivorTalked_ = true;
                setStoryFlag("talk.knights");
                setStoryFlag("talk.survivor");
                unlockJournal("talk.knights");
                if (storyStage_ >= kStoryClueCount + 1) {
                    if (storyEnding_ == 1) {
                        message = "红门被封住了。控制单元的记录还在见闻里，没人能替它签收。";
                    } else if (storyEnding_ == 2) {
                        message = "你把清洗记录交给了矿工。它没有说明外地后来发生了什么。";
                    } else if (storyEnding_ == 3) {
                        message = "你带回矿样，铁人廊仍按旧职责运行。";
                    } else {
                        message = "封存骑士还守在红门附近；你没有把它当成能谈判的矿卫。";
                    }
                } else if (storyStage_ >= 6) {
                    message = "旧维护板写着“权限冲突、清理开始、上级无回应”。它没解释每个人为何留在塔里。";
                } else {
                    message = "矿工听过四种守护单元的传闻；没人能只凭传闻说清它们的旧命令。";
                }
                break;

            case 4:
                setStoryFlag("talk.order");
                survivorTalked_ = true;
                if (hasStoryFlag("main.receipt")) {
                    message = "霍队指着桌上的空白回执：“我不是中央的人，但钥匙在我手里。下一班怎么排，也得由我担责。”";
                } else {
                    message = "霍队敲了敲仓库钥匙：“仓里有粮，钥匙也在我手上。没有调度印，开仓算我越权；上面哪怕不回，我还是怕追责。”";
                }
                break;

            default:
                break;
        }
    }
}

void Game::unlockJournal(const std::string& id) {
    setStoryFlag("journal." + id);
}

void Game::showJournal() {
    const std::vector<JournalEntry>& catalog = journalEntries();

    while (true) {
        std::vector<const JournalEntry*> unlocked;
        for (const JournalEntry& entry : catalog) {
            if (hasStoryFlag("journal." + entry.id)) {
                unlocked.push_back(&entry);
            }
        }

        UI::clearScreen();
        Frame frame;
        frame.addColumns(
            UI::paint("见闻", UI::Color::BrightCyan),
            UI::paint("已收集 " + std::to_string(unlocked.size()) + " / " +
                          std::to_string(catalog.size()),
                      UI::Color::Gray),
            65);
        frame.addDivider();
        frame.addBlank();

        if (unlocked.empty()) {
            frame.addLine("还没有见闻。去和工棚里的人聊聊，或者下井。");
        } else {
            for (int index = 0; index < static_cast<int>(unlocked.size()); ++index) {
                const JournalEntry& entry = *unlocked[static_cast<std::size_t>(index)];
                const bool unread = !hasStoryFlag("journalread." + entry.id);
                std::string line = UI::paint("[" + std::to_string(index + 1) + "]",
                                             UI::Color::BrightYellow) +
                                   " ";
                if (unread) {
                    line += UI::paint("[新] ", UI::Color::BrightGreen);
                }
                line += UI::paint("[" + entry.category + "] ", UI::Color::Gray) +
                        entry.title;
                frame.addLine(line);
            }
        }

        frame.addBlank();
        frame.addDivider();
        frame.addLine(UI::paint("[0]", UI::Color::BrightYellow) + " 返回");
        frame.render();

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0,
            static_cast<int>(unlocked.size()));
        if (choice == 0 || choice == -1) {
            return;
        }

        const JournalEntry& entry = *unlocked[static_cast<std::size_t>(choice - 1)];
        showStoryPage(entry.category + " · " + entry.title, entry.lines,
                      UI::Color::BrightCyan, "  按回车返回见闻 > ");
        setStoryFlag("journalread." + entry.id);
    }
}

void Game::renderHub(int locationIndex, int playerScreen,
                     const std::string& message) const {
    const std::vector<std::string>& names = hubLocationNames();
    const std::vector<int>& positions = hubLocationPositions();

    UI::clearScreen();
    Frame frame;
    frame.addColumns(
        UI::paint("矿镇中庭 · 七号矿场", UI::Color::BrightCyan),
        UI::paint("工日 " + std::to_string(day_) +
                      " · 配给 " + std::to_string(rationDays(day_)) +
                      " · 灰肺 " + std::to_string(player_.getOreDisease()),
                  UI::Color::Yellow),
        50);
    frame.addDivider();

    constexpr int kSceneRows = 20;
    std::vector<std::string> scene(kSceneRows);

    // 场景元素按“行 → 列”排序后再拼接，避免后画的人物被追加到右侧灯杆之后。
    struct SceneElement {
        int row;
        int column;
        int width;
        std::string text;
    };
    std::vector<SceneElement> elements;
    const auto add = [&](int row, int column, const std::string& text) {
        if (row < 0 || row >= kSceneRows || column < 0 || column >= 99) {
            return;
        }
        elements.push_back({row, column, UI::displayWidth(text), text});
    };

    // 路灯：\灯/ 灯头、柱、|| 短杆；杆固定 5 行高，并让杆底踩在地面线上。
    constexpr int kLampPoleRows = 5;
    const int lampTop = kSceneRows - (kLampPoleRows + 2);
    for (int x : {6, 26, 46, 66, 86}) {
        add(lampTop, x, UI::paint("\\灯/", UI::Color::BrightYellow));
        add(lampTop + 1, x + 1, UI::paint("柱", UI::Color::Gray));
        for (int row = lampTop + 2; row < kSceneRows; ++row) {
            add(row, x + 1, UI::paint("||", UI::Color::Gray));
        }
    }

    const std::vector<std::string> playerArt = PlayerSprite::lines(player_);
    const int playerFirstRow = kSceneRows - 4;

    // 人物走到灯杆前面时，先移除同一格上的灯杆，避免拼接时被挤到后面。
    elements.erase(
        std::remove_if(elements.begin(), elements.end(),
                       [&](const SceneElement& element) {
                           if (element.row < playerFirstRow) {
                               return false;
                           }
                           const int playerWidth = UI::displayWidth(
                               playerArt[static_cast<std::size_t>(
                                   element.row - playerFirstRow)]);
                           return element.column < playerScreen + playerWidth &&
                                  playerScreen < element.column + element.width;
                       }),
        elements.end());

    for (int index = 0; index < 4; ++index) {
        const std::string& line = playerArt[static_cast<std::size_t>(index)];
        elements.push_back({playerFirstRow + index, playerScreen,
                            UI::displayWidth(line), line});
    }

    std::sort(elements.begin(), elements.end(),
              [](const SceneElement& left, const SceneElement& right) {
                  if (left.row != right.row) {
                      return left.row < right.row;
                  }
                  return left.column < right.column;
              });
    for (const SceneElement& element : elements) {
        appendAtColumn(scene[static_cast<std::size_t>(element.row)],
                       element.text, element.column);
    }

    for (const std::string& row : scene) {
        frame.addLine(row);
    }

    frame.addLine(UI::paint(floorLine(96), UI::Color::Gray));

    std::string labelRow;
    for (int index = 0; index < static_cast<int>(positions.size()); ++index) {
        const UI::Color color = (index == locationIndex)
                                    ? UI::Color::BrightCyan
                                    : UI::Color::Gray;
        appendAtColumn(labelRow, UI::paint(names[static_cast<std::size_t>(index)], color),
                       positions[static_cast<std::size_t>(index)]);
    }
    frame.addLine(labelRow);

    frame.addBlank();
    frame.addWrapped(message.empty()
                         ? "矿灯在头顶摇晃。井口、工棚、大灶和风塔都开着门。"
                         : message,
                     "  ");
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 向左   " +
        UI::paint("[2]", UI::Color::BrightYellow) + " 向右   " +
        UI::paint("[3]", UI::Color::BrightYellow) + " 交互   " +
        UI::paint("[4]", UI::Color::BrightYellow) + " 见闻   " +
        UI::paint("[0]", UI::Color::BrightYellow) + " 离开游戏");
    frame.render();
}

void Game::showGroundHub() {
    const std::vector<int>& positions = hubLocationPositions();
    int location = 0;
    std::string message;
    if (storyStage_ == 0 && !hasStoryFlag("main.receipt")) {
        message = "霍队的文件袋还在你手里。风塔上层的调度窗口在中庭最右侧。";
    } else if (storyStage_ == 0 && hasStoryFlag("main.receipt")) {
        message = "空白回执已经带回矿区。霍队要你找回测路图，确认旧检修路。";
    } else {
        message = "矿灯在头顶摇晃。你回到矿镇中庭。";
    }
    bool running = true;

    if (checkDayLimit()) {
        return;
    }

    const auto saveAfterAction = [&]() {
        std::string error;
        if (!SaveGame::save(player_, error)) {
            message = "自动存档失败：" + error;
        }
    };

    const auto animateMove = [&](int from, int to) {
        if (!UI::isInteractive()) {
            return;
        }
        constexpr int kFrames = 5;
        for (int frame = 1; frame <= kFrames; ++frame) {
            const int column = positions[static_cast<std::size_t>(from)] +
                               (positions[static_cast<std::size_t>(to)] -
                                positions[static_cast<std::size_t>(from)]) *
                                   frame / kFrames;
            renderHub(from, column, "");
            UI::sleepFor(45);
        }
    };

    while (running) {
        renderHub(location, positions[static_cast<std::size_t>(location)], message);
        message.clear();

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 4);
        switch (choice) {
            case 1:
                if (location == 0) {
                    message = "已经到矿镇最左边了。";
                } else {
                    animateMove(location, location - 1);
                    --location;
                    message = "你沿着矿镇中庭向左走。";
                }
                break;
            case 2:
                if (location + 1 >= static_cast<int>(positions.size())) {
                    message = "已经到矿镇最右边了。";
                } else {
                    animateMove(location, location + 1);
                    ++location;
                    message = "你沿着矿镇中庭向右走。";
                }
                break;
            case 3:
                if (location == 0) {
                    if (showCityGateDialogue()) {
                        running = false;
                    } else {
                        message = "你从井口登记处回到矿镇中庭。";
                    }
                } else if (location == 1) {
                    showShop(true);
                    message = "你从矿营商店回到矿镇中庭。";
                } else if (location == 2) {
                    showCampMenu();
                    message = "你从工棚回到矿镇中庭。";
                } else if (location == 3) {
                    showTavern();
                    message = "你从大灶回到矿镇中庭。";
                } else {
                    showTowerGate();
                    message = "你从风塔回到矿镇中庭。";
                }
                break;
            case 4:
                showJournal();
                message = "你合上见闻记录。";
                break;
            case 0:
            case -1:
                running = false;
                break;
            default:
                break;
        }

        if (gameOver_) {
            running = false;
        }
        if (running && checkDayLimit()) {
            running = false;
        }
        if (running) {
            saveAfterAction();
        }
    }

    if (gameOver_) {
        return;
    }

    std::string saveError;
    std::string warning;
    if (!SaveGame::save(player_, saveError)) {
        warning = "自动存档失败：" + saveError;
    }
    renderFarewell(warning);
}

void Game::showRationRiot() {
    showStoryPage(
        "大灶 · 争粮",
        {
            "中央应急仓还锁着，大灶今天的锅却先见了底。",
            "有人要求霍队开仓；矿卫举枪，老锤站在中间，队长没有立刻下令。",
            "这不是所有矿工一起起事，只是饥饿的人在问今天的粮从哪来。"
        },
        UI::Color::BrightRed,
        "  按回车继续 > ");

    while (true) {
        UI::clearScreen();
        Frame frame;
        frame.addBlank();
        frame.addCentered(UI::paint("大灶 · 你要站在哪一边", UI::Color::BrightYellow, true));
        frame.addBlank();
        frame.addWrapped("锅里的粥洒了一地。矿工、矿卫队和老锤都在看你。", "  ");
        frame.addBlank();
        frame.addLine("[1] 帮矿工分粮");
        frame.addLine("[2] 帮队长维持秩序");
        frame.addLine("[3] 站在中间劝架");
        frame.addLine("[0] 退出");
        frame.addBlank();
        frame.render();

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 3);
        if (choice == 0 || choice == -1) {
            return;
        }
        if (choice == 1) {
            setStoryFlag("event.ration");
            setStoryFlag("riot.workers");
            player_.restoreAll();
            showStoryPage(
                "大灶 · 分粮",
                {
                    "你把锅扶正，先给排在前面的病人和夜班工人盛粥。",
                    "老锤让矿卫把枪口放低；霍队没有因此交出仓库钥匙。",
                    "你喝了一碗稀粥。HP 与 MP 已恢复，配给问题还在。"
                },
                UI::Color::BrightYellow,
                "  按回车继续 > ");
            return;
        }
        if (choice == 2) {
            setStoryFlag("event.ration");
            setStoryFlag("riot.captain");
            player_.gainGold(10);
            showStoryPage(
                "大灶 · 秩序",
                {
                    "你站到霍队身边，帮他把人群分开。",
                    "枪没有响。今天的锅分完了，中央仓仍然锁着。",
                    "霍队塞给你一小袋金币：“今天算我欠你的。”"
                },
                UI::Color::BrightCyan,
                "  按回车继续 > ");
            return;
        }
        setStoryFlag("event.ration");
        setStoryFlag("riot.neutral");
        showStoryPage(
            "大灶 · 中间",
            {
                "你站在老锤和霍队之间，谁也没有替谁说话。",
                "粥分给了还排着的人。矿卫把枪收了回去。",
                "有人觉得你没帮够，也有人庆幸没人受伤。"
            },
            UI::Color::Gray,
            "  按回车继续 > ");
        return;
    }
}

void Game::showMerchantNews() {
    setStoryFlag("event.merchant");
    showStoryPage(
        "工棚 · 老鸦的消息",
        {
            "老鸦把一袋粮放在柜台上：“你已经去过塔上？那你看见的是真的。”",
            "他只确认王都中央塔的掌权者死于清洗，中央命令链已经断了。",
            "“外地怎样我不知道。别拿王都这几条街替整片新国作结论。”",
            "他看着空白回执：“机器还在吐纸，可没人能替它签名。”"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");
}

void Game::showTavern() {
    std::string message = "大灶管事舀着一勺稀粥。‘今天配给又少了，坐吧。’";

    if (!hasStoryFlag("event.ration") &&
        (hasStoryFlag("main.receipt") || (day_ >= 24 && storyStage_ >= 3))) {
        showRationRiot();
        message = hasStoryFlag("event.ration")
                      ? "桌上留着几只空碗。中央仓还锁着，下一顿仍得重新分。"
                      : "人群还堵在锅边，霍队没有下令，老锤也没有离开。";
    }

    while (true) {
        UI::clearScreen();
        Frame frame;
        frame.addColumns(
            UI::paint("矿镇 · 大灶", UI::Color::BrightCyan),
            UI::paint("工日 " + std::to_string(day_) +
                          "  · 金币 " + std::to_string(player_.getGold()),
                      UI::Color::Yellow),
            55);
        frame.addDivider();
        frame.addBlank();

        const std::vector<std::string>& keeper = Sprites::merchant();
        for (const std::string& line : keeper) {
            frame.addCentered(UI::paint(line, UI::Color::Yellow));
        }
        frame.addCentered(UI::paint("大灶管事", UI::Color::Yellow));
        frame.addBlank();
        frame.addWrapped(message, "  ");
        frame.addBlank();
        frame.addDivider();
        frame.addLine(
            UI::paint("[1]", UI::Color::BrightYellow) + " 换一份热食（5 金币）   " +
            UI::paint("[2]", UI::Color::BrightYellow) + " 听矿工说话   " +
            UI::paint("[3]", UI::Color::BrightYellow) + " 见闻   " +
            UI::paint("[0]", UI::Color::BrightYellow) + " 返回中庭");
        frame.render();

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 3);
        if (choice == 0 || choice == -1) {
            return;
        }
        if (choice == 1) {
            if (!player_.spendGold(5)) {
                message = "金币不够。管事说：‘先下井挣一班吧。’";
            } else {
                player_.restoreAll();
                message = "你喝了一碗热粥。HP 与 MP 已恢复，灰肺没有变化。";
            }
        } else if (choice == 2) {
            unlockJournal("tavern.ash");
            showStoryPage(
                "大灶 · 灰肺与四灾",
                {
                    "陆医官说，灰肺来自长期直接接触矿石粉尘，不会在人与人之间传染。",
                    "没有特效药，药物只能缓解；有人避开病工，也有人照常留座、递水。",
                    "矿工把采掘、封井和被丢下的伤亡叫作“第四灾”，各人说法不完全一样。",
                    "大灶管事说，风塔的升降索已经三天没回信号了。"
                },
                UI::Color::BrightYellow,
                "  按回车继续 > ");
            message = "管事压低了声音，又舀起一勺稀粥。";
        } else if (choice == 3) {
            showJournal();
            message = "你合上见闻记录。";
        }
    }
}

bool Game::showCityGateDialogue() {
    const std::vector<std::vector<std::string>> talks = {
        {
            "工牌机：>「临时工牌。记录里没有你的旧档案。」<",
            "「封井第 21 天。救援状态：未更新。」",
            "「要升井？现在外面不比矿下安全。」"
        },
        {
            "「风塔的锁链是新国矿卫队挂的，不是我们。」",
            "「你那张工牌，下井可以，升井不保证你还能回来。」",
            "「地下的东西最近醒得很勤。」"
        },
        {
            "「工牌登记只认签名，不认脸。」",
            "「外面的人越来越少，回来的人更少。」",
            "「要升井就按 2。别在井口站太久。」"
        }
    };
    std::size_t talkIndex = 0;

    while (true) {
        UI::clearScreen();
        Frame frame;
        frame.addColumns(
            UI::paint("矿镇 · 井口登记处", UI::Color::BrightCyan),
            UI::paint("工牌：临时", UI::Color::Gray),
            55);
        frame.addDivider();
        frame.addBlank();

        for (const std::string& line : Sprites::gatekeeper()) {
            frame.addCentered(UI::paint(line, UI::Color::Gray));
        }
        frame.addCentered(UI::paint("工牌机", UI::Color::Yellow));
        frame.addBlank();

        const int textStart = frame.rowCount();
        for (const std::string& line : talks[talkIndex]) {
            frame.addWrapped(line, "  ");
        }
        std::vector<int> typedRows;
        for (int index = textStart; index < frame.rowCount(); ++index) {
            typedRows.push_back(index);
        }

        frame.addBlank();
        frame.addDivider();
        frame.addLine(
            UI::paint("[1]", UI::Color::BrightYellow) + " 交谈   " +
            UI::paint("[2]", UI::Color::BrightYellow) + " 离开矿镇   " +
            UI::paint("[0]", UI::Color::BrightYellow) + " 返回中庭");
        frame.renderTypewriter(typedRows);

        // 选项同时写进输入提示：终端较矮、画框底部被顶出屏幕时也能看见。
        const int choice = UI::readChoice(
            UI::paint("  选择（1 交谈 / 2 离开矿镇 / 0 返回中庭） > ",
                      UI::Color::BrightGreen),
            0, 2);
        if (choice == 0 || choice == -1) {
            return false;
        }
        if (choice == 2) {
            return true;
        }

        talkIndex = (talkIndex + 1) % talks.size();
    }
}

void Game::showTowerLookingUp() const {
    UI::clearScreen();

    Frame frame;
    const std::vector<std::string> art = {
        "x       ....     .:+:x...::::::................:..+x+::.+.:: :.. : .   . x ",
        "xx  . .. .:  :.  .x:+x....:::.::.....+.........x...xx::.:. .: ::.::. :    x",
        "xx.  :.. ......   ..::xx.:.:::.....+.x+x...........x::...+x .:..:: ..::   x",
        "xx     :..: ..   .....:+.........x+.+x++x:........:....+.. .:.+:+.: :...  x",
        "xx ...  :.:..: ..:+......++xx+:.x+ ++x++.x.xx+.+:   .+...+...+.++ +:+::.  x",
        "xx.  :.::.:: . ... :::: : .. :  ...+xxx+++ :x .::... ..::..:: +x++++..:+. x",
        "x#: . ...: ::::  .:::::+.:x++:... .+:x:.+:. .::x::+...:: :x ++:+:+ +++:+: x",
        "#x....: . .... ..:.::+.x++x++:.   :.xx ..   :x:xxx++::.:+x+:++.++.++ +:++ x",
        "xx .  ..: :::.  .. ..##x++::.. ..::::::::.:..+x+x+xx+..x.x.xxx::++++:...  x",
        "xx .   . .::::.  .  .x+++ :... :++xxx+:+::.++.:+x..x++:x+.xxx+++.x++x   + #",
        "xx     ..::..::::.: .+++++....++ ++++ xxx+x+:::+:#xx..++.:+x:xx.x.++.     #",
        "xx     :..:..: .:... .. . ...::+++++xx+xx+++++::::x++x.++:xxxxx+++x.:.    x",
        "xx    ..:..:::.:..:::. .+.. :+++++++xxxxx++++:::.:x.::xxxxxx:+::++.+.+:   x",
        "xx.  . .:::::.. ::  ::.. . :+::++.x+++x:+++++++::: .+xx::xx.+xxxxx+++++.. #",
        "xx .. .....: .:  :::..... ....:+++xxx+x++++.:+:+:.:++:+x+.+x: .++++++:+.+ #",
        "xx. ..:...:      ::.:. .. ..:+++:+++++++++++::+::: +x+:x+x: .:++.+:+.++:  #",
        "x# ..... :      . :.:: ......:::++++.++x:+++:+::++.+++x+x+ .++. ::::+ ++: #",
        "##. . . :    .. .:.:..  ..:...::+++.     +.+::++++: : ::+.: :+::+++:+:.:: #",
        "##     :     .... .:::. ..::.:::+.      ..+.:+++::+: ++++++: :++: :.: +:  #",
        "xx  . .       ....:... ....::.:::      ..:+:.::.:.:+.::+:..+.  :+:+xx+:.  #",
        "x#   :  .      . .. .    ..: :..:...   .:.++:.+::..+:.::: .:+. x:++++:   .#",
        "x#  . ..:.....  . .. ... ..:..:.: ..   :.++...::::.:..:....++.x:+.+:.   . x",
        "x#       ::.... ::..     .:.: .::  .  .  . :: x.. . ::++:x:xxxx+++: .     x",
        "xx       . .: ...:.:::... .:..: .:::::::+++ ++:+xxxxxx:+:+xx+++++. :.   . x",
        "xx   .   . ..:::::++::+++:+++++:++x:xxxx ++xxxxx++++:+++++++++ . ..  .    x"
    };
    const std::vector<std::string> canvas = stretchArtToCanvas(art, 99, 28);
    for (int row = 0; row < static_cast<int>(canvas.size()); ++row) {
        const std::string& line = canvas[static_cast<std::size_t>(row)];
        std::string painted;
        painted.reserve(line.size() * 24);
        for (int column = 0; column < static_cast<int>(line.size()); ++column) {
            const char character = line[static_cast<std::size_t>(column)];
            if (character == ' ') {
                painted += ' ';
                continue;
            }

            int red = 120;
            int green = 110;
            int blue = 100;
            if (character == '.') {
                red = 205; green = 190; blue = 160;
            } else if (character == ':') {
                red = 165; green = 145; blue = 115;
            } else if (character == '+') {
                red = 115; green = 88; blue = 62;
            } else if (character == 'x') {
                red = 65; green = 48; blue = 34;
            } else if (character == '#') {
                red = 28; green = 20; blue = 16;
            }

            // 参考图左上方有一弯月亮；在塔顶左侧点一小片暖黄。
            const double moonX = (column - 14) / 5.0;
            const double moonY = (row - 2) / 3.5;
            if (character != 'x' && character != '#' &&
                moonX * moonX + moonY * moonY <= 1.0) {
                red = 242; green = 226; blue = 170;
            }

            painted += UI::paintRgb(std::string(1, character), red, green, blue);
        }
        frame.addLine(painted);
    }
    frame.render();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::showTowerGate() {
    unlockJournal("tower.gate");
    showTowerLookingUp();

    if (storyStage_ == 0 && !hasStoryFlag("main.receipt")) {
        if (!hasStoryFlag("main.assignment")) {
            showTowerAssignment();
        }
        showTowerDispatch();
        return;
    }

    showStoryPage(
        "风塔 · 井架与上层",
        {
            "对矿工来说，这里一直是井架、风道和升降笼；更高处才是矿务署与中央调度处。",
            "主升降笼停在半空。旧检修路仍能通到高塔下方，但没有人能替中央签字。",
            "霍队每天在升降索旁等家信，也守着仓库钥匙和班次表。"
        },
        UI::Color::Gray,
        "  按回车返回中庭 > ");
}

void Game::showTowerDispatch() {
    showStoryPage(
        "风塔 · 送件路",
        {
            "风塔与王都中央高塔是同一座建筑。井架在下层，矿务署和调度窗口在上层。",
            "主升降笼卡在半空。你按工牌机给的旧检修标记，从矿层绕向塔基。",
            "塔下的店铺没有全关：一家面包铺还在卖凉饼，店主让排队的矿工先拿水。",
            "隔壁药铺把“病工止步”贴在门上。街口有人扶伤员，也有人趁乱搬走官署的粮。"
        },
        UI::Color::Gray,
        "  按回车继续上行 > ");

    showStoryPage(
        "王都 · 中央广场",
        {
            "广场还挂着“公民平等、各有一票”的旧横幅，路障却把人分成了几股。",
            "窗口登记员看过你的工牌，把你指去货运侧门。",
            "登记员：临时劳动户不在公议名册。文件从这边递，别走会议厅。",
            "有人打开了塔的侧门，有人守着出口等亲人，也有人在空掉的办公室里找粮。"
        },
        UI::Color::BrightCyan,
        "  按回车进入高塔 > ");

    showStoryPage(
        "中央高塔 · 清洗仍在继续",
        {
            "塔内的灯一层亮、一层灭。通道里有倒下的官员，也有被人拖到墙边的伤者。",
            "侧门旁的人说，他们以为开门后，旧掌权者会被带走；另一群人正把受伤的文书藏进库房。",
            "会议速记写着：指挥密钥互相冲突，先恢复调度，再确认谁有权签字。",
            "终端残页：清理重复权限记录；中央授权链被判作入侵；控制单元开始清理。",
            "一个躲在柜台后的低级文书说：昨夜上面命令我删掉重复的权限。我按了确认，铁人就醒了。",
            "控制骑士没有辨认党派或病况，只沿着中央授权链向上清理。塔里的掌权者已经死尽。",
            "文书没有替任何人解释整场混乱，只把一张沾灰的文件袋推回给你。"
        },
        UI::Color::BrightRed,
        "  按回车把报告递到窗口 > ");

    showStoryPage(
        "调度窗口 · 空白回执",
        {
            "你递上矿况报告和应急配给申请。终端读过工牌，照常吐出一张格式完整的回执。",
            "签收人：空",
            "授权状态：无法核验",
            "请等待上级确认。",
            "文书看着签收栏，问：“你们井下还有多少人？”",
            "没有人能替中央签字。塔里的机器仍在发亮，窗口后面只剩一个不知道该把表交给谁的人。"
        },
        UI::Color::BrightYellow,
        "  按回车带回回执 > ");

    showStoryPage(
        "返矿 · 文件袋",
        {
            "你把空白回执带回七号矿场。霍队先问：“印呢？”",
            "你：没人签收。",
            "霍队低头看着钥匙串末端的空钩：“先放桌上。今天的班还得排。”",
            "家书仍夹在文件袋里。你把它递还给霍队；他折好信纸，没有当场拆开。",
            "他没有交出仓库钥匙，也没有再说中央会批准。枪、钥匙和排班表仍在他手里。",
            "上一班测路工还没回来。终端只显示“待交班”，霍队让你下井找测路图，确认旧检修路能不能走。",
            "他把这件事写成“巡检”，没有写“逃亡”。"
        },
        UI::Color::Gray,
        "  按回车返回矿镇中庭 > ");

    advanceDay(1);
    setStoryFlag("main.receipt");
    setStoryFlag("main.survey.assigned");
    unlockJournal("tower.cleaning");
    unlockJournal("tower.receipt");
    unlockJournal("main.survey");
}

void Game::showCampMenu() {
    std::string message;
    if (storyStage_ >= kStoryClueCount + 1) {
        message = endingCampLine(storyEnding_);
    } else if (storyStage_ == kStoryClueCount) {
        message = "红门已经打开。最深处传来缓慢的脉动。";
    } else {
        message = "你在工棚的矿灯旁坐下。";
    }

    if (player_.getOreDisease() >= 30) {
        unlockJournal("ore.lung");
    }
    if (checkDayLimit()) {
        return;
    }

    bool running = true;
    while (running) {
        renderCamp(message);
        message.clear();

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 7);
        switch (choice) {
            case 1:
                showStatusScreen();
                break;
            case 2:
                showInventoryScreen();
                break;
            case 3:
                if (shopAvailable_) {
                    showShop();
                } else {
                    showTrader();
                }
                break;
            case 4:
                showCampTalk();
                break;
            case 5:
                showJournal();
                break;
            case 6:
                message = explore();
                refreshCampShop();
                break;
            case 7:
                player_.restoreAll();
                advanceDay(1);
                message = "你在工棚里歇了一班。HP 与 MP 已恢复，灰肺不会好。";
                refreshCampShop();
                if (checkDayLimit()) {
                    return;
                }
                break;
            case 0:
            case -1:
                running = false;
                break;
            default:
                break;
        }

        if (running) {
            std::string saveError;
            if (!SaveGame::save(player_, saveError)) {
                message = "自动存档失败：" + saveError;
            }
        }
    }

    std::string saveError;
    SaveGame::save(player_, saveError);
}

void Game::showShop(bool owner) {
    showShopScreen(true, owner);
}

void Game::showTrader() {
    showShopScreen(false, false);
}

void Game::refreshCampShop() {
    shopAvailable_ = Random::chance(0.5);
}

void Game::showShopScreen(bool full, bool owner) {
    if (!owner && !hasStoryFlag("event.merchant") &&
        day_ >= 23 && storyStage_ >= 3) {
        showMerchantNews();
    }

    std::unique_ptr<Shop> shop;
    if (full) {
        shop = std::make_unique<Shop>();
    } else {
        shop = std::make_unique<Shop>(Random::integer(3, 5),
                                      Random::real(0.75, 1.4));
    }

    std::string message = full ? (owner ? "粮、药、工具。价格按工日涨。"
                                        : "粮、药、盐，还有地面的消息。消息另算钱。")
                               : "就这些了。价格看你顺不顺眼。";

    while (true) {
        renderShop(*shop, message, full, owner);

        const int maxChoice = (full && owner) ? 4 : 3;
        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, maxChoice);
        switch (choice) {
            case 1:
                message = buyFromShop(*shop, full && owner && hasStoryFlag("shop.discount"));
                break;
            case 2:
                message = sellToShop(owner);
                break;
            case 3:
                showInventoryScreen();
                message = full ? "还要买点什么吗？" : "还要换点什么吗？";
                break;
            case 4:
                message = tradeRelicWithOwner();
                break;
            case 0:
            case -1:
                return;
            default:
                break;
        }
    }
}

void Game::renderShop(const Shop& shop, const std::string& message,
                      bool full, bool owner) const {
    UI::clearScreen();

    Frame frame;
    frame.setBottomPadding(4);
    frame.addColumns(
        UI::paint(owner ? "矿营商店 · 配给站"
                        : (full ? "工棚 · 行商老鸦" : "工棚 · 黑市"),
                  UI::Color::BrightCyan),
        UI::paint("工日 " + std::to_string(day_) +
                  "   金币 " + std::to_string(player_.getGold()) +
                  "   背包 " + std::to_string(player_.getInventory().size()) + "/" +
                  std::to_string(player_.getInventory().capacity()),
                  UI::Color::Yellow),
        45);
    frame.addDivider();
    frame.addBlank();

    const std::vector<std::string>& art =
        full ? Sprites::merchant() : Sprites::survivor();
    const std::string traderLabel = owner ? "配给员"
                                         : (full ? "老鸦" : "黑市贩子");
    const bool discount = full && owner && hasStoryFlag("shop.discount");
    constexpr int kMerchantWidth = 33;
    const int artRows = static_cast<int>(art.size());
    const int rowCount = std::max(artRows + 2, shop.size());

    for (int row = 0; row < rowCount; ++row) {
        std::string left;
        if (row < artRows) {
            left = UI::center(UI::paint(art[static_cast<std::size_t>(row)],
                                        full ? UI::Color::Yellow : UI::Color::Gray),
                              kMerchantWidth);
        } else if (row == artRows) {
            left = UI::center(UI::paint("═══════", UI::Color::Gray), kMerchantWidth);
        } else if (row == artRows + 1) {
            left = UI::center(UI::paint(traderLabel, UI::Color::Yellow), kMerchantWidth);
        }

        std::string right;
        if (row < shop.size()) {
            right = shopItemLine(row + 1, shop[row], discount, day_);
        }
        frame.addSplit(left, right, kMerchantWidth);
    }

    frame.addBlank();
    const int messageStart = frame.rowCount();
    frame.addWrapped(traderLabel + "：" + message, "  ");
    std::vector<int> typedRows;
    for (int index = messageStart; index < frame.rowCount(); ++index) {
        typedRows.push_back(index);
    }
    frame.addBlank();
    frame.addDivider();
    std::string menu =
        UI::paint("[1]", UI::Color::BrightYellow) + " 购买   " +
        UI::paint("[2]", UI::Color::BrightYellow) + " 出售   " +
        UI::paint("[3]", UI::Color::BrightYellow) + " 查看背包";
    if (full && owner) {
        menu += "   " + UI::paint("[4]", UI::Color::BrightYellow) + " 旧刻纹";
    }
    menu += "   " + UI::paint("[0]", UI::Color::BrightYellow) + " 离开";
    frame.addLine(menu);
    frame.renderTypewriter(typedRows);
}

std::string Game::buyFromShop(Shop& shop, bool discount) {
    const int index = UI::readChoice("  商品编号（0 取消） > ", 0, shop.size());
    if (index == 0 || index == -1) {
        return "慢慢挑。";
    }

    Item& item = shop[index - 1];
    if (player_.getInventory().full()) {
        return "你的背包满了，先整理一下吧。";
    }

    const int price = priceForDay(item.getPrice(), day_, discount);
    if (!player_.getWallet().canAfford(price)) {
        return "金币不够，先下井挣一班吧。";
    }

    const std::string name = item.getName();
    std::unique_ptr<Item> copy = item.clone();

    player_.getWallet() -= price;
    player_ + std::move(copy);

    return "成交，" + name + " 归你了。";
}

std::string Game::sellToShop(bool owner) {
    Inventory& inventory = player_.getInventory();
    if (inventory.empty()) {
        return "背包是空的，没什么可卖的。";
    }

    renderInventory("出售物品", "选择要出售的物品。", true);
    const int index = UI::readChoice("  物品编号（0 取消） > ", 0, inventory.size());
    if (index == 0 || index == -1) {
        return "再看看货吧。";
    }

    Item* item = inventory.getItem(index - 1);
    if (item == nullptr) {
        return "这件东西不在了。";
    }

    if (item->getKind() == ItemKind::Relic) {
        if (!owner) {
            return "这个我不收。你拿去配给站给配给员看看，他懂旧刻纹。";
        }
        return "这块石板不按普通货收。点 [4] 旧刻纹，让配给员亲自看看。";
    }

    const std::string name = item->getName();
    const int price = item->getSellPrice();

    inventory.takeItem(index - 1);
    player_.getWallet() += price;

    return "这件" + name + "，我出 " + std::to_string(price) + " 金币。";
}

std::string Game::tradeRelicWithOwner() {
    if (hasStoryFlag("relic.interpreted")) {
        return "配给员已经把石板收进柜台下面的木匣里了。";
    }
    if (!hasRelic()) {
        return "配给员看了看你的背包：‘旧刻纹呢？没有就别逗我。’";
    }

    std::string relicName;
    if (!takeRelic(relicName)) {
        return "配给员皱了皱眉：‘这块石板有点不对劲。’";
    }

    player_.gainGold(40);
    setStoryFlag("relic.interpreted");
    setStoryFlag("shop.discount");
    unlockJournal("relic.slate");

    showStoryPage(
        "矿营商店 · 旧刻纹",
        {
            "配给员放下账本，把石板翻了过来。",
            "‘这不是普通石头。上面是古国文字，讲的是第五层的一条旧矿道。’",
            "‘还有一段被钉死的休息室。有人在那里藏过东西，也死过。’",
            "他抬头看了你一眼：‘我下井前读过几年旧文字。这块石板，我收了。’",
            "配给员给了你 40 金币。以后在这里买东西，算九折。"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");

    return "配给员收下了" + relicName + "，给了你 40 金币。以后在这里买东西打九折。";
}

void Game::showInventoryScreen() {
    std::string message = "选择物品进行使用或装备。";

    while (true) {
        renderInventory("背包", message, false);

        const int choice = UI::readChoice(UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 4);
        if (choice == 0 || choice == -1) {
            return;
        }

        switch (choice) {
            case 1: {
                if (player_.getInventory().empty()) {
                    message = "背包是空的。";
                    break;
                }

                const int itemIndex = UI::readChoice(
                    "  物品编号（0 取消） > ", 0, player_.getInventory().size());
                if (itemIndex == 0 || itemIndex == -1) {
                    message = "选择物品进行使用或装备。";
                    break;
                }

                Item* item = player_.getInventory().getItem(itemIndex - 1);
                if (item == nullptr) {
                    message = "物品不存在。";
                    break;
                }

                if (item->getKind() == ItemKind::Consumable) {
                    std::string useMessage;
                    player_.getInventory().useItem(itemIndex - 1, player_, useMessage);
                    message = useMessage;
                } else if (item->getKind() == ItemKind::Material) {
                    message = "材料不能直接使用，可以卖给商人。";
                } else if (item->getKind() == ItemKind::Relic) {
                    message = "这是重要遗物，不能直接使用。拿去地面商店给老板看看。";
                } else {
                    std::string equipMessage;
                    player_.equipFromInventory(itemIndex - 1, equipMessage);
                    message = equipMessage;
                }
                break;
            }

            case 2: {
                std::string unequipMessage;
                player_.unequip(EquipmentSlot::Weapon, unequipMessage);
                message = unequipMessage;
                break;
            }

            case 3: {
                std::string unequipMessage;
                player_.unequip(EquipmentSlot::Armor, unequipMessage);
                message = unequipMessage;
                break;
            }

            case 4: {
                std::string unequipMessage;
                player_.unequip(EquipmentSlot::Accessory, unequipMessage);
                message = unequipMessage;
                break;
            }

            default:
                break;
        }
    }
}

void Game::renderInventory(const std::string& title,
                           const std::string& message,
                           bool selling) const {
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint(title, UI::Color::BrightCyan),
        UI::paint("金币 " + std::to_string(player_.getGold()) +
                  "   背包 " + std::to_string(player_.getInventory().size()) + "/" +
                  std::to_string(player_.getInventory().capacity()),
                  UI::Color::Yellow),
        45);
    frame.addDivider();
    frame.addBlank();

    std::string weaponText = "武器   " + equipmentLabel(player_.getWeapon());
    std::string armorText = "防具   " + equipmentLabel(player_.getArmor());
    std::string accessoryText = "饰品   " + equipmentLabel(player_.getAccessory());
    if (selling && player_.getWeapon() != nullptr) {
        weaponText += "（已装备）";
    }
    if (selling && player_.getArmor() != nullptr) {
        armorText += "（已装备）";
    }
    if (selling && player_.getAccessory() != nullptr) {
        accessoryText += "（已装备）";
    }
    frame.addLine(weaponText);
    frame.addLine(armorText);
    frame.addLine(accessoryText);
    frame.addDivider();

    const std::vector<std::unique_ptr<Item>>& items = player_.getInventory().getItems();
    if (items.empty()) {
        frame.addLine("背包是空的。");
    } else {
        for (int index = 0; index < static_cast<int>(items.size()); ++index) {
            frame.addLine(inventoryItemLine(
                index + 1, *items[static_cast<std::size_t>(index)], selling));
        }
    }

    frame.addDivider();
    if (!message.empty()) {
        frame.addWrapped(message, "· ");
    } else {
        frame.addLine(" ");
    }
    frame.addDivider();

    if (selling) {
        frame.addLine("输入物品编号出售，0 返回商店");
    } else {
        frame.addLine(
            UI::paint("[1]", UI::Color::BrightYellow) + " 使用/装备   " +
            UI::paint("[2]", UI::Color::BrightYellow) + " 卸下武器   " +
            UI::paint("[3]", UI::Color::BrightYellow) + " 卸下防具");
        frame.addLine(
            UI::paint("[4]", UI::Color::BrightYellow) + " 卸下饰品   " +
            UI::paint("[0]", UI::Color::BrightYellow) + " 返回");
    }
    frame.render();
}

void Game::showEncounterCutscene(const Monster& monster) const {
    UI::clearScreen();

    const UI::Color tint = MonsterVisual::tint(monster.getColor());

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint("遭遇 · " + monster.getName(), tint));
    frame.addBlank();

    for (const std::string& line : monster.getArt()) {
        frame.addCentered(UI::paint(line, tint));
    }

    frame.addBlank();
    const int textStart = frame.rowCount();
    frame.addWrapped(monster.getEncounterText(), "  ");
    std::vector<int> typedRows;
    for (int index = textStart; index < frame.rowCount(); ++index) {
        typedRows.push_back(index);
    }
    frame.addBlank();
    frame.renderTypewriter(typedRows);

    UI::waitForEnter(UI::paint("  按回车迎战 > ", UI::Color::BrightRed));
}

std::unique_ptr<Monster> Game::createRandomMonster(int floor) const {
    std::unique_ptr<Monster> monster;
    const int roll = Random::integer(0, 99);
    if (roll < 40) {
        monster = std::make_unique<RuinsRat>();
    } else if (roll < 75) {
        const SlimeElement element = Random::chance(0.5)
                                          ? SlimeElement::Water
                                          : SlimeElement::Fire;
        monster = std::make_unique<Slime>(element);
    } else {
        monster = std::make_unique<Goblin>();
    }
    monster->scaleForFloor(floor);
    return monster;
}

std::unique_ptr<Monster> Game::createGuardian() const {
    return std::make_unique<Guardian>(player_.getLevel());
}

std::unique_ptr<Monster> Game::createMimic() const {
    return std::make_unique<Mimic>(player_.getLevel());
}

void Game::grantChestLoot(std::vector<std::string>& lines) {
    const int roll = Random::integer(0, 99);

    if (!hasRelic() && !hasStoryFlag("relic.interpreted") &&
        player_.getInventory().canAdd() && roll < 8) {
        player_ + std::make_unique<Relic>("刻纹石板", 80);
        lines.push_back("宝箱底层压着一块刻满古国文字的" + std::string("刻纹石板") + "。");
        return;
    }

    if (roll < 45) {
        const int gold = Random::integer(15, 40);
        player_.gainGold(gold);
        lines.push_back("宝箱里有 " + std::to_string(gold) + " 枚金币。");
        return;
    }

    std::unique_ptr<Item> item;
    if (roll < 65) {
        item = std::make_unique<Potion>("红药水", 8, Potion::Effect::RestoreHp, 15);
    } else if (roll < 80) {
        item = std::make_unique<Potion>("蓝药水", 10, Potion::Effect::RestoreMp, 10);
    } else if (roll < 90) {
        item = std::make_unique<Weapon>("旧王都短剑", 30, 3);
    } else {
        item = std::make_unique<Armor>("旧王都护甲", 35, 3);
    }

    const std::string name = item->getName();
    if (player_.getInventory().canAdd()) {
        player_ + std::move(item);
        lines.push_back("宝箱里有：" + name + "。");
    } else {
        const int gold = item->getSellPrice();
        player_.gainGold(gold);
        lines.push_back("背包已满，你把" + name + "折成了 " +
                        std::to_string(gold) + " 枚金币。");
    }
}

std::string Game::showRewardRoom(bool& defeated) {
    defeated = false;
    UI::clearScreen();

    Frame frame;
    frame.addColumns(
        UI::paint("奖励房间", UI::Color::BrightCyan),
        UI::paint("宝箱", UI::Color::Yellow),
        65);
    frame.addDivider();
    frame.addBlank();

    for (const std::string& line : Sprites::chest()) {
        frame.addCentered(UI::paint(line, UI::Color::Yellow));
    }

    frame.addBlank();
    const int messageStart = frame.rowCount();
    frame.addWrapped("房间中央放着一只旧木箱。锁扣上没有灰，像刚被人擦过。", "  ");
    frame.addWrapped("箱盖轻轻动了一下。也可能只是风。", "  ");
    std::vector<int> typedRows;
    for (int index = messageStart; index < frame.rowCount(); ++index) {
        typedRows.push_back(index);
    }
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 打开宝箱   " +
        UI::paint("[0]", UI::Color::BrightYellow) + " 离开");
    frame.renderTypewriter(typedRows);

    const int choice = UI::readChoice(
        UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 1);
    if (choice == 0 || choice == -1) {
        return "你没有打开宝箱，退回通道。";
    }

    if (!Random::chance(0.3)) {
        std::vector<std::string> lines;
        lines.push_back("锁扣弹开。箱子里没有机关。");
        grantChestLoot(lines);
        showResult("宝  箱", lines, UI::Color::BrightYellow);
        return "你从奖励房间带回了一些东西。";
    }

    std::unique_ptr<Monster> mimic = createMimic();
    showEncounterCutscene(*mimic);

    Battle battle(player_, storyStage_);
    const BattleResult result = battle.fight(*mimic);

    if (result == BattleResult::Victory) {
        const int levelsGained = player_.gainExperience(mimic->getExpReward());
        player_.gainGold(mimic->getGoldReward());

        std::vector<std::string> lines;
        lines.push_back("宝箱怪倒下了。箱盖里没有舌头，只有一排断牙。");
        lines.push_back("获得 " + std::to_string(mimic->getGoldReward()) + " 金币、" +
                        std::to_string(mimic->getExpReward()) + " 经验。");

        std::unique_ptr<Item> drop = mimic->rollDrop();
        if (drop) {
            const std::string dropName = drop->getName();
            if (player_.getInventory().canAdd()) {
                player_ + std::move(drop);
                lines.push_back("掉落：" + dropName + "。");
            } else {
                lines.push_back("掉落：" + dropName + "，但背包已满。");
            }
        }

        lines.push_back("它的肚子里还塞着上一批冒险者的东西。");
        grantChestLoot(lines);

        if (levelsGained > 0) {
            lines.push_back("升级！你现在是 Lv." + std::to_string(player_.getLevel()) + "。");
        }
        showResult("宝箱怪 · 胜利", lines, UI::Color::BrightYellow);
        return "你从宝箱怪的残骸里捡回了一些东西。";
    }

    if (result == BattleResult::Defeat) {
        defeated = true;
        return handleDefeat(mimic->getName());
    }

    showResult("逃  离", {"你退出了奖励房间。"}, UI::Color::Gray);
    return "你退出了奖励房间。";
}

void Game::showReturnCutscene() const {
    UI::clearScreen();

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint("你沿着原路返回工棚。", UI::Color::BrightCyan));
    frame.addBlank();

    for (const std::string& line : PlayerSprite::lines(player_)) {
        frame.addCentered(line);
    }
    frame.addCentered(UI::paint(player_.getName(), UI::Color::BrightCyan));

    frame.addBlank();
    frame.addCentered("矿灯的光从工棚那头照了过来。");
    frame.addBlank();
    frame.render();

    UI::sleepFor(900);
}

void Game::showResult(const std::string& title,
                      const std::vector<std::string>& lines,
                      UI::Color color) const {
    UI::clearScreen();

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint(title, color, true));
    frame.addBlank();
    for (const std::string& line : lines) {
        frame.addCentered(line);
    }
    frame.addBlank();
    frame.renderTypewriter();

    UI::waitForEnter(UI::paint("  按回车返回工棚 > ", UI::Color::BrightGreen));
}

std::string Game::explore() {
    if (storyStage_ == 0 && !hasStoryFlag("main.receipt")) {
        return "这班的工单是送报告，不是下矿。先去风塔调度处；霍队等着那张回执。";
    }

    if (storyStage_ >= kStoryClueCount + 1) {
        showCoreSealedScene();
        return "你回到工棚。红门没有再打开。";
    }

    if (storyStage_ == kStoryClueCount) {
        if (enterCore()) {
            return "红门在身后合拢。你回到工棚。";
        }
        return "你暂时离开核心。炉心仍在下面跳动。";
    }

    advanceDay(1);
    player_.addOre(2);
    showEnterRuinsCutscene();
    const int runStage = storyStage_;
    showAreaIntro(runStage);

    const bool bossRun = (runStage == kStoryClueCount - 1);
    bool bossDefeated = false;
    bool clueFound = false;
    int floor = 1;
    int depth = 0;

    const auto grantVictoryRewards = [&](Monster& monster) {
        const int levelsGained = player_.gainExperience(monster.getExpReward());
        player_.gainGold(monster.getGoldReward());

        std::vector<std::string> lines;
        lines.push_back("你击败了" + monster.getName() + "。");
        lines.push_back("获得 " + std::to_string(monster.getGoldReward()) + " 金币、" +
                        std::to_string(monster.getExpReward()) + " 经验。");

        std::unique_ptr<Item> drop = monster.rollDrop();
        if (drop) {
            const std::string dropName = drop->getName();
            if (player_.getInventory().canAdd()) {
                player_ + std::move(drop);
                lines.push_back("掉落：" + dropName + "。");
            } else {
                lines.push_back("掉落：" + dropName + "，但背包已满。");
            }
        }

        if (levelsGained > 0) {
            lines.push_back("升级！你现在是 Lv." + std::to_string(player_.getLevel()) + "。");
            lines.push_back("HP/MP 已恢复，属性提升。");
        }
        showResult("胜  利", lines, UI::Color::BrightYellow);
    };

    enum class PendingEvent {
        None,
        Monster,
        Door,
        Trap,
        CaveIn,
        Corpse,
        Quiet,
        Boss,
        AncestorRoom
    };

    struct Pose {
        int playerScreen;
        int camera;
    };
    static const Pose poses[5] = {
        {4, 0},
        {30, 0},
        {48, 0},
        {48, 12},
        {48, 24}
    };

    PendingEvent pending = PendingEvent::None;
    std::unique_ptr<Monster> pendingMonster;
    const std::vector<std::string>* previewArt = nullptr;
    UI::Color previewColor = UI::Color::Gray;
    int step = 0;
    int eventsResolved = 0;

    const auto rollNextEvent = [&]() {
        step = 0;
        pendingMonster.reset();
        previewArt = nullptr;
        previewColor = UI::Color::Gray;

        if (bossRun && !bossDefeated && eventsResolved >= 2) {
            pending = PendingEvent::Boss;
            previewArt = &Sprites::guardian();
            previewColor = UI::Color::BrightMagenta;
            return;
        }

        // 第五层（纸库）固定触发低级送件员的遗体与未送达伤亡报告。
        if (runStage == 4 && !hasStoryFlag("corpse.story")) {
            pending = PendingEvent::Corpse;
            previewArt = &Sprites::corpse();
            previewColor = UI::Color::Gray;
            return;
        }

        if (floor == 5 && !hasStoryFlag("ancestor.read") && Random::chance(0.35)) {
            pending = PendingEvent::AncestorRoom;
            previewArt = &Sprites::ancestor();
            previewColor = UI::Color::Gray;
            return;
        }

        const int monsterChance = 25;
        const int doorChance = 15 + std::min(depth, 6) * 2;
        const int trapChance = 12;
        const int caveChance = 8;
        const int corpseChance = 10;
        const int roll = Random::integer(0, 99);

        if (roll < monsterChance) {
            pending = PendingEvent::Monster;
            pendingMonster = createRandomMonster(floor);
            previewArt = &pendingMonster->getArt();
            previewColor = MonsterVisual::tint(pendingMonster->getColor());
            return;
        }

        int threshold = monsterChance + doorChance;
        if (roll < threshold) {
            pending = PendingEvent::Door;
            previewArt = &Sprites::door();
            previewColor = UI::Color::Yellow;
            return;
        }

        threshold += trapChance;
        if (roll < threshold) {
            pending = PendingEvent::Trap;
            return;
        }

        threshold += caveChance;
        if (roll < threshold) {
            pending = PendingEvent::CaveIn;
            return;
        }

        threshold += corpseChance;
        if (roll < threshold) {
            pending = PendingEvent::Corpse;
            previewArt = &Sprites::corpse();
            previewColor = UI::Color::Gray;
            return;
        }

        pending = PendingEvent::Quiet;
    };

    const auto animateToStep = [&](int from, int to) {
        if (!UI::isInteractive()) {
            renderCorridor(floor, depth, runStage, poses[to].playerScreen,
                           poses[to].camera, previewArt, previewColor);
            return;
        }

        constexpr int kFrames = 5;
        for (int frame = 1; frame <= kFrames; ++frame) {
            const int playerScreen =
                poses[from].playerScreen +
                (poses[to].playerScreen - poses[from].playerScreen) * frame / kFrames;
            const int camera =
                poses[from].camera +
                (poses[to].camera - poses[from].camera) * frame / kFrames;
            renderCorridor(floor, depth, runStage, playerScreen, camera,
                           previewArt, previewColor);
            UI::sleepFor(45);
        }
        renderCorridor(floor, depth, runStage, poses[to].playerScreen,
                       poses[to].camera, previewArt, previewColor);
    };

    rollNextEvent();

    while (true) {
        renderCorridor(floor, depth, runStage, poses[step].playerScreen,
                       poses[step].camera, previewArt, previewColor);

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 1, 4);
        if (choice == 2) {
            showStatusScreen();
            continue;
        }
        if (choice == 3) {
            showInventoryScreen();
            continue;
        }
        if (choice == 4 || choice == -1) {
            showReturnCutscene();
            return "你沿着矿道退回工棚。";
        }

        ++depth;
        if (step < 4) {
            animateToStep(step, step + 1);
            ++step;
            if (Random::chance(0.08)) {
                triggerTravelDisaster();
            }
            if (step < 4) {
                continue;
            }
        }

        switch (pending) {
            case PendingEvent::Monster: {
                if (!pendingMonster) {
                    break;
                }
                showEncounterCutscene(*pendingMonster);

                Battle battle(player_, storyStage_);
                const BattleResult result = battle.fight(*pendingMonster);
                if (result == BattleResult::Victory) {
                    grantVictoryRewards(*pendingMonster);
                    if (!clueFound && !bossRun) {
                        showStoryBeat();
                        clueFound = true;
                    }
                    break;
                }
                if (result == BattleResult::Defeat) {
                    return handleDefeat(pendingMonster->getName());
                }

                showReturnCutscene();
                return "你退回矿道，决定先回工棚。";
            }

            case PendingEvent::Boss: {
                showStoryPage(
                    "核心门前",
                    {
                        "通道在尽头收窄，一扇没有把手的门嵌在岩壁里。",
                        "锁链已经松开，门后传来沉重而缓慢的呼吸声。",
                        "封存骑士从黑暗里驶出。它仍守着旧王朝的最后一道命令。"
                    },
                    UI::Color::BrightMagenta,
                    "  按回车迎战 > ");

                std::unique_ptr<Monster> boss = createGuardian();
                showEncounterCutscene(*boss);

                Battle battle(player_, storyStage_);
                const BattleResult result = battle.fight(*boss);
                if (result == BattleResult::Victory) {
                    grantVictoryRewards(*boss);
                    bossDefeated = true;
                    showStoryPage(
                        "守护者 · 封存解除",
                        {
                            "封存骑士的甲胄从胸口裂开。里面没有身体，只有一枚停转的齿轮。",
                            "它最后重复了一次旧命令：‘封存……完成。’",
                            "挡在门前的锁链松开了一道。门上的识别装置随即亮起。"
                        },
                        UI::Color::BrightMagenta,
                        "  按回车继续 > ");
                    if (!clueFound) {
                        showStoryBeat();
                        clueFound = true;
                    }
                    break;
                }
                if (result == BattleResult::Defeat) {
                    return handleDefeat(boss->getName());
                }

                showReturnCutscene();
                return "你退回通道。封存骑士仍守在核心门前。";
            }

            case PendingEvent::Door: {
                std::string doorMessage;
                if (!handleCorridorDoor(floor, doorMessage)) {
                    return doorMessage;
                }
                break;
            }

            case PendingEvent::Trap:
                handleCorridorTrap(floor);
                break;

            case PendingEvent::CaveIn: {
                int nextFloor = floor;
                handleCorridorCaveIn(floor, nextFloor);
                floor = nextFloor;
                break;
            }

            case PendingEvent::Corpse:
                handleCorridorCorpse();
                break;

            case PendingEvent::AncestorRoom:
                showAncestorRoom();
                break;

            case PendingEvent::Quiet: {
                static const std::vector<std::string> quietLines = {
                    "你继续往前走。火把的光只够照亮脚下几步。",
                    "通道里只有水滴声。你听了一会儿，确定那不是脚步。",
                    "墙上有一道旧裂缝，形状像某种被遗忘的文字。",
                    "你停下来辨认方向。回声从更深的地方传回来。"
                };
                showStoryPage(
                    "通道",
                    {quietLines[static_cast<std::size_t>(
                        Random::integer(0, static_cast<int>(quietLines.size()) - 1))]},
                    UI::Color::Gray,
                    "  按回车继续 > ");
                break;
            }

            case PendingEvent::None:
                break;
        }

        ++eventsResolved;

        rollNextEvent();
    }
}


void Game::renderFarewell(const std::string& warning) const {
    UI::clearScreen();

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint("这  一  班  结  束  了", UI::Color::BrightYellow, true));
    frame.addBlank();
    frame.addCentered("你离开了七号矿场。");
    frame.addCentered("矿灯在身后熄灭，旧王都的回声渐渐远去。");
    frame.addBlank();
    frame.addCentered("最终等级 Lv." + std::to_string(player_.getLevel()) +
                      "    金币 " + std::to_string(player_.getGold()));
    if (!warning.empty()) {
        frame.addBlank();
        frame.addWrapped(warning, "  ");
    }
    frame.addBlank();
    frame.renderTypewriter();
}
