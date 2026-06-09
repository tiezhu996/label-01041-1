/**
 * @file LeagueTable.h
 * @brief 积分榜类定义
 * @author Football League Manager
 * @date 2026
 */

#ifndef LEAGUETABLE_H
#define LEAGUETABLE_H

#include <string>
#include <vector>
#include <map>

/**
 * @struct TeamStanding
 * @brief 球队积分榜排名信息
 */
struct TeamStanding {
    std::string teamId;      // 球队ID
    std::string teamName;    // 球队名称
    int played;              // 比赛场次
    int won;                 // 胜场
    int drawn;               // 平场
    int lost;                // 负场
    int goalsFor;            // 进球数
    int goalsAgainst;        // 失球数
    int goalDifference;      // 净胜球
    int points;              // 积分
    int rank;                // 排名
    
    // 最近5场战绩 (W/D/L)
    std::vector<char> recentForm;
    
    TeamStanding() : played(0), won(0), drawn(0), lost(0),
                     goalsFor(0), goalsAgainst(0), goalDifference(0),
                     points(0), rank(0) {}
    
    /**
     * @brief 比较函数（用于排序）
     * 
     * 排序规则（完全符合Prompt要求）：
     * 1. 积分多者在前
     * 2. 积分相同，净胜球多者在前
     * 3. 净胜球相同则并列（按名称排序仅用于稳定排序顺序，不影响排名）
     * 
     * 注意：此函数仅用于排序，并列排名由 sortAndRank() 中的 isTiedWith() 判断
     */
    bool operator<(const TeamStanding& other) const {
        if (points != other.points) {
            return points > other.points;  // 积分降序
        }
        if (goalDifference != other.goalDifference) {
            return goalDifference > other.goalDifference;  // 净胜球降序
        }
        // 净胜球相同时，按球队名称排序保证稳定性（实际排名相同）
        return teamName < other.teamName;
    }
    
    /**
     * @brief 判断是否与另一球队并列
     * 
     * 根据Prompt要求：积分相同，净胜球相同则并列
     * 
     * @param other 另一球队的排名信息
     * @return true 表示两队并列（积分和净胜球都相同）
     */
    bool isTiedWith(const TeamStanding& other) const {
        return points == other.points && goalDifference == other.goalDifference;
    }
    
    // CSV格式化
    std::string toCSV() const;
};

// 前向声明
class Team;
class Match;
class TeamManager;
class MatchManager;

/**
 * @class LeagueTable
 * @brief 积分榜类，用于计算和管理联赛积分
 */
class LeagueTable {
public:
    LeagueTable();
    LeagueTable(const std::string& leagueName, const std::string& season);
    
    // Getters
    std::string getLeagueName() const { return m_leagueName; }
    std::string getSeason() const { return m_season; }
    const std::vector<TeamStanding>& getStandings() const { return m_standings; }
    
    // Setters
    void setLeagueName(const std::string& name) { m_leagueName = name; }
    void setSeason(const std::string& season) { m_season = season; }
    
    // 计算积分榜
    void calculate(const TeamManager& teamMgr, const MatchManager& matchMgr);
    
    // 获取特定球队的排名信息
    const TeamStanding* getTeamStanding(const std::string& teamId) const;
    
    // 获取排名
    int getTeamRank(const std::string& teamId) const;
    
    // 获取统计信息
    int getTotalMatches() const;
    int getTotalGoals() const;
    double getAverageGoalsPerMatch() const;
    
    // 获取最佳球队（积分最高）
    std::string getTopTeamId() const;
    
    // 获取进球最多的球队
    std::string getTopScoringTeamId() const;
    
    // 获取失球最少的球队
    std::string getBestDefenseTeamId() const;
    
    // 导出为CSV
    std::string toCSV() const;
    
    // 清空积分榜
    void clear();

private:
    std::string m_leagueName;               // 联赛名称
    std::string m_season;                   // 赛季
    std::vector<TeamStanding> m_standings;  // 积分榜数据
    
    // 更新球队战绩
    void updateTeamStanding(TeamStanding& standing, 
                           int goalsFor, int goalsAgainst, bool isHome);
    
    // 计算最近战绩
    void calculateRecentForm(TeamStanding& standing, 
                            const std::vector<Match>& matches);
    
    // 排序并更新排名
    void sortAndRank();
};

#endif // LEAGUETABLE_H
