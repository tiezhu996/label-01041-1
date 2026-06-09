/**
 * @file MatchManager.h
 * @brief 比赛管理器类定义
 * @author Football League Manager
 * @date 2026
 */

#ifndef MATCHMANAGER_H
#define MATCHMANAGER_H

#include "Match.h"
#include <vector>
#include <string>
#include <functional>

/**
 * @class MatchManager
 * @brief 比赛管理器，负责比赛的增删改查和持久化
 */
class MatchManager {
public:
    MatchManager();
    ~MatchManager();
    
    // 比赛操作
    bool addMatch(const Match& match);
    bool updateMatch(const Match& match);
    bool removeMatch(const std::string& matchId);
    void clearAll();
    
    // 查询
    Match* findMatchById(const std::string& matchId);
    const Match* findMatchById(const std::string& matchId) const;
    std::vector<Match> findMatchesByTeam(const std::string& teamId) const;
    std::vector<Match> findMatchesByDate(const std::string& date) const;
    std::vector<Match> findMatchesByRound(int round) const;
    std::vector<Match> findMatchesByStatus(MatchStatus status) const;
    std::vector<Match> findCompletedMatches() const;
    
    // 获取所有比赛
    const std::vector<Match>& getAllMatches() const { return m_matches; }
    std::vector<Match>& getAllMatches() { return m_matches; }
    size_t getMatchCount() const { return m_matches.size(); }
    
    // 获取球队对战记录
    std::vector<Match> getHeadToHead(const std::string& teamId1, 
                                      const std::string& teamId2) const;
    
    // 排序
    void sortByDate(bool ascending = true);
    void sortByRound(bool ascending = true);
    void sortByCustom(std::function<bool(const Match&, const Match&)> comparator);
    
    // CSV文件操作
    bool loadFromCSV(const std::string& filename);
    bool saveToCSV(const std::string& filename) const;
    
    // 生成新的唯一ID
    std::string generateNewId() const;
    
    // 验证比赛ID是否存在
    bool matchExists(const std::string& matchId) const;
    
    // 生成双循环赛程
    void generateRoundRobinSchedule(const std::vector<std::string>& teamIds,
                                    const std::string& startDate);
    
    // 统计信息
    int getTotalGoals() const;
    int getCompletedMatchCount() const;
    int getMaxRound() const;

private:
    std::vector<Match> m_matches;  // 比赛列表
    int m_nextId;                  // 下一个ID序号
    
    // 内部辅助方法
    int findMatchIndex(const std::string& matchId) const;
};

#endif // MATCHMANAGER_H
