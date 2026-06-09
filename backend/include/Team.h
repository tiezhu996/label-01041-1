/**
 * @file Team.h
 * @brief 球队类定义
 * @author Football League Manager
 * @date 2026
 */

#ifndef TEAM_H
#define TEAM_H

#include <string>
#include <vector>

/**
 * @class Player
 * @brief 球员类，存储球员基本信息
 */
class Player {
public:
    Player();
    Player(const std::string& name, int number, const std::string& position);
    
    // Getters
    std::string getName() const { return m_name; }
    int getNumber() const { return m_number; }
    std::string getPosition() const { return m_position; }
    
    // Setters
    void setName(const std::string& name) { m_name = name; }
    void setNumber(int number) { m_number = number; }
    void setPosition(const std::string& position) { m_position = position; }
    
    // CSV格式化
    std::string toCSV() const;
    static Player fromCSV(const std::string& csvLine);

private:
    std::string m_name;      // 球员姓名
    int m_number;            // 球衣号码
    std::string m_position;  // 位置
};

/**
 * @class Team
 * @brief 球队类，存储球队完整信息
 */
class Team {
public:
    Team();
    Team(const std::string& id, const std::string& name);
    Team(const std::string& id, const std::string& name, 
         const std::string& coach, const std::string& logoPath);
    
    // Getters
    std::string getId() const { return m_id; }
    std::string getName() const { return m_name; }
    std::string getCoach() const { return m_coach; }
    std::string getLogoPath() const { return m_logoPath; }
    const std::vector<Player>& getPlayers() const { return m_players; }
    
    // Setters
    void setId(const std::string& id) { m_id = id; }
    void setName(const std::string& name) { m_name = name; }
    void setCoach(const std::string& coach) { m_coach = coach; }
    void setLogoPath(const std::string& path) { m_logoPath = path; }
    
    // 球员管理
    void addPlayer(const Player& player);
    void removePlayer(const std::string& playerName);
    void clearPlayers();
    Player* findPlayer(const std::string& playerName);
    
    // CSV格式化
    std::string toCSV() const;
    static Team fromCSV(const std::string& csvLine);
    
    // 比较运算符（用于排序）
    bool operator==(const Team& other) const { return m_id == other.m_id; }
    bool operator<(const Team& other) const { return m_name < other.m_name; }

private:
    std::string m_id;               // 球队唯一标识
    std::string m_name;             // 球队名称
    std::string m_coach;            // 教练
    std::string m_logoPath;         // 队徽路径
    std::vector<Player> m_players;  // 球员列表
};

#endif // TEAM_H
