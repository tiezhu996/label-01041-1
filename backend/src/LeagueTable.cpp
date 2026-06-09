/**
 * @file LeagueTable.cpp
 * @brief 积分榜类实现
 * @author Football League Manager
 * @date 2026
 * 
 * 实现积分榜的计算、排序和统计功能。
 * 支持标准足球联赛积分规则：胜3分、平1分、负0分。
 */

#include "../include/LeagueTable.h"
#include "../include/TeamManager.h"
#include "../include/MatchManager.h"
#include "../include/Config.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

// ==================== TeamStanding 实现 ====================

std::string TeamStanding::toCSV() const {
    std::stringstream ss;
    ss << rank << ","
       << teamId << ","
       << teamName << ","
       << played << ","
       << won << ","
       << drawn << ","
       << lost << ","
       << goalsFor << ","
       << goalsAgainst << ","
       << goalDifference << ","
       << points;
    return ss.str();
}

// ==================== LeagueTable 类实现 ====================

LeagueTable::LeagueTable() 
    : m_leagueName(""), m_season("") {}

LeagueTable::LeagueTable(const std::string& leagueName, const std::string& season)
    : m_leagueName(leagueName), m_season(season) {}

void LeagueTable::calculate(const TeamManager& teamMgr, const MatchManager& matchMgr) {
    m_standings.clear();
    
    // 初始化所有球队的积分记录
    const auto& teams = teamMgr.getAllTeams();
    for (const auto& team : teams) {
        TeamStanding standing;
        standing.teamId = team.getId();
        standing.teamName = team.getName();
        m_standings.push_back(standing);
    }
    
    // 遍历所有已完成的比赛，更新积分
    const auto& matches = matchMgr.getAllMatches();
    for (const auto& match : matches) {
        if (!match.isCompleted()) continue;
        
        // 更新主队
        for (auto& standing : m_standings) {
            if (standing.teamId == match.getHomeTeamId()) {
                updateTeamStanding(standing, 
                                   match.getHomeScore(), 
                                   match.getAwayScore(), 
                                   true);
                break;
            }
        }
        
        // 更新客队
        for (auto& standing : m_standings) {
            if (standing.teamId == match.getAwayTeamId()) {
                updateTeamStanding(standing, 
                                   match.getAwayScore(), 
                                   match.getHomeScore(), 
                                   false);
                break;
            }
        }
    }
    
    // 计算每队最近战绩
    for (auto& standing : m_standings) {
        std::vector<Match> teamMatches;
        for (const auto& match : matches) {
            if (match.isCompleted() && 
                (match.getHomeTeamId() == standing.teamId || 
                 match.getAwayTeamId() == standing.teamId)) {
                teamMatches.push_back(match);
            }
        }
        calculateRecentForm(standing, teamMatches);
    }
    
    // 排序并更新排名
    sortAndRank();
}

void LeagueTable::updateTeamStanding(TeamStanding& standing,
                                      int goalsFor, int goalsAgainst, bool isHome) {
    standing.played++;
    standing.goalsFor += goalsFor;
    standing.goalsAgainst += goalsAgainst;
    standing.goalDifference = standing.goalsFor - standing.goalsAgainst;
    
    if (goalsFor > goalsAgainst) {
        standing.won++;
        standing.points += Config::POINTS_WIN;
    } else if (goalsFor == goalsAgainst) {
        standing.drawn++;
        standing.points += Config::POINTS_DRAW;
    } else {
        standing.lost++;
        standing.points += Config::POINTS_LOSS;
    }
}

void LeagueTable::calculateRecentForm(TeamStanding& standing,
                                       const std::vector<Match>& matches) {
    standing.recentForm.clear();
    
    // 获取最近5场比赛
    std::vector<Match> sortedMatches = matches;
    std::sort(sortedMatches.begin(), sortedMatches.end(),
        [](const Match& a, const Match& b) {
            return a.getDate() > b.getDate();  // 降序排列
        });
    
    int count = 0;
    for (const auto& match : sortedMatches) {
        if (count >= Config::RECENT_FORM_COUNT) break;
        
        bool isHome = (match.getHomeTeamId() == standing.teamId);
        int goalsFor = isHome ? match.getHomeScore() : match.getAwayScore();
        int goalsAgainst = isHome ? match.getAwayScore() : match.getHomeScore();
        
        if (goalsFor > goalsAgainst) {
            standing.recentForm.push_back('W');
        } else if (goalsFor == goalsAgainst) {
            standing.recentForm.push_back('D');
        } else {
            standing.recentForm.push_back('L');
        }
        count++;
    }
}

/**
 * @brief 排序并更新排名
 * 
 * 排名规则（完全符合Prompt要求）：
 * 1. 积分多者在前
 * 2. 积分相同，净胜球多者在前
 * 3. 净胜球相同则并列（显示相同排名数字）
 * 
 * 示例：
 * - 第1名: A队 (10分, +5)
 * - 第2名: B队 (8分, +3)
 * - 第2名: C队 (8分, +3)  ← 与B队并列第2
 * - 第4名: D队 (6分, +1)  ← 排名跳到第4
 */
void LeagueTable::sortAndRank() {
    // 使用TeamStanding的operator<进行排序
    std::sort(m_standings.begin(), m_standings.end());
    
    // 更新排名（处理并列情况）
    for (size_t i = 0; i < m_standings.size(); ++i) {
        if (i == 0) {
            m_standings[i].rank = 1;
        } else {
            // 根据Prompt要求：积分相同，净胜球相同则并列
            if (m_standings[i].isTiedWith(m_standings[i - 1])) {
                // 并列：与前一名排名相同
                m_standings[i].rank = m_standings[i - 1].rank;
            } else {
                // 非并列：排名为当前位置+1（跳过并列的位置）
                m_standings[i].rank = static_cast<int>(i + 1);
            }
        }
    }
}

const TeamStanding* LeagueTable::getTeamStanding(const std::string& teamId) const {
    for (const auto& standing : m_standings) {
        if (standing.teamId == teamId) {
            return &standing;
        }
    }
    return nullptr;
}

int LeagueTable::getTeamRank(const std::string& teamId) const {
    const TeamStanding* standing = getTeamStanding(teamId);
    return standing ? standing->rank : -1;
}

int LeagueTable::getTotalMatches() const {
    int total = 0;
    for (const auto& standing : m_standings) {
        total += standing.played;
    }
    return total / 2;  // 每场比赛计算两次
}

int LeagueTable::getTotalGoals() const {
    int total = 0;
    for (const auto& standing : m_standings) {
        total += standing.goalsFor;
    }
    return total;
}

double LeagueTable::getAverageGoalsPerMatch() const {
    int matches = getTotalMatches();
    if (matches == 0) return 0.0;
    return static_cast<double>(getTotalGoals()) / matches;
}

std::string LeagueTable::getTopTeamId() const {
    if (m_standings.empty()) return "";
    return m_standings[0].teamId;
}

std::string LeagueTable::getTopScoringTeamId() const {
    if (m_standings.empty()) return "";
    
    auto it = std::max_element(m_standings.begin(), m_standings.end(),
        [](const TeamStanding& a, const TeamStanding& b) {
            return a.goalsFor < b.goalsFor;
        });
    
    return it->teamId;
}

std::string LeagueTable::getBestDefenseTeamId() const {
    if (m_standings.empty()) return "";
    
    auto it = std::min_element(m_standings.begin(), m_standings.end(),
        [](const TeamStanding& a, const TeamStanding& b) {
            return a.goalsAgainst < b.goalsAgainst;
        });
    
    return it->teamId;
}

std::string LeagueTable::toCSV() const {
    std::stringstream ss;
    
    // 表头
    ss << "rank,team_id,team_name,played,won,drawn,lost,goals_for,goals_against,goal_diff,points\n";
    
    // 数据
    for (const auto& standing : m_standings) {
        ss << standing.toCSV() << "\n";
    }
    
    return ss.str();
}

void LeagueTable::clear() {
    m_standings.clear();
}
