/**
 * @file MatchManager.cpp
 * @brief 比赛管理器类实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/MatchManager.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>

MatchManager::MatchManager() : m_nextId(1) {}

MatchManager::~MatchManager() {}

bool MatchManager::addMatch(const Match& match) {
    // 检查ID是否已存在
    if (matchExists(match.getId())) {
        return false;
    }
    m_matches.push_back(match);
    
    // 更新nextId
    try {
        int id = std::stoi(match.getId().substr(1));  // 假设ID格式为 M001
        if (id >= m_nextId) {
            m_nextId = id + 1;
        }
    } catch (...) {
        // 忽略非数字ID
    }
    
    return true;
}

bool MatchManager::updateMatch(const Match& match) {
    int index = findMatchIndex(match.getId());
    if (index < 0) {
        return false;
    }
    m_matches[index] = match;
    return true;
}

bool MatchManager::removeMatch(const std::string& matchId) {
    int index = findMatchIndex(matchId);
    if (index < 0) {
        return false;
    }
    m_matches.erase(m_matches.begin() + index);
    return true;
}

void MatchManager::clearAll() {
    m_matches.clear();
    m_nextId = 1;
}

Match* MatchManager::findMatchById(const std::string& matchId) {
    for (auto& match : m_matches) {
        if (match.getId() == matchId) {
            return &match;
        }
    }
    return nullptr;
}

const Match* MatchManager::findMatchById(const std::string& matchId) const {
    for (const auto& match : m_matches) {
        if (match.getId() == matchId) {
            return &match;
        }
    }
    return nullptr;
}

std::vector<Match> MatchManager::findMatchesByTeam(const std::string& teamId) const {
    std::vector<Match> results;
    for (const auto& match : m_matches) {
        if (match.getHomeTeamId() == teamId || match.getAwayTeamId() == teamId) {
            results.push_back(match);
        }
    }
    return results;
}

std::vector<Match> MatchManager::findMatchesByDate(const std::string& date) const {
    std::vector<Match> results;
    for (const auto& match : m_matches) {
        if (match.getDate() == date) {
            results.push_back(match);
        }
    }
    return results;
}

std::vector<Match> MatchManager::findMatchesByRound(int round) const {
    std::vector<Match> results;
    for (const auto& match : m_matches) {
        if (match.getRound() == round) {
            results.push_back(match);
        }
    }
    return results;
}

std::vector<Match> MatchManager::findMatchesByStatus(MatchStatus status) const {
    std::vector<Match> results;
    for (const auto& match : m_matches) {
        if (match.getStatus() == status) {
            results.push_back(match);
        }
    }
    return results;
}

std::vector<Match> MatchManager::findCompletedMatches() const {
    return findMatchesByStatus(MatchStatus::COMPLETED);
}

std::vector<Match> MatchManager::getHeadToHead(const std::string& teamId1,
                                                const std::string& teamId2) const {
    std::vector<Match> results;
    for (const auto& match : m_matches) {
        bool isH2H = (match.getHomeTeamId() == teamId1 && match.getAwayTeamId() == teamId2) ||
                     (match.getHomeTeamId() == teamId2 && match.getAwayTeamId() == teamId1);
        if (isH2H) {
            results.push_back(match);
        }
    }
    return results;
}

void MatchManager::sortByDate(bool ascending) {
    if (ascending) {
        std::sort(m_matches.begin(), m_matches.end(),
            [](const Match& a, const Match& b) {
                return a.getDate() < b.getDate();
            });
    } else {
        std::sort(m_matches.begin(), m_matches.end(),
            [](const Match& a, const Match& b) {
                return a.getDate() > b.getDate();
            });
    }
}

void MatchManager::sortByRound(bool ascending) {
    if (ascending) {
        std::sort(m_matches.begin(), m_matches.end(),
            [](const Match& a, const Match& b) {
                return a.getRound() < b.getRound();
            });
    } else {
        std::sort(m_matches.begin(), m_matches.end(),
            [](const Match& a, const Match& b) {
                return a.getRound() > b.getRound();
            });
    }
}

void MatchManager::sortByCustom(std::function<bool(const Match&, const Match&)> comparator) {
    std::sort(m_matches.begin(), m_matches.end(), comparator);
}

bool MatchManager::loadFromCSV(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    m_matches.clear();
    m_nextId = 1;
    
    std::string line;
    bool isHeader = true;
    
    while (std::getline(file, line)) {
        // 跳过空行
        if (line.empty()) continue;
        
        // 跳过表头
        if (isHeader) {
            isHeader = false;
            continue;
        }
        
        Match match = Match::fromCSV(line);
        if (!match.getId().empty()) {
            addMatch(match);
        }
    }
    
    file.close();
    return true;
}

bool MatchManager::saveToCSV(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    // 写入表头
    file << "id,home_team_id,away_team_id,date,venue,home_score,away_score,status,round\n";
    
    // 写入数据
    for (const auto& match : m_matches) {
        file << match.toCSV() << "\n";
    }
    
    file.close();
    return true;
}

std::string MatchManager::generateNewId() const {
    std::stringstream ss;
    ss << "M" << std::setfill('0') << std::setw(3) << m_nextId;
    return ss.str();
}

bool MatchManager::matchExists(const std::string& matchId) const {
    return findMatchById(matchId) != nullptr;
}

void MatchManager::generateRoundRobinSchedule(const std::vector<std::string>& teamIds,
                                               const std::string& startDate) {
    size_t n = teamIds.size();
    if (n < 2) return;
    
    // 如果球队数为奇数，添加一个虚拟球队
    std::vector<std::string> teams = teamIds;
    if (n % 2 != 0) {
        teams.push_back("BYE");
        n++;
    }
    
    int totalRounds = (n - 1) * 2;  // 双循环
    int matchesPerRound = n / 2;
    
    // 解析开始日期
    int year, month, day;
    sscanf(startDate.c_str(), "%d-%d-%d", &year, &month, &day);
    
    std::tm date = {};
    date.tm_year = year - 1900;
    date.tm_mon = month - 1;
    date.tm_mday = day;
    
    int matchId = 1;
    
    // 使用轮转法生成赛程
    for (int round = 0; round < totalRounds; ++round) {
        bool isSecondHalf = round >= (int)(n - 1);
        int actualRound = isSecondHalf ? round - (n - 1) : round;
        
        // 创建当轮的配对
        std::vector<std::string> rotation = teams;
        
        // 轮转（第一个位置固定）
        for (int r = 0; r < actualRound; ++r) {
            std::string last = rotation.back();
            for (size_t i = rotation.size() - 1; i > 1; --i) {
                rotation[i] = rotation[i - 1];
            }
            rotation[1] = last;
        }
        
        // 生成本轮比赛
        for (int i = 0; i < matchesPerRound; ++i) {
            std::string home = rotation[i];
            std::string away = rotation[n - 1 - i];
            
            // 跳过虚拟球队
            if (home == "BYE" || away == "BYE") continue;
            
            // 第二循环主客场对调
            if (isSecondHalf) {
                std::swap(home, away);
            }
            
            // 生成比赛日期
            char dateStr[11];
            std::strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", &date);
            
            std::stringstream idSS;
            idSS << "M" << std::setfill('0') << std::setw(3) << matchId++;
            
            Match match(idSS.str(), home, away, dateStr);
            match.setRound(round + 1);
            addMatch(match);
        }
        
        // 下一轮日期（每周一轮）
        date.tm_mday += 7;
        std::mktime(&date);
    }
}

int MatchManager::getTotalGoals() const {
    int total = 0;
    for (const auto& match : m_matches) {
        if (match.isCompleted()) {
            total += match.getHomeScore() + match.getAwayScore();
        }
    }
    return total;
}

int MatchManager::getCompletedMatchCount() const {
    int count = 0;
    for (const auto& match : m_matches) {
        if (match.isCompleted()) {
            count++;
        }
    }
    return count;
}

int MatchManager::getMaxRound() const {
    int maxRound = 0;
    for (const auto& match : m_matches) {
        if (match.getRound() > maxRound) {
            maxRound = match.getRound();
        }
    }
    return maxRound;
}

int MatchManager::findMatchIndex(const std::string& matchId) const {
    for (size_t i = 0; i < m_matches.size(); ++i) {
        if (m_matches[i].getId() == matchId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}
