/**
 * @file TeamManager.h
 * @brief 球队管理器类定义
 * @author Football League Manager
 * @date 2026
 */

#ifndef TEAMMANAGER_H
#define TEAMMANAGER_H

#include "Team.h"
#include <vector>
#include <string>
#include <functional>

/**
 * @class TeamManager
 * @brief 球队管理器，负责球队的增删改查和持久化
 */
class TeamManager {
public:
    TeamManager();
    ~TeamManager();
    
    // 球队操作
    bool addTeam(const Team& team);
    bool updateTeam(const Team& team);
    bool removeTeam(const std::string& teamId);
    void clearAll();
    
    // 查询
    Team* findTeamById(const std::string& teamId);
    const Team* findTeamById(const std::string& teamId) const;
    Team* findTeamByName(const std::string& name);
    const Team* findTeamByName(const std::string& name) const;
    std::vector<Team*> searchTeams(const std::string& keyword);
    
    // 获取所有球队
    const std::vector<Team>& getAllTeams() const { return m_teams; }
    std::vector<Team>& getAllTeams() { return m_teams; }
    size_t getTeamCount() const { return m_teams.size(); }
    
    // 排序
    void sortByName(bool ascending = true);
    void sortById(bool ascending = true);
    void sortByCustom(std::function<bool(const Team&, const Team&)> comparator);
    
    // CSV文件操作
    bool loadFromCSV(const std::string& filename);
    bool saveToCSV(const std::string& filename) const;
    bool loadPlayersFromCSV(const std::string& filename);
    bool savePlayersToCSV(const std::string& filename) const;
    
    // 生成新的唯一ID
    std::string generateNewId() const;
    
    // 验证球队ID是否存在
    bool teamExists(const std::string& teamId) const;

private:
    std::vector<Team> m_teams;  // 球队列表
    int m_nextId;               // 下一个ID序号
    
    // 内部辅助方法
    int findTeamIndex(const std::string& teamId) const;
};

#endif // TEAMMANAGER_H
