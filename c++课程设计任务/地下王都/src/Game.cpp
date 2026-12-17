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

// 每一幕对应一个探索区域。线索在区域尽头发现，而不是一进城就自动弹出。
struct AreaInfo {
    std::string act;
    std::string name;
    std::vector<std::string> intro;
    std::vector<std::string> travel;
};

const std::vector<AreaInfo>& areas() {
    static const std::vector<AreaInfo> data = {
        {
            "第一幕", "裂口",
            {
                "矿道在第七十米处断开。旧王都就埋在下面，像一具没来得及入土的尸体。",
                "裂缝深处亮着红光，一明一暗。你告诉自己那只是炉火，身体却先一步停住。",
                "工牌贴着胸口发烫。终端照旧记下深度，仿佛只要数字还在增长，你就不算失踪。"
            },
            {
                "你沿矿车轨道往下。\n头灯只照得见前面三步，剩下的路交给黑暗保管。",
                "旧王都的炉形纹章被煤灰盖住一半。\n缺角处和你工牌背面的记号严丝合缝，像有人早就替你量过。",
                "前厅尽头没有门，只有一道向下的裂缝。\n红光从底下透上来，像在等你犯错。"
            }
        },
        {
            "第二幕", "冻仓",
            {
                "西区冷得像一口没盖好的棺材。矿工叫这里冻仓。",
                "粮袋冻成石块，值班记录却停在同一天，像连时间也被扣了配给。",
                "有人试过按节气预警。没用，灾祸从不照日历上班。"
            },
            {
                "霜层下埋着来不及运走的粮袋。\n每一袋都硬得像石头，也沉得像一笔没人认的债。",
                "墙上的日期停在盛夏。\n记录者反复写：又下雪了，没有预兆。写到最后，字迹比霜还乱。",
                "后门被冰封死。\n门缝里却涌出热气，像更深处有什么东西还没死透。"
            }
        },
        {
            "第三幕", "铜盘站",
            {
                "中区的观测站塌了一半。铜盘断了，指针还固执地指向地下。",
                "旧地图上的震中全连向同一处无名深层。地图画得很仔细，唯独没写那里埋着什么。",
                "矿工叫它铜盘站。终端叫它观测站。名字不同，报废得倒很一致。"
            },
            {
                "铜盘歪向一侧，指针仍钉着地下。\n它坏了，却比活人更清楚该看哪里。",
                "地面裂开一道细缝。\n每次它张开，煤灰就往上跳，像有什么在下面吐气。",
                "旧地图铺在桌上。\n所有震中都指向同一片空白，空白总比答案安全。"
            }
        },
        {
            "第四幕", "热炉",
            {
                "东区工坊被高温烧穿。管道垂在半空，空气里全是铁锈和硫磺味。",
                "阀门卡死在开启位置。墙上的警告只剩两个字：停炉。没人听，或者已经没人能听。",
                "你第一次听见“地心炉”这个名字。名字倒是体面，烧起来不挑人。"
            },
            {
                "管道表面留着烧灼后的暗红。\n靴底踩过碎屑，脆响像有人在身后掰骨头。",
                "半熔的阀门卡在开启位置。\n墙上的警告只剩两个字：停炉。警告还在，听的人不在了。",
                "工坊尽头的门被铁水封死。\n热浪仍从门缝里挤出来，里面那东西大概还没学会停下。"
            }
        },
        {
            "第五幕", "纸库",
            {
                "内城档案馆泡过水，矿工叫它纸库。纸比人耐泡，至少还能留下几句遗言。",
                "书架倒成一片，封蜡上的旧王朝印记还认得自己。",
                "你从浑水里捞起一卷王室日志。它没烂透，运气比写日志的人好。"
            },
            {
                "书架全倒了。\n纸页泡得发胀，字迹却赖着不肯消失。",
                "王室日志摊在桌上。\n最后几页被撕走，撕得很急，像有人怕你读到结尾。",
                "封蜡上压着旧王朝的炉形印。\n你刚碰到它，工牌就在胸口发热，认得比你快。"
            }
        },
        {
            "第六幕", "倒街",
            {
                "下层没有路，只有半座陷进地底的街区。城还在，住过的人已经被账册划掉。",
                "你踩着屋顶往下走，像穿过一座倒过来的坟场。",
                "新国公文只写救灾和失踪。炉心没有名字，死者倒有一长串编号。"
            },
            {
                "你踩着倾斜的屋顶往下走。\n脚下曾是街道，现在只剩倒悬的石檐。",
                "一扇窗里还亮着灯。\n走近才看清，那是地底裂缝映出的火，不是有人等你回家。",
                "半座钟楼埋在瓦砾里。\n钟停在灾害发生的那刻，倒比活人记性好。"
            }
        },
        {
            "第七幕", "铁人廊",
            {
                "回廊两侧立着四尊骑士机械。前三尊停了，像终于获准休息。",
                "最后一尊仍在巡行。甲胄摩擦声从黑暗里传来，准时得像点名。",
                "门上刻着四个词：控制、防卫、配给、封存。听起来每一项都有人替你决定。"
            },
            {
                "回廊两侧各有三座空基座。\n第四座还拴着断链，像有人曾试着把它留下。",
                "甲胄摩擦声从黑暗里传来。\n它走得很慢，却从不迟到。",
                "石门挡在回廊尽头。\n上面刻着控制、防卫、配给、封存——没有一个词提到活人。"
            }
        },
        {
            "终幕", "红门",
            {
                "门厅里没有风，头灯的光却向门内偏。像连光都想进去看看。",
                "识别装置亮起，又暗下去。它在等一个签名，耐心得不像一台旧机器。",
                "工牌在胸口发烫。终端第一次没记你的位置，看来它也不知道该把你算给谁。"
            },
            {
                "门厅里没有风。\n头灯的光却朝门内偏，像有什么在里面牵着它。",
                "识别装置亮起微光，又熄灭。\n它在等一个签名，等得比你有耐心。",
                "脉动越来越近。\n苍老的声音从几百年前传来，像一份迟到太久的催缴单。"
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
                "你停在裂缝前。红光一明一暗，像地底还留着一口气。",
                "你碰了碰石壁，工牌立刻震了一下。看来它比你更愿意认亲。"
            },
            {
                "石壁上没字，只有反复刻下的缺角炉形。有人怕你看不懂，刻了一遍又一遍。",
                "刻痕很新，边缘却没有指纹。留下记号的人，连证明自己来过都不敢。",
                "粉笔箭头指向更深处，是矿工的画法。下井的人总爱给后来者留方向，仿佛方向能救命。"
            },
            {
                "这记号你见过。工牌背面也有一个，像一张不肯作废的旧通行证。",
                "回声终于有了方向：向下。坏消息至少开始说得清楚了。"
            }
        },
        {
            "冻仓",
            {
                "粮仓门被冰封。砸开后涌出的不是冷气，是盛夏的霉味，像灾难还在里面发酵。",
                "值班记录停在同一天，纸边结霜。日期没动，人也就不用负责了。"
            },
            {
                "记录写着：午后降雪，粮袋冻结，井口封闭。像在写一份普通工单。",
                "雪灾没有规律。有人试过按节气预警，没用，天灾连日子都不肯报。",
                "末尾的话被划掉了：‘地下的热源沉寂了。’划得很重，像怕这句话活过来。"
            },
            {
                "雪未必从天上来。至少，没人能证明它只从天上来。",
                "官修的三灾也许共用一个源头。把它们分开写，责任也就能分开推。"
            }
        },
        {
            "铜盘站",
            {
                "观测站的铜盘断了，指针仍指向矿场正下方。坏掉的东西有时比报告诚实。",
                "旧地图标出所有震中，全连向同一片无名深层。那里空白得很干净。"
            },
            {
                "旁注写着：‘支撑结构正在失效，不是单一断层。’报告写得克制，裂缝可没那么客气。",
                "旧王朝在这里监测地脉，记录提到一处封存的核心设施。名字被刮掉了。",
                "地图角落有行矿工字：‘门在下面。别信穿灰袍的人。’写字的人大概没能回来解释。"
            },
            {
                "如果震动都来自同一处，那三灾或许只是同一场事故的三种说法。",
                "你想起队长每天那句‘再等一天’。日子倒是一天没少。"
            }
        },
        {
            "热炉",
            {
                "工坊管道烧得变形，阀门卡在开启位置。它们都知道该停，只有炉心不肯。",
                "警告牌只剩两个字：停炉。字还清楚，来不及读的人已经不在了。"
            },
            {
                "残存铭文终于写出全名：地心炉。名字听着庄严，像是能替造它的人免责。",
                "旧王朝国王下令建造它，用来引导地脉能源。王命落款还在，后果没有署名。",
                "记录警告：热量与压力无法稳定控制。警告被归档，炉子继续运转。",
                "火不是从外面烧进来的。炉心自己失控了，没人替它踩刹车。",
                "矿工粉笔字：‘班组试过切管道取电池。别学。’后面还画了个骷髅。"
            },
            {
                "雪、地震、火，三条线终于并到一处。原来灾难也会排队，只是没人通知你。",
                "你咳了一声，胸口像有铁屑刮过。线索越清楚，身体越不配合。"
            }
        },
        {
            "纸库",
            {
                "档案馆的书架倒成一片。你从积水里捞出王室日志，纸没烂透，字也没打算放过谁。",
                "封蜡上的炉形印已经发黑。王朝死了，印章倒还留着。"
            },
            {
                "日志记载：国王下令停止扩建，随后亲自进入核心区域。命令来得晚不晚，日志没说。",
                "最后一页只写：‘炉火已熄。不要让后来者重新点燃它。’像是在给未来的人留一道陷阱。",
                "国王离开王都时带走了关键图纸。剩下的人只能照着残页猜。",
                "末尾几页被撕走，断口很新。有人不想让这段历史安静地躺着。"
            },
            {
                "国王造了炉，又亲手关上。可他偏偏留下这扇门，是想让谁来替他收尾？",
                "你碰到封蜡，工牌里的旧签名又热起来。它认得这段历史，你不认得。"
            }
        },
        {
            "倒街",
            {
                "半座街区陷进地底。你踩着屋顶往下走，穿过一座连逃跑方向都倒过来的城市。",
                "窗里亮着灯。走近才知道那是裂缝的火光，没人住在那里。"
            },
            {
                "三处灾区的记录拼起来：寒冷、震动、火焰，都在地下设施异常后出现。巧合多了，就像一份被删过的报告。",
                "新国公文记了救灾、迁移和失踪人数。地心炉三个字，一份也没有。",
                "公文把三灾写成天灾。矿工账本另记第四灾：矿害、封井、抛弃。后面还附了欠薪。",
                "第四灾没有官方名字，只刻在死者工牌背面。死人终于有了发言权，可惜没人听。"
            },
            {
                "这不是阴谋，也不是天罚。只是一台被遗忘的旧机器正在坏掉，坏了很久。",
                "它还在坏。下一次灾难不会等你把报告读完。"
            }
        },
        {
            "铁人廊",
            {
                "回廊两侧立着四尊骑士机械。前三尊停摆，第四尊还在巡行。",
                "它的甲胄刻着“封存”。这地方只剩它还记得自己的工作。"
            },
            {
                "旧刻文记下四种职责：控制、防卫、配给、封存。职责写得齐全，唯独没有停机。",
                "幸存者把它们画成征服、战争、饥荒、死亡。传说和记录互相推诿，指的却是同一批铁影。",
                "矿工粉笔字：‘铁人只挡路。别跟它讲理。’有人显然试过。",
                "地上有截断绳，绳结是矿卫队的手法。撤退的人没来得及收拾。"
            },
            {
                "它们未必制造了灾难，只是在执行几百年前的命令。命令过期了，刀还没钝。",
                "最后一尊骑士挡在红门前。它发现你了，脚步却没有停。"
            }
        },
        {
            "红门",
            {
                "识别装置亮起。它不看你的脸，也不在乎你填了什么物种。",
                "它读出一道旧王朝留下的签名，像从一堆死档里翻出了你。",
                "签名沿旧王的同源序列留了几百年，微弱得快要断掉，偏偏还没断。"
            },
            {
                "记录说旧王没有子嗣，停炉前把紧急权限留给同源者。留给谁，倒是没写清。",
                "地心炉没有意志。封存失效后，它只是一遍遍发出求援信号，没人接。",
                "所谓“修复者”，不过是后人替这项权限起的名字。名字比责任好听。",
                "新国把旧王朝的钥匙碎片写进每张工牌。终端只认签名，不认持牌的人。"
            },
            {
                "工牌上的物种是你自己填的；旧装置只认那道签名。你连被认出来都不是因为自己。",
                "你得到的是进入核心的资格，不是命令。总算有一件事没人能替你决定。",
                "门开了。里面没有王座，只有一台仍在发热的旧机器，和迟到了几百年的账。"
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
            "talk.disaster", "传闻", "队长的封井广播",
            {
                "队长说：封井第 21 天，救援今天到。广播准时，救援没有。",
                "终端的救援状态没更新。配给还剩 16 天，倒计时比承诺更守时。",
                "他每天同一时间广播，像替一个已经不存在的国家打卡。"
            }
        });
        entries.push_back({
            "talk.ruins", "暗线", "队长办公室的家书",
            {
                "队长工牌夹层里藏着女儿的画：一座风塔，一个从塔上下来的爸爸。画上没有断掉的升降索。",
                "妻子最后一封信只写：别回来，上面不安全。短短几个字，够他等很多年。",
                "他把药托上升降索。铃没响。那封信也没替他回答该不该等。"
            }
        });
        entries.push_back({
            "talk.knights", "传闻", "铁人廊的传说",
            {
                "矿工把四尊守护机械叫作征服、战争、饥荒、死亡。给机器起个坏名字，总比承认它听命于人容易。",
                "队长说，最后一尊甲胄上写着‘封存’，只守红门。守了几百年，也没人来交班。",
                "失踪班组在铁人廊留下断绳。绳子断了，人没回来，记录上只多了一行缺勤。"
            }
        });
        entries.push_back({
            "ancestor.room", "暗线", "第五层的绞索",
            {
                "塌陷矿道尽头封着一间休息室。门外堆的石头很整齐，像有人特意不想让里面的人出来。",
                "梁上垂着半截绳索。遗骸下面的矿灯早灭了，黑暗替它守了很久。",
                "墙上刻着缺角的炉形，和工牌背面的记号很像。旧账总会找到新的人。"
            }
        });
        entries.push_back({
            "ancestor.truth", "暗线", "半张工牌",
            {
                "遗骸穿着旧式矿工服，身边只有矿灯、镐和半张工牌。能带走的东西不多，留下的倒够吓人。",
                "断口和你的工牌正好拼上，班组编号也一样。巧合已经多到像有人在安排。",
                "终端给他的最后记录是‘缺勤’。可你记得，他和你同一班下井。机器不撒谎——它只登记被允许的事。"
            }
        });
        entries.push_back({
            "relic.slate", "古物", "刻纹石板",
            {
                "配给员认出这是古国刻纹石板。柜台上少见能换来钱以外东西的旧物。",
                "石板记着第五层一条旧矿道，以及一间被钉死的休息室。钉门的人似乎不想让里面的东西被找到。",
                "配给员下井前读过几年旧文字。他收下石板，给你九折。知识没让他变好心，只让他会算价。"
            }
        });
        entries.push_back({
            "tavern.ash", "传闻", "大灶的灰肺传闻",
            {
                "大灶管事说灰肺不传染，可没人肯和病人共用一把勺子。恐惧不需要证据，只需要一张干净的嘴。",
                "矿医只能缓解，不能治。每口尘都记在肺里，账单没人签收。",
                "官修三灾，矿工说四灾。第四灾叫矿害——是上面的人留下的。"
            }
        });
        entries.push_back({
            "tower.gate", "地点", "风塔的升降索",
            {
                "风塔是矿场唯一通向地面的竖井。门还在，路却不一定通。",
                "升降索停在半空，铃绳上积了一层灰。没人来过，灰替你证明。",
                "队长每天准时站在塔下，等那声一直没响的铃。守约的人看起来总像傻子。"
            }
        });
        entries.push_back({
            "event.ration", "事件", "大灶抢粮",
            {
                "配给只剩最后一袋，有人掀翻了大灶的锅。饿到这份上，规矩比粥还稀。",
                "矿卫举起枪。老锤挡在中间，队长没有下令，也没有阻止。",
                "你选了一边。矿镇记得这件事，活下来的人记得更久。"
            }
        });
        entries.push_back({
            "event.merchant", "事件", "老鸦带来的亡国消息",
            {
                "老鸦说：上面没了。新国也没了。消息从他嘴里出来，像一笔终于结清的坏账。",
                "王都中心被四骑士清洗过，掌权者死光，文件堆着没人签收。连亡国都没办手续。",
                "他盯着你的工牌：‘不过，旧王都的门还认这个。’死人和机器，倒都记性不错。"
            }
        });
        entries.push_back({
            "ore.lung", "状态", "灰肺",
            {
                "矿工把矿石病叫灰肺。没有特效药，也没有治愈这回事。",
                "咳嗽、胸闷、咳出灰。越往深处走，身体越像一张欠条。",
                "有人拿矿石换药，有人拿命换灯。账本不会替你选。"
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
            return "红门已封";
        case 2:
            return "真相已带回";
        case 3:
            return "碎片已取走";
        case 4:
            return "你已离开";
        default:
            return "终幕已完成";
    }
}

std::string endingCampLine(int ending) {
    switch (ending) {
        case 1:
            return "红门封着。终端还在报工日，像只要数字没停，一切就还算正常。";
        case 2:
            return "矿镇还没安静下来。挨过饿的人，夜里也睡不踏实。";
        case 3:
            return "灯还亮着，咳嗽声也没少。矿镇把这叫撑住了。";
        case 4:
            return "风塔下少了一个人。等候的位置还空着，像有人会回来补上。";
        default:
            return "红门关着。没人再提门后那台机器，提了也不会让它停下来。";
    }
}

std::string endingCoreLine(int ending) {
    switch (ending) {
        case 1:
            return "红门封死了。门后仍有脉动，封条倒是贴得很平整。";
        case 2:
            return "红门开着。真相已经带回矿镇，接下来轮到活人承担它。";
        case 3:
            return "核心缺了一块，仍在发热。你换来的药有期限，留下的裂口没有。";
        case 4:
            return "红门关着。你不再回头，矿镇也不会因为少了你就停下。";
        default:
            return "红门不再打开。终端会替你记下这件事，反正它还在值班。";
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
// 國民黨之民族主義，其目的在使中國民族得自由獨立於世界。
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
            return "别在裂缝前停太久。地底记得你的脚步，活人未必。";
        case 1:
            return "雪灾没有周期。日期不对时，先别急着怪天气。";
        case 2:
            return "震中不在断层。所有线都指向矿场正下方，地图却偏偏留了白。";
        case 3:
            return "炉心不是神。它只是台坏掉的机器，没人肯承认自己造过。";
        case 4:
            return "国王关过它一次，还把门留给后人。大概觉得总有人会替他收尾。";
        case 5:
            return "新国的公文里没有炉心。没写下来的东西，照样能把人烧死。";
        case 6:
            return "四骑士里，只有封存还醒着。它守着一道没人记得的命令。";
        case 7:
            return "门认签名，不认工牌上的物种。它找的是旧血脉，不是你这个人。";
        default:
            return "往下走，别回头。回头也没人替你留路。";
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
    } else {
        showCityEntryNarration();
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

    const std::vector<std::string> remind = {
        "警告：游戏前详阅",
        "有极少数的人在观看一些视觉影像时可能会突然癫痫发作，这些影像包括电子游戏中出现的闪光或图形。在",
        "进行电子游戏时，这些人可能会出现癫痫症状。甚至连不具有癫痫史的人，也可能在进行电子游戏时，出现",
        "类似癫痫症状。如果您或您的家人有癫痫史，请在进行游戏之前先与医生咨询。如果您在游玩电子游戏时出",
        "现以下症状，包括眼睛疼痛、视觉异常、偏头痛、痉挛或意识障碍(诸如昏迷)等，请立即中止游戏，并且",
        "请您于再次进行本游戏之前咨询您的医生。",
        "/n",
        "除上述症状外，当您感到头痛、头晕眼花、恶心想吐或类似晕车症状时，以及当身体的某些部位感到不舒服",
        "或疼痛时，请立即中止游戏。若在中止游戏后，症状仍没有减退，请立即寻求医生的诊疗。"};
    for (const std::string& line : remind) {
        frame.addCentered(UI::paint(line, UI::Color::BrightRed));
    }

    frame.addBlank();
    frame.addCentered("抵制不良游戏，拒绝盗版游戏。注意自我保护，谨防受骗上当。");
    frame.addCentered("适度游戏益脑，沉迷游戏伤身。合理安排时间，享受健康生活。");
    frame.addCentered("审批文号：无名出审[2989] 40号 BZXS 111-2-333-12332-4 出版单位：████工作室");

    frame.addBlank();
    frame.addCentered(UI::paint("著作权人：骗你的，没有",
                                UI::Color::BrightYellow));
    frame.addCentered(UI::paint("去你的《网络游戏行业防沉迷自律公约》",
                                UI::Color::Gray));
    frame.render();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::showPrologueScreen() const {
    showStoryPage(
        "序章 · 封井第 21 天",
        {
            "你应当知道自己是谁，一个怎样的人，或是其他的什么东西",
            "朋友——请允许我如此称呼你——尽管我的存在与否毫无意义",
            "可怜的家伙，你不过是帝国的耗材",
            "那你活着又有什么意义呢？", 
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");

    showStoryPage(
        "  ",
        {
            "国家，公民，自由",
            "这些似乎与你毫无关系",
            "你似乎听说过，你好像是新国乱臣贼子的后人，前朝的遗民之后",
            "可惜，这没什么关系了",
            "你要念新国的好，尽管你是个奴隶性质的“公民”罢了"
        },
        UI::Color::BrightMagenta,
        "  按回车继续 > ");

    showStoryPage(
        "  ",
        {
            "新国声称为了周边一个新起之秀的安定，又大肆征兵，征粮，征矿",
            "或许是这些几年前，或许是好几十年前",
            "或者说，新历950年",
            "帝国——抱歉——请让我如此称呼这个不自称是帝国的帝国",
            "开始大量失踪人口",
            "显然，你也是失踪的一员",
            "尽管你仍记得自己接到里长的指示，与这许多人一同来到这里做工",
            "不过，别骗自己了，可怜的囚徒",
        },
        UI::Color::BrightMagenta,
        "  按回车继续 > ");

    showStoryPage(
        " ",
        {
            "哦不，你也该醒了"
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
    frame.addCentered(UI::paint("不过，你没有拒绝的权力。", UI::Color::Gray));
    //这里等会改一下，强制开始游戏，没有退路，只有成功，或者死亡（删档），但给个回溯，可以在营地“醒来”
    frame.addBlank();
    frame.addCentered("为了不背上叛国的罪名处决，你只能前进");//这里强制进入注册界面
    frame.addCentered("废什么话，快走");
    frame.addBlank();
    frame.renderTypewriter();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::Green));
}//这里的功能记得改 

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
    frame.addWrapped("冷风从下井道往上灌。井口外堆着没运走的矿石，以及，不知道是谁人的尸体", "  ");
    frame.addWrapped("井口半塌，忽明忽暗。一个残破的工牌机杵在入口，显然你知道，其旁边的守卫对你已经很不耐烦了。", "  ");
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 下井   " +
        UI::paint("[0]", UI::Color::BrightYellow) + " 离开游戏");//这里改一下，输入0之后打印“毫无意义的举动”，然后只留下1的选项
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
    rightRows.push_back(UI::center(cardLine("工日  ██"), 54));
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
// 由是言之，自辛亥革命以後，以迄於今，中國之情況不但無進步可言，且有江河日下之勢。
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
                UI::paint("[0]", UI::Color::BrightYellow) + " 返回下井道");//骗你的，回不去（记得改一下功能）
        } else if (summary.fileExists) {
            frame.addLine(
                UI::paint("[1]", UI::Color::BrightYellow) + " 重新登记工牌   " 
                // UI::paint("[0]", UI::Color::BrightYellow) + " 返回下井道"
                );
        } else {
            frame.addLine(
                UI::paint("[1]", UI::Color::BrightYellow) + " 登记工牌   " 
                // UI::paint("[0]", UI::Color::BrightYellow) + " 返回下井道"
                );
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
            "「新国矿业总局第██矿场，工日 ██。」",
            "「██第 ██ 天。救援状态：未更新。」",
            "「███████████████ ， ██████。请下井。」"};
    }
    if (summary.fileExists) {
        return {
            "工牌机：>「工牌损坏」<",
            "「劳动账户无法读取。请重新登记。」",
            "「当然，没人在乎你是谁」"
        };
    }
    return {
        "工牌机：>「没有工牌」<",
        "「新国矿业总局第██矿场。登记劳动账户。」",
        "「姓名、性别、自报物种。工号由系统分配。」"
    };
}

bool Game::registerNewIdentity(std::string& message) {
    const std::string name = readIdentityText("  登记工牌姓名（直接回车取消） > ", 10);
    if (name.empty()) {
        message = "工牌登记取消。连名字都不肯留，系统也没意见。";
        return false;
    }

    std::string gender;
    if (!chooseIdentityGender(gender)) {
        message = "工牌登记取消。反正填什么，工牌机也不信。";
        return false;
    }

    std::string species;
    if (!chooseIdentitySpecies(species)) {
        message = "工牌登记取消。自报物种这一栏，本来就没人当真。";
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
    frame.addCentered(UI::paint("你已经习惯了井口的昏暗，比你记忆里里自己的家还习惯。", UI::Color::BrightCyan));
    frame.addBlank();
    frame.addCentered("矿灯在头顶摇晃，照出一排低头走路的矿工，看起来并不比你以前在农场里见过的畜生更高尚");
    frame.addCentered("称呼和交流似乎没有意义，这很压抑，我知道，但你们确实没什么可以交流的");
    frame.addCentered("靠手里的工牌领配给，尽管是不是自己的工牌都不重要");
    frame.addCentered("终端还在报工日，你忘记了自己何时来到这里的，放心，这不是奴隶要想的事情");
    frame.addCentered("该死，你从随行的守卫那与几人身体还算强壮的人领了一把剑，当然开路的耗材并不多，与其保护，守卫更多应该做的是监督");
    frame.addBlank();
    frame.addCentered(UI::paint(player_.getName() + "，████。",
                                UI::Color::BrightYellow));
    frame.addCentered(UI::paint("工牌：" + player_.getName() + " · " +
                                player_.getGender() + " · " + player_.getSpecies(),
                                UI::Color::Gray));
    frame.addBlank();
    frame.renderTypewriter();

    UI::waitForEnter(UI::paint("  按回车继续 > ", UI::Color::BrightGreen));
}

void Game::showReawakening() const {
    showStoryPage(
        "梦 · ██████",
        {
            "你已不知几次梦见那条矿道了,死亡总是如影随形",
            "你梦见过许多次的死亡，被各种怪物杀死，或是被守卫处决，或是各种原因横死，以致于你总是怀疑",
            "以致于你总是怀疑自己是不是还活着，或是已经死了",
            "生活中如复一日的下矿，你或许已经是一个老人了，倒不是你老得快，只是身边的人死得太快了",
        },
        UI::Color::BrightMagenta,
        "  按回车继续 > ");

    showStoryPage(
        "醒来 · 工棚",
        {
            "你在工棚的铺位上醒来，你应该庆幸，自己还活着，",
            "你或许该咒骂教你热爱生活珍惜生命的官员们，",
            "艰苦的下矿生活几乎要了你的命",
            "或许死后的世界比现在好多了",
            // "今天是第 " + std::to_string(day_) + " 天。救援没来，配给只剩 " +
            //     std::to_string(rationDays(day_)) + " 天。",
            "或许你真的想死了"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");

    std::vector<std::string> memory = {
        "你想起井口、工牌机，还有那台从不漏报工日的终端。它记得你，比任何活人都牢。",
        "你记得自己迈出的每一步，也记得每一次都可以停下。",
        "可你没有停。下井像是你自己的决定，",
        "又像某个更古老的东西早替你选好了路。你只是照着走。"
    };

    if (storyStage_ >= kStoryClueCount + 1) {
        memory.push_back("你记得自己站在炉心前，作了一个不能撤回的选择。机器替你记着，省得你装忘了。");
    } else if (storyStage_ == kStoryClueCount) {
        memory.push_back("红门已经打开。门后有什么在等你？答案大概是某种还没用完你的东西。");
    } else if (storyStage_ > 0) {
        memory.push_back("你记得自己已经往下走过 " + std::to_string(storyStage_) +
                         " 层矿道。");
    } else {
        memory.push_back("你还没真正走进旧王都矿层。别急，深处一直都在，哪儿也去不了。");
    }
    memory.push_back("矿灯啪地响了一声。你站起来，想弄清那根线通向哪里。好奇心不贵，命才贵。你还是去了。");

    showStoryPage("回忆 · 来时的路", memory, UI::Color::BrightYellow,
                  "  按回车继续 > ");
}

void Game::showEnterRuinsCutscene() const {
    UI::clearScreen();

    Frame frame(105);
    frame.addBlank();
    frame.addBlank();
    frame.addCentered(UI::paint(storyStage_ == 0 ? "你推开工棚后的矿道门。" : "你又推开那扇矿道门。",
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
    frame.addCentered("湿冷的风从地底钻上来，迎面撞在头灯上。深处像是在催你，或者只是风向正好。");
    frame.addCentered("矿车轨道在脚下震了一下。你沿巷道走进旧王都，至少地图还肯这么称呼它。");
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
    lines.push_back("你又站在红门前。识别装置熄了，连这扇门都懒得再认你一次。");

    if (storyEnding_ == 4) {
        lines.push_back("红门后仍有脉动。你没再听——有些声音，听见了也改变不了什么。");
    } else if (storyEnding_ == 2) {
        lines.push_back("你知道自己还会回来。不是因为愿意，只是路还没走完。");
    } else {
        lines.push_back("矿镇的灯还亮着。那点光撑不了多久，你比谁都清楚。");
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
    showStoryPage(
        "终端 · 熄灯",
        {
            "工日 036。配给归零。等到这一天，你们倒是准时，救援可没有。",
            "风塔灯灭了。终端最后还在广播：请保持工牌登录。至少机器没忘记打卡。",
            "矿镇没等来救援，也没等来下一班。名单上的名字就这样空了出来。"
        },
        UI::Color::Gray,
        "  按回车结束 > ");
    gameOver_ = true;
}

bool Game::enterCore() {
    showStoryPage(
        "终幕 · 红门",
        {
            "红门在你面前打开。热浪扑出来，空气扭曲着往后退，像也不想进门。",
            "大厅中央悬着一台旧机器，像颗被铁链拴住的心脏。你一路追来的就是它；它倒未必知道你是谁。",
            "它每跳一下，墙上的裂缝就亮一下。官修的三灾？纸上写得倒是干净。"
        },
        UI::Color::BrightRed,
        "  按回车继续 > ");

    showStoryPage(
        "旧国王的留言",
        {
            "炉心深处传来苍老的声音。同一句话大概播放了几百年，只是一直没人听。",
            "‘如果你听见这段话，说明封存已经失效。’",
            "‘你可以熄灭它，稳定它，毁掉它，或者转身离开。’",
            "‘无论选哪个，都别说是同源替你选的。’",
            "录音停了一拍。另一个声音补充：‘签名是真的，权限不是你的。’连免责条款都留好了，真替后人着想。"
        },
        UI::Color::BrightYellow,
        "  按回车走到红门前 > ");

    while (true) {
        UI::clearScreen();

        Frame frame;
        frame.addBlank();
        frame.addCentered(UI::paint("终幕 · 你能带走什么", UI::Color::BrightYellow, true));
        frame.addBlank();
        frame.addWrapped("旧王留下的录音在等一个同源者。封存骑士挡着控制台，守着没人记得、也没人撤销的命令。", "  ");
        frame.addWrapped("工牌只有签名，没有权限。走到这里，你仍不能替任何人作主。旧王倒是把界限划得很清楚。", "  ");
        frame.addBlank();
        frame.addLine("[1] 封井：封死红门，继续瞒着矿工");
        frame.addLine("[2] 公开：把亡国、矿害和第四灾带回去");
        frame.addLine("[3] 带药/带矿：拆核心散热片，换药和粮");
        frame.addLine("[4] 独自离开：跟老鸦从风塔走");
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
            terminalState = "状态：封井 / 备注：未发现救援";
            color = UI::Color::BrightYellow;
            first = {
                "你把红门重新封死，用矿卫队的封条压住终端。封条贴得很平，像真能盖住门后的脉动。",
                "回到矿镇，你说下面只有塌方。没人追问，每个人都需要这句话是真的。",
                "队长看了你很久，最后没再问。沉默省事，也省得有人负责。"
            };
            second = {
                "配给继续减少。夜里的咳嗽没断，只是没人再提救援。话说少了，日子没变好。",
                "终端照旧报工日，仿佛什么都没发生。它只负责记录，不负责看见。",
                "红门后仍有脉动。没人再下去听，活着的人还有别的事要怕。"
            };
            break;

        case 2:
            title = "结局 · 公开";
            epilogueTitle = "尾声 · 公开";
            terminalState = "状态：公开 / 备注：矿区失控";
            color = UI::Color::BrightCyan;
            first = {
                "你把档案、死者名单和被删掉的第四灾铺满大灶桌。纸终于摆到了该摆的地方，人却未必想看。",
                "矿工们起初不信，随后彼此追问。真相没让日子好过，只让沉默变得更难维持。",
                "队长拔枪，又放下。风塔的铃第一次响了。没有人知道该不该相信。"
            };
            second = {
                "矿镇分成要走的人和要留下的人。真相摆在桌上，路还是得各自选。",
                "有人骂你，有人谢你。终端照旧报工日，忙着替每个人登记下一场麻烦。",
                "真相没让矿灯更亮。但这一次，至少不是官署替你们写好的那一份。"
            };
            break;

        case 3:
            title = "结局 · 带药/带矿";
            epilogueTitle = "尾声 · 带药/带矿";
            terminalState = "状态：取药 / 备注：灰肺" +
                            oreStageName(player_.getOreDisease());
            color = UI::Color::BrightRed;
            first = {
                "你拆下炉心外围的散热片。它烫得像刚出炉的铁，也像这里最后一件能卖的东西。",
                "老鸦用半份口粮和药换走它。买卖很公平，只要不去算你付掉了什么。",
                "矿镇的灯又亮了一阵。你的咳嗽更重了，账目总得有人来付。"
            };
            second = {
                "队长把药托上升降索。铃响了，另一头没有回音。",
                "药包上写着阿萤的名字，又被擦掉。也许地址不对，也许只是没人敢把它送出去。",
                "炉心缺了一块，仍在发热。矿镇的账本又添了一笔，没人知道算在谁名下。"
            };
            break;

        default:
            title = "结局 · 独自离开";
            epilogueTitle = "尾声 · 独自离开";
            terminalState = "状态：注销 / 备注：无";
            color = UI::Color::Gray;
            first = {
                "你跟着老鸦钻进风塔检修道。终于有条路，不需要工牌替你签字。",
                "队长在身后喊你的名字。风很快盖过声音，名字倒是比人更容易留下。",
                "你没带走真相，也没带走药。手里轻了，欠下的东西却未必少。"
            };
            second = {
                "矿镇的灯还亮着，只是越来越远。你没有回头，这次总算没人能命令你留下。",
                "终端把你的工牌标成“注销”。它终于肯承认你不在了，真不容易。",
                "风塔下少了一个人。矿镇照旧等下一班，等一个不会替他们作主的人。"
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
    } else {
        objective = "下一层：" + areaForStage(storyStage_).name;
    }
    frame.addLine("矿层线索 " + std::to_string(std::min(storyStage_, kStoryClueCount)) +
                  "/" + std::to_string(kStoryClueCount) + "    " + objective);
    frame.addLine(UI::paint(shopAvailable_ ? "今日：老鸦从风塔钻进来，带了货，也带了价。"
                                           : "今日：老鸦没来。配给站照开，配给照少。",
                            UI::Color::Gray));

    frame.addDivider();
    frame.addLine(UI::paint("工棚记事", UI::Color::Gray));
    std::vector<int> typedRows;
    if (message.empty()) {
        if (storyStage_ >= kStoryClueCount + 1) {
            frame.addLine(endingCampLine(storyEnding_));
        } else if (storyStage_ == kStoryClueCount) {
            frame.addLine("红门已经打开。里面那东西不急，它等了几百年，不差你这一会儿。");
        } else if (storyStage_ == kStoryClueCount - 1) {
            frame.addLine("封存骑士守在红门前。它等的是命令，不是你。");
        } else if (player_.getOreDisease() >= 60) {
            frame.addLine("陆医官说：只能缓解，不能治。说完他就把药收回了柜子里。");
        } else {
            frame.addLine("矿灯噼啪响了一声。井口就在不远处，像一张没合上的嘴。");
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
    frame.addWrapped("头灯只照亮一截湿冷的矿道。前面没有门，只有更深的黑暗。至少这里没人催你登记。", "  ");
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
            "脚下忽然一空。石板翻下去，锈刺从缝里猛地顶上来。矿道没忘记怎么伤人。",
            "你损失了 " + std::to_string(lost) + " 点 HP。",
            lost == 0 ? "你往旁边一扑，尖刺擦着衣服过去。今天总算有件事没和你作对。" : "伤口不深，可血腥味会把东西引过来。矿道总不缺看热闹的。"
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
            "头顶传来一声脆响。你刚抬头，支撑木就断了。反应不慢，只是木头更快。",
            "碎石把你推向下一层。你损失了 " + std::to_string(lost) + " 点 HP。",
            "尘土落下时，你已经摔在第 " + std::to_string(nextFloor) + " 层。省了爬楼梯，膝盖替你付了账。"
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
    frame.addWrapped("遗骸靠在纸库墙边，工装和灰尘粘在一起。看来他没能等到下一班。", "  ");
    frame.addWrapped("你认得这张脸，是同一班的工友。他手里攥着半张工牌，像怕有人连这点身份也拿走。", "  ");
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
        lines.push_back("尸体腰间的钱袋里还有 " + std::to_string(gold) + " 枚金币。死人不需要钱，你正好需要。");
    } else if (roll < 62) {
        std::unique_ptr<Item> item =
            std::make_unique<Potion>("红药水", 8, Potion::Effect::RestoreHp, 15);
        const std::string name = item->getName();
        if (player_.getInventory().canAdd()) {
            player_ + std::move(item);
            lines.push_back("你摸出一瓶还没冻住的" + name + "。他没能用上，你替他用了。");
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
            lines.push_back("你从他身下抽出一件" + name + "。他压得很紧，像还指望用得上。");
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
            "第五层 · 半张工牌",
            {
                "你翻开他胸前的工牌。背面刻着和你相同的班组编号。",
                "工牌断成两半，裂口刚好和你手里的这块拼上。连死人都替你把证据留好了。",
                "终端给他的最后记录是：‘工日 018，缺勤。’",
                "可你明明记得，他和你同一班下井。"
            },
            UI::Color::Gray,
            "  按回车继续 > ");
        setStoryFlag("corpse.story");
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
        UI::paint("隐藏房间 · 地下五层", UI::Color::BrightCyan),
        UI::paint("先祖遗骸", UI::Color::Gray),
        65);
    frame.addDivider();
    frame.addBlank();

    for (const std::string& line : Sprites::ancestor()) {
        frame.addCentered(UI::paint(line, UI::Color::Gray));
    }

    frame.addBlank();
    const int textStart = frame.rowCount();
    frame.addWrapped("塌陷矿道尽头封着一间休息室。门没锁，只是被石头堵死了。", "  ");
    frame.addWrapped("梁上垂着半截绳索。遗骸下的矿灯早灭了，没能照到出口。", "  ");
    frame.addWrapped("墙上刻着缺角炉形，和你梦里的一样。梦总算给了点有用的东西。", "  ");
    std::vector<int> typedRows;
    for (int index = textStart; index < frame.rowCount(); ++index) {
        typedRows.push_back(index);
    }
    frame.addBlank();
    frame.addDivider();
    frame.addLine(
        UI::paint("[1]", UI::Color::BrightYellow) + " 调查遗骸   " +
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
        "调查 · 绞索与遗骸",
        {
            "绳索早已干硬。遗骸的衣料和你身上的不一样，年代也不一样。",
            "矿灯、镐、半张工牌。名字被刮掉了，像是连死人也不准留下身份。",
            "墙上刻着古国文字和缺角炉形。你工牌背面，也有同一个记号。",
            "你不是第一个顺着这段签名走到这里的人。前一个就躺在这儿。"
        },
        UI::Color::Gray,
        "  按回车继续 > ");

    showStoryPage(
        "遗物 · 互相矛盾的说法",
        {
            "官方档案说，他煽动矿工、破坏开采，是个叛徒。档案写得很确定，死人没法反驳。",
            "老鸦说遗骸是替身，家族记号是后来刻上去的。生意人总有第二种说法。",
            "配给员猜他是更早的矿工。四骑士认得那记号，却不一定肯告诉你。",
            "几种说法都对不上。能确定的只有一件事：有人走过这条路，没能走出去。"
        },
        UI::Color::BrightYellow,
        "  按回车继续 > ");

    if (!hasRelic()) {
        if (!player_.getInventory().canAdd()) {
            showStoryPage(
                "获得 · 刻纹石板",
                {
                    "你在遗骸下摸到一块石板，可背包塞满了。死人的东西也得排队。",
                    "你记住位置。下次再来时，希望这里还剩点东西。"
                },
                UI::Color::BrightCyan,
                "  按回车继续 > ");
            return;
        }
        player_ + std::make_unique<Relic>("刻纹石板", 80);
        showStoryPage(
            "获得 · 刻纹石板",
            {
                "你从遗骸下摸出一块石板，上面刻满细密的古国文字。",
                "普通矿工大概不敢碰它。矿营配给员也许认得字——也许只是敢出价。"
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
    frame.addWrapped("矿道尽头多了扇门。门缝里没有光，也没有风，里面的东西大概被关了很久。", "  ");
    frame.addWrapped("门后可能是旧矿点、废弃工棚，或者更深的石阶。你总能找到继续往下的理由，哪怕只是没找到出口。", "  ");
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
                "门后是间废弃工棚。矿灯早灭，墙角还剩几根干柴。废墟倒比配给站大方。",
                "你点起灯，靠墙坐下。慢慢喘吧。没人催你，除非深处那东西也学会了报工。",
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
            "门后没有房间，只有一段向下的石阶。选得真好，朋友，连退路都省了。",
            "你一步步走下去。空气越来越热，脚步声越来越响。身后像有人跟着，也可能只是回声。",
            "石阶到了尽头。你在第 " + std::to_string(floor) + " 层。还想知道下面有什么？反正它不会主动告诉你。"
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
            lines.push_back(enemyName + "没给你留出躲开的空当。眼前一黑，至少这回不用听终端报工日。");
            lines.push_back("再睁眼，你又躺回工棚的铺位。看来连死都没能替你销掉工牌。");
    if (lostGold > 0) {
        lines.push_back("少了 " + std::to_string(lostGold) + " 枚金币。大概是混乱中掉的，或者有人替你保管了。 ");
    }
    if (!lostItems.empty()) {
        lines.push_back("不见了：" + joinNames(lostItems) + "。你没能找回来。 ");
    } else {
            lines.push_back("摸了摸背包，东西倒都还在。今天运气不错，别指望它记住你。 ");
    }
    showResult("战  败", lines, UI::Color::BrightRed);

    return "工棚的人把你拖了回来。缓过劲后，你还得决定要不要再下井。";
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
        frame.addCentered("你勉强撑住了。今天还没轮到你倒下。 ");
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
    frame.addCentered(UI::paint("工牌上的名字，是这里唯一承认的你。也是最容易被划掉的部分。", UI::Color::Gray));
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
    frame.addWrapped("距离下一次升级还差 " + std::to_string(remaining) +
                     " 点经验。升了级，矿还是同一座矿，只是你更能扛一点。");
    frame.render();

    UI::waitForEnter(UI::paint("  按回车返回 > ", UI::Color::BrightGreen));
}

void Game::showCampTalk() {
    std::string message = "矿卫队长把工牌放在桌上。‘你想问什么？’";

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
        frame.addCentered(UI::paint("矿卫队长", UI::Color::Yellow));
        frame.addBlank();

        std::vector<int> typedRows;
        int start = frame.rowCount();
        frame.addWrapped("霍队穿着矿卫队旧制服，工牌夹层里露出一角画纸。手里有钥匙的人，也藏着点不肯交出去的东西。", "  ");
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
        frame.addLine(
            UI::paint("[1]", disasterColor) + " " +
            UI::paint("问救援", disasterColor) + "   " +
            UI::paint("[2]", ruinsColor) + " " +
            UI::paint("问家书", ruinsColor) + "   " +
            UI::paint("[3]", knightsColor) + " " +
            UI::paint("问铁人廊", knightsColor) + "   " +
            UI::paint("[0]", UI::Color::BrightYellow) + " 离开");
        frame.renderTypewriter(typedRows);

        const int choice = UI::readChoice(
            UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 3);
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
                        message = "封井了。救援不会来了。大家都知道，只是不说。沉默至少不用签收。";
                    } else if (storyEnding_ == 2) {
                        message = "你把该说的都说了。现在没人知道明天该听谁的——总算没人替他们写好答案。";
                    } else if (storyEnding_ == 3) {
                        message = "灯还亮着，药快没了，你咳得比昨天更重。坏消息比药送得准时。";
                    } else {
                        message = "你走以后，队长还在风塔下等。等铃响，等家信，等一个没人保证会来的明天。";
                    }
                } else if (storyStage_ >= 6) {
                    message = "新国没了。矿工还在等救援。国家先死了，等的人还没收到通知——流程倒是熟悉。";
                } else if (storyStage_ >= 3) {
                    message = "终端说救援今天到。配给只剩几天。机器只管报数，不管你信不信。";
                } else {
                    message = "封井第 21 天。救援没来，终端把倒计时改成封存到期。换个名字，责任也就能继续往下推。";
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
                        message = "队长把最后一封信烧了。火灭之后，信里的地址也就不用再等回音了。";
                    } else if (storyEnding_ == 2) {
                        message = "队长去了风塔，没再回来。至少这次，没人能把失踪说成等待。";
                    } else if (storyEnding_ == 3) {
                        message = "阿萤的药送到了。队长没说是谁给的，也没说这点药够不够。";
                    } else {
                        message = "队长桌上还留着女儿的画。画上的风塔灯一直亮着，纸比现实可靠。";
                    }
                } else if (storyStage_ >= 6) {
                    message = "红门开了。能进去的人大概不是去领配给。出来以后，你还算不算原来那个人？";
                } else if (storyStage_ >= 3) {
                    message = "队长的办公室就在风塔下。他每天站在升降索旁，仿佛站久了，失踪的人就会回来。";
                } else {
                    message = "我女儿在地面。最后一封信只写：别回来。越短的话，越没地方躲。";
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
                        message = "铁人廊安静了。红门后没声音了。安静只说明它没在喊，不说明它不在。";
                    } else if (storyEnding_ == 2) {
                        message = "有人下去看红门，没回来。矿上照例记作缺勤，表格总有地方填。";
                    } else if (storyEnding_ == 3) {
                        message = "核心缺了一块，铁人廊的灯也灭了。少一块铁，少一层照明，倒是很公平。";
                    } else {
                        message = "封存骑士还在红门后面。它比活人守信用，命令没撤就不肯离岗。";
                    }
                } else if (storyStage_ >= 6) {
                    message = "铁人廊最后一尊还在走。甲胄上写着“封存”，像是它唯一没被删掉的记忆。";
                } else {
                    message = "矿工叫它们征服、战争、饥荒、死亡。说它们只是旧机器，你就能安心些吗？";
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
            frame.addLine("还没有见闻。矿镇不缺口号，缺的是肯听的人。去工棚聊聊，或者下井。");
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
                         ? "矿灯在头顶摇晃，像在替谁数你剩下的班。井口、工棚、大灶和风塔都开着门。"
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
    std::string message = "矿灯在头顶摇晃。你回到矿镇中庭，影子被照得比人还清楚。";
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
                    message = "已经到矿镇最左边了。再往左，只有墙和欠薪。";
                } else {
                    animateMove(location, location - 1);
                    --location;
                    message = "你沿着矿镇中庭向左走。鞋底碾过煤渣，像碾过谁没写完的工牌。";
                }
                break;
            case 2:
                if (location + 1 >= static_cast<int>(positions.size())) {
                    message = "已经到矿镇最右边了。再往右，是风塔，和一条不保证通的路。";
                } else {
                    animateMove(location, location + 1);
                    ++location;
                    message = "你沿着矿镇中庭向右走。矿灯一盏接一盏，没一盏是为你留的。";
                }
                break;
            case 3:
                if (location == 0) {
                    if (showCityGateDialogue()) {
                        running = false;
                    } else {
                        message = "你从井口登记处回到矿镇中庭。工牌机没抬头，它本来也没脸。";
                    }
                } else if (location == 1) {
                    showShop(true);
                    message = "你从矿营商店回到矿镇中庭。口袋轻了，手里多了点东西。";
                } else if (location == 2) {
                    showCampMenu();
                    message = "你从工棚回到矿镇中庭。矿灯还亮着，铺位还空着。";
                } else if (location == 3) {
                    showTavern();
                    message = "你从大灶回到矿镇中庭。粥味没散，饿也没散。";
                } else {
                    showTowerGate();
// 故當由國家規定土地法、土地使用法、土地徵收法及地價稅法。
                    message = "你从风塔回到矿镇中庭。铃没响，风照旧。";
                }
                break;
            case 4:
                showJournal();
                message = "你合上见闻记录。纸页记住了，矿镇未必记得。";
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
    setStoryFlag("event.ration");
    showStoryPage(
        "大灶 · 抢粮",
        {
                "配给只剩最后一袋。有人掀翻大灶的锅，最后一点体面也跟着粥洒了出来。",
                "矿卫举枪。老锤站在中间，身后是一群饿着的人。没人肯先眨眼。",
                "队长没下令开枪。他在等别人替他找台阶。你们都很会等，等到锅都空了。"
        },
        UI::Color::BrightRed,
        "  按回车继续 > ");

    while (true) {
        UI::clearScreen();
        Frame frame;
        frame.addBlank();
        frame.addCentered(UI::paint("大灶 · 你要站在哪一边", UI::Color::BrightYellow, true));
        frame.addBlank();
    frame.addWrapped("粥洒了一地。矿工、矿卫和老锤都看着你。你才来多久，就轮到你替他们收拾残局了。", "  ");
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
            setStoryFlag("riot.workers");
            player_.restoreAll();
            showStoryPage(
                "大灶 · 分粮",
                {
            "你扶起锅，先给病人和家属盛粥。饿着的人太多，顺序只能先从最撑不住的开始。",
                    "老锤看你一眼，没说话，只把矿卫的枪口按低。",
            "轮到你时，锅里只剩半碗。喝吧，配给的麻烦还在。HP 与 MP 已恢复。"
                },
                UI::Color::BrightYellow,
                "  按回车继续 > ");
            return;
        }
        if (choice == 2) {
            setStoryFlag("riot.captain");
            player_.gainGold(10);
            showStoryPage(
                "大灶 · 秩序",
                {
            "你站到队长身边，把挤在锅边的人一点点分开。有人推你，也有人骂你。",
            "骂声没停，枪没响。矿工退回工棚，粥也没了。这里的秩序向来很便宜。",
            "队长塞给你一小袋金币：‘今天算我欠你的。’欠账倒是矿镇最稳定的制度。"
                },
                UI::Color::BrightCyan,
                "  按回车继续 > ");
            return;
        }
        setStoryFlag("riot.neutral");
        showStoryPage(
            "大灶 · 中间",
            {
            "你站在老锤和队长中间，让两边把话说完。有人听，有人只等着轮到自己骂。",
            "粥分给还站着的人。矿卫收了枪，没收回那些眼神。",
            "没人谢你，也没人恨你。至少今天，你没让事情更糟。"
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
            "老鸦把一袋粮放到柜台上：‘上面没了。新国也没了。’他说得像在报粮价。",
            "王都中心被四骑士清洗过，掌权者死光，文件没人签收。亡国的手续倒是省了。",
            "‘你们还等救援？救援不会来了。’他没安慰你，看来今天的货里不包括安慰。",
            "他看了看你的工牌：‘不过，旧王都的门还认这个。’连死人留下的机器都比活人记得你。"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");
}

void Game::showTavern() {
    std::string message = "大灶管事舀起一勺稀粥。‘今天配给又少了，坐吧。’少到什么程度，他没说。";

    if (!hasStoryFlag("event.ration") && day_ >= 24 && storyStage_ >= 3) {
        showRationRiot();
        message = "大灶里还留着没扫干净的粥。没人提刚才发生了什么，锅底也一样。";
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
                message = "金币不够。管事把勺子一收：‘先下井挣一班。别在这儿装饿死鬼。’";
            } else {
                player_.restoreAll();
                message = "你喝了一碗热粥。HP 与 MP 已恢复，灰肺照旧——它可从不算折扣。";
            }
        } else if (choice == 2) {
            unlockJournal("tavern.ash");
            showStoryPage(
                "大灶 · 灰肺与四灾",
                {
                    "管事说灰肺不传染，可没人敢和病人共用勺子。病名解释不了恐惧。",
                    "矿医只能缓解，不能治。每一口尘都记着，没人知道什么时候结清。",
                    "官修三灾，矿工说四灾。第四灾是矿害，是上面的人留给下面的人。",
                    "他还说风塔的升降索三天没回信号了。队长还在等，塔可不会替他等。"
                },
                UI::Color::BrightYellow,
                "  按回车继续 > ");
            message = "管事压低声音，又舀起一勺稀粥：‘听完了？听完了就吃。别指望它管用。’";
        } else if (choice == 3) {
            showJournal();
            message = "你合上见闻记录。管事没问你在里面看到了什么。";
        }
    }
}

bool Game::showCityGateDialogue() {
    const std::vector<std::vector<std::string>> talks = {
        {
            "工牌机：>「临时工牌。记录里没有你的旧档案。」<",
            "「封井第 21 天。救援状态：未更新。」",
            "「要升井？外面也未必还剩什么安全的地方。」"
        },
        {
            "「风塔的锁链是新国矿卫队挂的，不是我们。」",
            "「你那张工牌，下井可以。升井能不能回来，不归它管。」",
            "「地下的东西最近醒得很勤。我们没找到让它们睡回去的办法。」"
        },
        {
            "「工牌登记只认签名，不认脸。人换了几批，机器还照旧认账。」",
            "「外面的人越来越少，回来的更少。记录里倒都写着已离岗。」",
            "「要升井就按 2。井口不会等你想清楚。」"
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

    // 纯 CG 之后单独播放说明页，CG 本身不再塞说明文字。
    showStoryPage(
        "风塔 · 升降索",
        {
            "风塔是矿场唯一还能通地面的竖井。能不能通到‘上面’，没人敢打包票。",
            "升降索停在半空。铃绳上积了一层灰，厚得像矿镇对救援的耐心。",
            "队长每天同一时间站在这里，等一声不会响的铃。守时在这地方像一种毛病。",
            "行商老鸦从检修道钻进来，带着粮、药、地面消息，还有账本。",
            "塔顶偶尔有金属反光。新国连旗都懒得挂了，大概是知道挂上也体面不到哪儿去。"
        },
        UI::Color::Gray,
        "  按回车返回中庭 > ");
}

void Game::showCampMenu() {
    std::string message;
    if (storyStage_ >= kStoryClueCount + 1) {
        message = endingCampLine(storyEnding_);
    } else if (storyStage_ == kStoryClueCount) {
        message = "红门已经打开。里面那东西不急，它等了几百年，不差你这一会儿。";
    } else {
        message = "你在工棚的矿灯旁坐下。铺位硬得像账本，至少它不催你上工。";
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

// 循是以進，必能使半殖民地的中國，變而為獨立的中國，以屹然於世界。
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
                message = "你在工棚里歇了一班。HP 与 MP 已恢复，灰肺照旧，工牌照记。";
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

    std::string message = full ? (owner ? "粮、药、工具，价格按工日涨。别问为什么，问就是规矩——虽然定规矩的人早死光了。"
                                        : "粮、药、盐，还有地面的消息。消息另算钱，假消息也一个价。")
                               : "就这些了。价格看我顺不顺眼，你的脸色不值钱。";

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
// 此種妥協，實間接與帝國主義相調和，遂為革命第一次失敗之根源。
                showInventoryScreen();
                message = full ? "还要买点什么？金币留着也带不进土里。"
                               : "还要换点什么？你身上能换的也不多了。";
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
        return "慢慢挑。挑完了照样得付钱。";
    }

    Item& item = shop[index - 1];
    if (player_.getInventory().full()) {
        return "背包塞满了。先扔点什么——像矿镇扔人那样，别太舍不得。";
    }

    const int price = priceForDay(item.getPrice(), day_, discount);
    if (!player_.getWallet().canAfford(price)) {
        return "金币不够。先下井挣一班，记得别把命也一起搭进去。";
    }

    const std::string name = item.getName();
    std::unique_ptr<Item> copy = item.clone();

    player_.getWallet() -= price;
    player_ + std::move(copy);

    return "成交。" + name + " 归你了，金币可不归你。";
}

std::string Game::sellToShop(bool owner) {
    Inventory& inventory = player_.getInventory();
    if (inventory.empty()) {
        return "背包空得像这个月的配给，没什么可卖的。";
    }

    renderInventory("出售物品", "选择要出售的物品。", true);
    const int index = UI::readChoice("  物品编号（0 取消） > ", 0, inventory.size());
    if (index == 0 || index == -1) {
        return "不卖就算了。留着你的宝贝一起落灰吧。";
    }

    Item* item = inventory.getItem(index - 1);
    if (item == nullptr) {
        return "这件东西不在了。你刚才是不是已经把它卖了？";
    }

    if (item->getKind() == ItemKind::Relic) {
        if (!owner) {
            return "这个我不收。拿去矿营配给站，配给员识几个旧字——识得不多，够压你的价。";
        }
        return "石板不按废料收。点 [4] 旧刻纹，让配给员亲自验验货。";
    }

    const std::string name = item->getName();
    const int price = item->getSellPrice();

    inventory.takeItem(index - 1);
    player_.getWallet() += price;

    return "这件" + name + "，我出 " + std::to_string(price) + " 金币。嫌少？下井再找个肯出价的死人。";
}

std::string Game::tradeRelicWithOwner() {
    if (hasStoryFlag("relic.interpreted")) {
        return "配给员早把石板锁进柜台底下的木匣了。死人的东西，他收得比谁都快。";
    }
    if (!hasRelic()) {
        return "配给员瞥了眼你的背包：‘旧刻纹呢？没有别耽误我做账。’";
    }

    std::string relicName;
    if (!takeRelic(relicName)) {
        return "配给员皱起眉：‘这石板不对劲。你想拿假货糊弄谁？’";
    }

    player_.gainGold(40);
    setStoryFlag("relic.interpreted");
    setStoryFlag("shop.discount");
    unlockJournal("relic.slate");

    showStoryPage(
        "矿营商店 · 旧刻纹",
        {
            "配给员放下账本，把石板翻过来，像翻一笔旧账。",
            "‘古国字。第五层，一条旧矿道。’他顿了顿，‘也是条死路。’",
            "‘还有一间钉死的休息室。有人在那儿藏东西，也有人死在那儿。’",
            "他抬眼看你：‘我下井前读过几年旧字。知识没让我发财，只让我认得什么值钱。’",
            "配给员给了你 40 金币。以后在这儿买东西九折——他没说是照顾，只说算价方便。"
        },
        UI::Color::BrightCyan,
        "  按回车继续 > ");

    return "配给员收下" + relicName + "，给了你 40 金币。以后在这儿买东西九折。别谢，谢了他也不会少算你。";
}

void Game::showInventoryScreen() {
    std::string message = "挑一样用上。反正大多数东西只能让你晚点倒下。";

    while (true) {
        renderInventory("背包", message, false);

        const int choice = UI::readChoice(UI::paint("  选择 > ", UI::Color::BrightGreen), 0, 4);
        if (choice == 0 || choice == -1) {
            return;
        }

        switch (choice) {
            case 1: {
                if (player_.getInventory().empty()) {
                    message = "背包空得像你的胃。";
                    break;
                }

                const int itemIndex = UI::readChoice(
                    "  物品编号（0 取消） > ", 0, player_.getInventory().size());
                if (itemIndex == 0 || itemIndex == -1) {
                    message = "挑一样用上。多数东西只能让你晚点倒下。";
                    break;
                }

                Item* item = player_.getInventory().getItem(itemIndex - 1);
                if (item == nullptr) {
                    message = "东西不在了。矿道吃起东西来，比配给站还快。";
                    break;
                }

                if (item->getKind() == ItemKind::Consumable) {
                    std::string useMessage;
                    player_.getInventory().useItem(itemIndex - 1, player_, useMessage);
                    message = useMessage;
                } else if (item->getKind() == ItemKind::Material) {
                    message = "材料不能直接使用。卖给配给站或老鸦，他们不问来路。";
                } else if (item->getKind() == ItemKind::Relic) {
                    message = "这是旧刻纹石板，不能当干粮。拿去矿营商店给配给员看看。";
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
        frame.addLine("背包空得像个好兆头，可惜不是。");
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
        lines.push_back("宝箱底下压着一块刻满古国文字的刻纹石板。死人的随葬品，比活人的配给大方。");
        return;
    }

    if (roll < 45) {
        const int gold = Random::integer(15, 40);
        player_.gainGold(gold);
        lines.push_back("宝箱里有 " + std::to_string(gold) + " 枚金币。大概是某个没回来的人攒下的。");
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
        lines.push_back("宝箱里有：" + name + "。能用就行，别问原来是谁的。");
    } else {
        const int gold = item->getSellPrice();
        player_.gainGold(gold);
        lines.push_back("背包塞满了。你把" + name + "折成 " +
                        std::to_string(gold) + " 枚金币，价钱当然由对方说了算。");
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
    frame.addWrapped("房间中央摆着一只旧木箱。锁扣亮得反常，像刚被谁擦过——这地方可没人有闲心擦箱子。", "  ");
    frame.addWrapped("箱盖轻轻动了一下。也许是风。也许风没这么饿。", "  ");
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
        return "你没开箱，退回矿道。谨慎有时候叫胆小，有时候叫还没饿够。";
    }

    if (!Random::chance(0.3)) {
        std::vector<std::string> lines;
        lines.push_back("锁扣弹开。箱子里没有机关，只有点上一任主人的遗物。");
        grantChestLoot(lines);
        showResult("宝  箱", lines, UI::Color::BrightYellow);
        return "你从奖励房间带走了点东西。屋子没留你。";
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

        lines.push_back("它肚子里还塞着上一批冒险者的东西。看来它不挑食。");
        grantChestLoot(lines);

        if (levelsGained > 0) {
            lines.push_back("升级！你现在是 Lv." + std::to_string(player_.getLevel()) + "。");
        }
        showResult("宝箱怪 · 胜利", lines, UI::Color::BrightYellow);
        return "你从宝箱怪残骸里捡回点东西。它到死都没学会挑食。";
    }

    if (result == BattleResult::Defeat) {
        defeated = true;
        return handleDefeat(mimic->getName());
    }

    showResult("逃  离", {"你退出奖励房间。箱子没追出来，算它今天心情好。"}, UI::Color::Gray);
    return "你退出奖励房间。箱子没追出来，算它今天心情好。";
}

void Game::showReturnCutscene() const {
    UI::clearScreen();

    Frame frame;
    frame.addBlank();
    frame.addCentered(UI::paint("你沿着原路往工棚走。至少这条路认得你，虽然它也不在乎。", UI::Color::BrightCyan));
    frame.addBlank();

    for (const std::string& line : PlayerSprite::lines(player_)) {
        frame.addCentered(line);
    }
    frame.addCentered(UI::paint(player_.getName(), UI::Color::BrightCyan));

    frame.addBlank();
    frame.addCentered("矿灯的光从工棚那头漏出来，像在提醒你：班还没下完。");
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
    if (storyStage_ >= kStoryClueCount + 1) {
        showCoreSealedScene();
        return "你回到工棚。红门没再打开，它大概也懒得见你。";
    }

    if (storyStage_ == kStoryClueCount) {
        if (enterCore()) {
            return "红门在身后合拢。你回到工棚，带着一身热灰和一份没人签收的账。";
        }
        return "你暂时离开核心。炉心还在下面跳，它有的是时间，你没有。";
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
        lines.push_back("你击败了" + monster.getName() + "。它倒下的样子，比工牌上的‘离岗’诚实。");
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
            lines.push_back("升级！你现在是 Lv." + std::to_string(player_.getLevel()) +
                            "。矿还是同一座矿，你只是更能扛一点。");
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

        // 第五层（纸库）固定触发失踪工友的尸体，承载半张工牌的身份揭示。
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
            return "你沿着矿道退回工棚。没带回答案，至少带回一条命。";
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
                return "你退回矿道，决定先回工棚。逃跑不体面，死在这儿更不体面。";
            }

            case PendingEvent::Boss: {
                showStoryPage(
                    "核心门前",
                    {
                        "通道在尽头收窄。一扇没有把手的门嵌进岩壁，像是从里面就没打算让人出来。",
                        "锁链已经松开，门后传来沉重而缓慢的呼吸声。它不像在等你，更像在等下班。",
                        "封存骑士从黑暗里驶出。几百年过去，它仍守着旧王朝最后一道命令——王朝没了，命令还在。"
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
                            "封存骑士的甲胄从胸口裂开。里面没有身体，只有一枚停转的齿轮。它守着命令，直到自己也停下。",
                            "它最后重复了一次旧命令：‘封存……完成。’",
                            "挡在门前的锁链松开一道。门上的识别装置随即亮起，认出你，也没有问你愿不愿意。"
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
                return "你退回矿道。封存骑士仍守在红门前，它不急，它有的是年头。";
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
                    "你继续往前走。火把只照亮脚下几步，够你看清下一次踩空。",
                    "通道里只有水滴声。你听了一会儿，才确定那不是脚步。",
                    "墙上有一道旧裂缝，形状像被遗忘的文字，也像一道没愈合的伤口。",
                    "你停下来辨认方向。回声从更深处传回来，那里从来不缺空间。"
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
    frame.addCentered("你离开了七号矿场。工牌上的名字还在，矿场已经不需要它了。");
    frame.addCentered("矿灯在身后熄灭，旧王都的回声渐渐远去。它没挽留你，也不会忘记你。");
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
