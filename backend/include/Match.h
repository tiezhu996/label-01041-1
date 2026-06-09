/**
 * @file Match.h
 * @brief 比赛类定义
 * @author Football League Manager
 * @date 2026
 * 
 * 本文件定义了足球比赛的数据结构，包括：
 * - 比赛状态枚举（MatchStatus）
 * - 比赛类（Match）
 * 
 * 比赛类用于存储单场比赛的所有信息，包括对阵双方、
 * 比分、日期、场地等，并提供积分计算方法。
 * 
 * @see MatchManager 比赛管理器
 * @see LeagueTable 积分榜
 */

#ifndef MATCH_H
#define MATCH_H

#include <string>
#include <ctime>

/**
 * @enum MatchStatus
 * @brief 比赛状态枚举
 * 
 * 定义比赛的生命周期状态：
 * - SCHEDULED: 比赛已安排，尚未开始
 * - IN_PROGRESS: 比赛正在进行中
 * - COMPLETED: 比赛已结束，比分已确定
 * - POSTPONED: 比赛延期
 * - CANCELLED: 比赛取消
 * 
 * 前端会根据比赛日期自动判断显示状态：
 * - 未来日期 -> "未开始"
 * - 当天日期 -> "进行中"
 * - 过去日期但未录入 -> "待录入"
 * - COMPLETED -> "已结束"
 */
enum class MatchStatus {
    SCHEDULED,   ///< 已安排，等待开始
    IN_PROGRESS, ///< 进行中（实时）
    COMPLETED,   ///< 已完成，比分已录入
    POSTPONED,   ///< 延期
    CANCELLED    ///< 取消
};

/**
 * @class Match
 * @brief 比赛类，存储单场比赛的详细信息
 * 
 * 比赛是联赛的基本单元，每场比赛包含：
 * - 唯一标识（ID）
 * - 对阵双方（主队、客队）
 * - 时间地点（日期、场地）
 * - 比赛结果（比分、状态）
 * - 轮次信息
 * 
 * 使用示例：
 * @code
 * Match match("M001", "T001", "T002", "2025-03-15");
 * match.setVenue("工人体育场");
 * match.setRound(1);
 * 
 * // 录入比分
 * match.setResult(2, 1);  // 主队2:1客队
 * 
 * // 检查结果
 * if (match.isHomeWin()) {
 *     std::cout << "主队获胜，得3分" << std::endl;
 * }
 * @endcode
 */
class Match {
public:
    Match();
    Match(const std::string& id, const std::string& homeTeamId, 
          const std::string& awayTeamId, const std::string& date);
    
    // Getters
    std::string getId() const { return m_id; }
    std::string getHomeTeamId() const { return m_homeTeamId; }
    std::string getAwayTeamId() const { return m_awayTeamId; }
    std::string getDate() const { return m_date; }
    std::string getVenue() const { return m_venue; }
    int getHomeScore() const { return m_homeScore; }
    int getAwayScore() const { return m_awayScore; }
    MatchStatus getStatus() const { return m_status; }
    int getRound() const { return m_round; }
    
    // Setters
    void setId(const std::string& id) { m_id = id; }
    void setHomeTeamId(const std::string& id) { m_homeTeamId = id; }
    void setAwayTeamId(const std::string& id) { m_awayTeamId = id; }
    void setDate(const std::string& date) { m_date = date; }
    void setVenue(const std::string& venue) { m_venue = venue; }
    void setHomeScore(int score) { m_homeScore = score; }
    void setAwayScore(int score) { m_awayScore = score; }
    void setStatus(MatchStatus status) { m_status = status; }
    void setRound(int round) { m_round = round; }
    
    // 比赛结果相关方法
    void setResult(int homeScore, int awayScore);
    bool isCompleted() const { return m_status == MatchStatus::COMPLETED; }
    
    // 获取比赛结果
    int getHomeGoalDiff() const { return m_homeScore - m_awayScore; }
    int getAwayGoalDiff() const { return m_awayScore - m_homeScore; }
    
    // 获取主队积分
    int getHomePoints() const;
    // 获取客队积分
    int getAwayPoints() const;
    
    // 判断比赛结果
    bool isHomeWin() const { return isCompleted() && m_homeScore > m_awayScore; }
    bool isAwayWin() const { return isCompleted() && m_awayScore > m_homeScore; }
    bool isDraw() const { return isCompleted() && m_homeScore == m_awayScore; }
    
    // CSV格式化
    std::string toCSV() const;
    static Match fromCSV(const std::string& csvLine);
    
    // 状态转换
    static std::string statusToString(MatchStatus status);
    static MatchStatus stringToStatus(const std::string& str);
    
    // 比较运算符
    bool operator==(const Match& other) const { return m_id == other.m_id; }
    bool operator<(const Match& other) const { return m_date < other.m_date; }

private:
    std::string m_id;           // 比赛唯一标识
    std::string m_homeTeamId;   // 主队ID
    std::string m_awayTeamId;   // 客队ID
    std::string m_date;         // 比赛日期 (YYYY-MM-DD)
    std::string m_venue;        // 比赛场地
    int m_homeScore;            // 主队进球
    int m_awayScore;            // 客队进球
    MatchStatus m_status;       // 比赛状态
    int m_round;                // 比赛轮次
};

#endif // MATCH_H
