/**
 * @file test_main.cpp
 * @brief 单元测试主入口
 * @author Football League Manager
 * @date 2026
 * 
 * 简单的单元测试框架，用于测试系统核心功能。
 * 无需外部测试库依赖。
 */

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <sstream>

// 包含被测试的头文件
#include "../include/Team.h"
#include "../include/Match.h"
#include "../include/TeamManager.h"
#include "../include/MatchManager.h"
#include "../include/LeagueTable.h"
#include "../include/Config.h"

// ==================== 简单测试框架 ====================

/**
 * @brief 测试结果统计
 */
struct TestStats {
    int passed = 0;
    int failed = 0;
    std::vector<std::string> failedTests;
};

static TestStats g_stats;

/**
 * @brief 断言宏 - 检查条件是否为真
 */
#define ASSERT_TRUE(condition, message) \
    if (!(condition)) { \
        std::cerr << "    ✗ 断言失败: " << message << std::endl; \
        std::cerr << "      位置: " << __FILE__ << ":" << __LINE__ << std::endl; \
        return false; \
    }

/**
 * @brief 断言宏 - 检查两个值是否相等
 */
#define ASSERT_EQ(expected, actual, message) \
    if ((expected) != (actual)) { \
        std::cerr << "    ✗ 断言失败: " << message << std::endl; \
        std::cerr << "      期望值: " << (expected) << std::endl; \
        std::cerr << "      实际值: " << (actual) << std::endl; \
        std::cerr << "      位置: " << __FILE__ << ":" << __LINE__ << std::endl; \
        return false; \
    }

/**
 * @brief 运行单个测试
 */
void runTest(const std::string& name, std::function<bool()> testFunc) {
    std::cout << "  测试: " << name << std::endl;
    try {
        if (testFunc()) {
            std::cout << "    ✓ 通过" << std::endl;
            g_stats.passed++;
        } else {
            g_stats.failed++;
            g_stats.failedTests.push_back(name);
        }
    } catch (const std::exception& e) {
        std::cerr << "    ✗ 异常: " << e.what() << std::endl;
        g_stats.failed++;
        g_stats.failedTests.push_back(name);
    }
}

// ==================== Player 类测试 ====================

/**
 * @brief 测试Player构造函数
 */
bool test_Player_Constructor() {
    Player p1;
    ASSERT_EQ("", p1.getName(), "默认构造函数应该设置空名称");
    ASSERT_EQ(0, p1.getNumber(), "默认构造函数应该设置号码为0");
    
    Player p2("张三", 10, "中场");
    ASSERT_EQ("张三", p2.getName(), "带参构造函数应该正确设置名称");
    ASSERT_EQ(10, p2.getNumber(), "带参构造函数应该正确设置号码");
    ASSERT_EQ("中场", p2.getPosition(), "带参构造函数应该正确设置位置");
    
    return true;
}

/**
 * @brief 测试Player的Setter方法
 */
bool test_Player_Setters() {
    Player p;
    p.setName("李四");
    p.setNumber(7);
    p.setPosition("前锋");
    
    ASSERT_EQ("李四", p.getName(), "setName应该正确设置名称");
    ASSERT_EQ(7, p.getNumber(), "setNumber应该正确设置号码");
    ASSERT_EQ("前锋", p.getPosition(), "setPosition应该正确设置位置");
    
    return true;
}

// ==================== Team 类测试 ====================

/**
 * @brief 测试Team构造函数
 */
bool test_Team_Constructor() {
    Team t1;
    ASSERT_EQ("", t1.getId(), "默认构造函数应该设置空ID");
    ASSERT_EQ("", t1.getName(), "默认构造函数应该设置空名称");
    
    Team t2("T001", "北京国安");
    ASSERT_EQ("T001", t2.getId(), "带参构造函数应该正确设置ID");
    ASSERT_EQ("北京国安", t2.getName(), "带参构造函数应该正确设置名称");
    
    Team t3("T002", "上海申花", "教练A", "/logo.png");
    ASSERT_EQ("教练A", t3.getCoach(), "完整构造函数应该正确设置教练");
    ASSERT_EQ("/logo.png", t3.getLogoPath(), "完整构造函数应该正确设置logo路径");
    
    return true;
}

/**
 * @brief 测试Team球员管理
 */
bool test_Team_PlayerManagement() {
    Team team("T001", "测试球队");
    
    // 初始应该没有球员
    ASSERT_EQ(0, team.getPlayers().size(), "初始球员数应该为0");
    
    // 添加球员
    Player p1("张三", 10, "中场");
    Player p2("李四", 7, "前锋");
    team.addPlayer(p1);
    team.addPlayer(p2);
    
    ASSERT_EQ(2, team.getPlayers().size(), "添加后应该有2名球员");
    
    // 查找球员
    Player* found = team.findPlayer("张三");
    ASSERT_TRUE(found != nullptr, "应该能找到张三");
    ASSERT_EQ(10, found->getNumber(), "找到的球员号码应该正确");
    
    // 删除球员
    team.removePlayer("张三");
    ASSERT_EQ(1, team.getPlayers().size(), "删除后应该有1名球员");
    
    Player* notFound = team.findPlayer("张三");
    ASSERT_TRUE(notFound == nullptr, "删除后不应该找到张三");
    
    // 清空球员
    team.clearPlayers();
    ASSERT_EQ(0, team.getPlayers().size(), "清空后应该有0名球员");
    
    return true;
}

// ==================== Match 类测试 ====================

/**
 * @brief 测试Match构造函数
 */
bool test_Match_Constructor() {
    Match m1;
    ASSERT_EQ("", m1.getId(), "默认构造函数应该设置空ID");
    
    Match m2("M001", "T001", "T002", "2025-03-15");
    ASSERT_EQ("M001", m2.getId(), "带参构造函数应该正确设置ID");
    ASSERT_EQ("T001", m2.getHomeTeamId(), "应该正确设置主队ID");
    ASSERT_EQ("T002", m2.getAwayTeamId(), "应该正确设置客队ID");
    ASSERT_EQ("2025-03-15", m2.getDate(), "应该正确设置日期");
    
    return true;
}

/**
 * @brief 测试Match比分录入
 */
bool test_Match_SetResult() {
    Match m("M001", "T001", "T002", "2025-03-15");
    
    // 初始状态
    ASSERT_TRUE(!m.isCompleted(), "初始状态不应该是已完成");
    
    // 录入比分
    m.setResult(2, 1);
    
    ASSERT_TRUE(m.isCompleted(), "录入比分后应该是已完成状态");
    ASSERT_EQ(2, m.getHomeScore(), "主队比分应该是2");
    ASSERT_EQ(1, m.getAwayScore(), "客队比分应该是1");
    
    return true;
}

/**
 * @brief 测试Match比赛结果判断
 */
bool test_Match_ResultJudgement() {
    Match homeWin("M001", "T001", "T002", "2025-03-15");
    homeWin.setResult(2, 1);
    ASSERT_TRUE(homeWin.isHomeWin(), "2:1应该是主队胜");
    ASSERT_TRUE(!homeWin.isAwayWin(), "2:1不应该是客队胜");
    ASSERT_TRUE(!homeWin.isDraw(), "2:1不应该是平局");
    
    Match awayWin("M002", "T001", "T002", "2025-03-16");
    awayWin.setResult(0, 3);
    ASSERT_TRUE(!awayWin.isHomeWin(), "0:3不应该是主队胜");
    ASSERT_TRUE(awayWin.isAwayWin(), "0:3应该是客队胜");
    
    Match draw("M003", "T001", "T002", "2025-03-17");
    draw.setResult(1, 1);
    ASSERT_TRUE(!draw.isHomeWin(), "1:1不应该是主队胜");
    ASSERT_TRUE(!draw.isAwayWin(), "1:1不应该是客队胜");
    ASSERT_TRUE(draw.isDraw(), "1:1应该是平局");
    
    return true;
}

/**
 * @brief 测试Match积分计算
 */
bool test_Match_Points() {
    Match homeWin("M001", "T001", "T002", "2025-03-15");
    homeWin.setResult(2, 1);
    ASSERT_EQ(Config::POINTS_WIN, homeWin.getHomePoints(), "胜方应得3分");
    ASSERT_EQ(Config::POINTS_LOSS, homeWin.getAwayPoints(), "负方应得0分");
    
    Match draw("M002", "T001", "T002", "2025-03-16");
    draw.setResult(1, 1);
    ASSERT_EQ(Config::POINTS_DRAW, draw.getHomePoints(), "平局双方各得1分");
    ASSERT_EQ(Config::POINTS_DRAW, draw.getAwayPoints(), "平局双方各得1分");
    
    return true;
}

/**
 * @brief 测试Match净胜球计算
 */
bool test_Match_GoalDifference() {
    Match m("M001", "T001", "T002", "2025-03-15");
    m.setResult(3, 1);
    
    ASSERT_EQ(2, m.getHomeGoalDiff(), "主队净胜球应该是+2");
    ASSERT_EQ(-2, m.getAwayGoalDiff(), "客队净胜球应该是-2");
    
    return true;
}

// ==================== TeamManager 类测试 ====================

/**
 * @brief 测试TeamManager球队管理
 */
bool test_TeamManager_CRUD() {
    TeamManager mgr;
    
    // 初始应该没有球队
    ASSERT_EQ(0, mgr.getTeamCount(), "初始球队数应该为0");
    
    // 添加球队
    Team t1("T001", "北京国安");
    Team t2("T002", "上海申花");
    
    ASSERT_TRUE(mgr.addTeam(t1), "添加第一个球队应该成功");
    ASSERT_TRUE(mgr.addTeam(t2), "添加第二个球队应该成功");
    ASSERT_EQ(2, mgr.getTeamCount(), "应该有2支球队");
    
    // 重复添加应该失败
    ASSERT_TRUE(!mgr.addTeam(t1), "重复添加应该失败");
    
    // 查找球队
    Team* found = mgr.findTeamById("T001");
    ASSERT_TRUE(found != nullptr, "应该能找到T001");
    ASSERT_EQ("北京国安", found->getName(), "找到的球队名称应该正确");
    
    found = mgr.findTeamByName("上海申花");
    ASSERT_TRUE(found != nullptr, "应该能按名称找到球队");
    ASSERT_EQ("T002", found->getId(), "找到的球队ID应该正确");
    
    // 更新球队
    Team updated("T001", "北京国安FC");
    updated.setCoach("新教练");
    ASSERT_TRUE(mgr.updateTeam(updated), "更新应该成功");
    
    found = mgr.findTeamById("T001");
    ASSERT_EQ("北京国安FC", found->getName(), "名称应该已更新");
    
    // 删除球队
    ASSERT_TRUE(mgr.removeTeam("T001"), "删除应该成功");
    ASSERT_EQ(1, mgr.getTeamCount(), "删除后应该有1支球队");
    ASSERT_TRUE(mgr.findTeamById("T001") == nullptr, "删除后不应该找到");
    
    return true;
}

/**
 * @brief 测试TeamManager ID生成
 */
bool test_TeamManager_IdGeneration() {
    TeamManager mgr;
    
    std::string id1 = mgr.generateNewId();
    ASSERT_EQ("T001", id1, "第一个ID应该是T001");
    
    Team t1(id1, "球队1");
    mgr.addTeam(t1);
    
    std::string id2 = mgr.generateNewId();
    ASSERT_EQ("T002", id2, "第二个ID应该是T002");
    
    return true;
}

// ==================== MatchManager 类测试 ====================

/**
 * @brief 测试MatchManager比赛管理
 */
bool test_MatchManager_CRUD() {
    MatchManager mgr;
    
    ASSERT_EQ(0, mgr.getMatchCount(), "初始比赛数应该为0");
    
    Match m1("M001", "T001", "T002", "2025-03-15");
    Match m2("M002", "T001", "T003", "2025-03-22");
    
    ASSERT_TRUE(mgr.addMatch(m1), "添加第一场比赛应该成功");
    ASSERT_TRUE(mgr.addMatch(m2), "添加第二场比赛应该成功");
    ASSERT_EQ(2, mgr.getMatchCount(), "应该有2场比赛");
    
    // 查找比赛
    Match* found = mgr.findMatchById("M001");
    ASSERT_TRUE(found != nullptr, "应该能找到M001");
    
    // 删除比赛
    ASSERT_TRUE(mgr.removeMatch("M001"), "删除应该成功");
    ASSERT_EQ(1, mgr.getMatchCount(), "删除后应该有1场比赛");
    
    return true;
}

/**
 * @brief 测试MatchManager按球队查询
 */
bool test_MatchManager_FindByTeam() {
    MatchManager mgr;
    
    Match m1("M001", "T001", "T002", "2025-03-15");
    Match m2("M002", "T001", "T003", "2025-03-22");
    Match m3("M003", "T002", "T003", "2025-03-29");
    
    mgr.addMatch(m1);
    mgr.addMatch(m2);
    mgr.addMatch(m3);
    
    auto t1Matches = mgr.findMatchesByTeam("T001");
    ASSERT_EQ(2, t1Matches.size(), "T001应该有2场比赛");
    
    auto t2Matches = mgr.findMatchesByTeam("T002");
    ASSERT_EQ(2, t2Matches.size(), "T002应该有2场比赛");
    
    return true;
}

// ==================== LeagueTable 类测试 ====================

/**
 * @brief 测试LeagueTable积分计算
 */
bool test_LeagueTable_Calculate() {
    TeamManager teamMgr;
    MatchManager matchMgr;
    
    // 添加球队
    teamMgr.addTeam(Team("T001", "球队A"));
    teamMgr.addTeam(Team("T002", "球队B"));
    teamMgr.addTeam(Team("T003", "球队C"));
    
    // 添加已完成的比赛
    Match m1("M001", "T001", "T002", "2025-03-15");
    m1.setResult(2, 0);  // A胜B，A得3分
    matchMgr.addMatch(m1);
    
    Match m2("M002", "T001", "T003", "2025-03-22");
    m2.setResult(1, 1);  // A平C，各得1分
    matchMgr.addMatch(m2);
    
    Match m3("M003", "T002", "T003", "2025-03-29");
    m3.setResult(0, 3);  // C胜B，C得3分
    matchMgr.addMatch(m3);
    
    // 计算积分榜
    LeagueTable table;
    table.calculate(teamMgr, matchMgr);
    
    const auto& standings = table.getStandings();
    ASSERT_EQ(3, standings.size(), "积分榜应该有3支球队");
    
    // 验证排名
    // A: 1胜1平 = 4分
    // C: 1胜1平 = 4分
    // B: 2负 = 0分
    
    // A和C积分相同，A净胜球+2，C净胜球+3，C应该排第一
    const TeamStanding* teamC = table.getTeamStanding("T003");
    ASSERT_TRUE(teamC != nullptr, "应该能找到球队C");
    ASSERT_EQ(4, teamC->points, "球队C应该有4分");
    ASSERT_EQ(3, teamC->goalDifference, "球队C净胜球应该是+3");
    ASSERT_EQ(1, teamC->rank, "球队C应该排第一");
    
    const TeamStanding* teamA = table.getTeamStanding("T001");
    ASSERT_EQ(4, teamA->points, "球队A应该有4分");
    ASSERT_EQ(2, teamA->rank, "球队A应该排第二");
    
    const TeamStanding* teamB = table.getTeamStanding("T002");
    ASSERT_EQ(0, teamB->points, "球队B应该有0分");
    ASSERT_EQ(3, teamB->rank, "球队B应该排第三");
    
    return true;
}

/**
 * @brief 测试LeagueTable并列排名
 */
bool test_LeagueTable_TiedRanking() {
    TeamManager teamMgr;
    MatchManager matchMgr;
    
    // 添加球队
    teamMgr.addTeam(Team("T001", "球队A"));
    teamMgr.addTeam(Team("T002", "球队B"));
    
    // 两场比赛：A胜B一场，B胜A一场，积分和净胜球都相同
    Match m1("M001", "T001", "T002", "2025-03-15");
    m1.setResult(2, 1);  // A胜，A得3分，净胜+1
    matchMgr.addMatch(m1);
    
    Match m2("M002", "T002", "T001", "2025-03-22");
    m2.setResult(2, 1);  // B胜，B得3分，净胜+1
    matchMgr.addMatch(m2);
    
    // 计算积分榜
    LeagueTable table;
    table.calculate(teamMgr, matchMgr);
    
    const auto& standings = table.getStandings();
    
    // 两队应该并列第一
    const TeamStanding* teamA = table.getTeamStanding("T001");
    const TeamStanding* teamB = table.getTeamStanding("T002");
    
    ASSERT_EQ(3, teamA->points, "球队A应该有3分");
    ASSERT_EQ(3, teamB->points, "球队B应该有3分");
    ASSERT_EQ(0, teamA->goalDifference, "球队A净胜球应该是0");
    ASSERT_EQ(0, teamB->goalDifference, "球队B净胜球应该是0");
    
    // 积分和净胜球都相同，应该并列
    ASSERT_TRUE(teamA->isTiedWith(*teamB), "两队应该并列");
    ASSERT_EQ(teamA->rank, teamB->rank, "两队排名应该相同");
    
    return true;
}

// ==================== Config 测试 ====================

/**
 * @brief 测试Config配置常量
 */
bool test_Config_Constants() {
    ASSERT_EQ(3, Config::POINTS_WIN, "胜利应该得3分");
    ASSERT_EQ(1, Config::POINTS_DRAW, "平局应该得1分");
    ASSERT_EQ(0, Config::POINTS_LOSS, "失败应该得0分");
    ASSERT_EQ(5, Config::RECENT_FORM_COUNT, "最近战绩应该显示5场");
    ASSERT_EQ(8080, Config::DEFAULT_PORT, "默认端口应该是8080");
    
    return true;
}

/**
 * @brief 测试Config路径函数
 */
bool test_Config_Paths() {
    std::string teamsPath = Config::getTeamsPath();
    ASSERT_TRUE(teamsPath.find("teams.csv") != std::string::npos, "球队路径应该包含teams.csv");
    
    std::string matchesPath = Config::getMatchesPath();
    ASSERT_TRUE(matchesPath.find("matches.csv") != std::string::npos, "比赛路径应该包含matches.csv");
    
    std::string playersPath = Config::getPlayersPath();
    ASSERT_TRUE(playersPath.find("players.csv") != std::string::npos, "球员路径应该包含players.csv");
    
    return true;
}

// ==================== 主函数 ====================

/**
 * @brief 测试主入口
 */
int main() {
    std::cout << "\n╔══════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║        足球联赛积分管理系统 - 单元测试                    ║" << std::endl;
    std::cout << "╚══════════════════════════════════════════════════════════╝\n" << std::endl;
    
    // Player 测试
    std::cout << "【Player 类测试】" << std::endl;
    runTest("Player构造函数", test_Player_Constructor);
    runTest("Player Setter方法", test_Player_Setters);
    std::cout << std::endl;
    
    // Team 测试
    std::cout << "【Team 类测试】" << std::endl;
    runTest("Team构造函数", test_Team_Constructor);
    runTest("Team球员管理", test_Team_PlayerManagement);
    std::cout << std::endl;
    
    // Match 测试
    std::cout << "【Match 类测试】" << std::endl;
    runTest("Match构造函数", test_Match_Constructor);
    runTest("Match比分录入", test_Match_SetResult);
    runTest("Match结果判断", test_Match_ResultJudgement);
    runTest("Match积分计算", test_Match_Points);
    runTest("Match净胜球计算", test_Match_GoalDifference);
    std::cout << std::endl;
    
    // TeamManager 测试
    std::cout << "【TeamManager 类测试】" << std::endl;
    runTest("TeamManager CRUD操作", test_TeamManager_CRUD);
    runTest("TeamManager ID生成", test_TeamManager_IdGeneration);
    std::cout << std::endl;
    
    // MatchManager 测试
    std::cout << "【MatchManager 类测试】" << std::endl;
    runTest("MatchManager CRUD操作", test_MatchManager_CRUD);
    runTest("MatchManager按球队查询", test_MatchManager_FindByTeam);
    std::cout << std::endl;
    
    // LeagueTable 测试
    std::cout << "【LeagueTable 类测试】" << std::endl;
    runTest("LeagueTable积分计算", test_LeagueTable_Calculate);
    runTest("LeagueTable并列排名", test_LeagueTable_TiedRanking);
    std::cout << std::endl;
    
    // Config 测试
    std::cout << "【Config 配置测试】" << std::endl;
    runTest("Config配置常量", test_Config_Constants);
    runTest("Config路径函数", test_Config_Paths);
    std::cout << std::endl;
    
    // 输出测试结果
    std::cout << "══════════════════════════════════════════════════════════" << std::endl;
    std::cout << "测试结果: ";
    if (g_stats.failed == 0) {
        std::cout << "✓ 全部通过！";
    } else {
        std::cout << "✗ 有失败！";
    }
    std::cout << " (通过: " << g_stats.passed << ", 失败: " << g_stats.failed << ")" << std::endl;
    
    if (!g_stats.failedTests.empty()) {
        std::cout << "\n失败的测试:" << std::endl;
        for (const auto& name : g_stats.failedTests) {
            std::cout << "  - " << name << std::endl;
        }
    }
    std::cout << "══════════════════════════════════════════════════════════\n" << std::endl;
    
    return g_stats.failed == 0 ? 0 : 1;
}
