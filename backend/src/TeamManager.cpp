/**
 * @file TeamManager.cpp
 * @brief 球队管理器类实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/TeamManager.h"
#include "../include/CSVHandler.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>

TeamManager::TeamManager() : m_nextId(1) {}

TeamManager::~TeamManager() {}

bool TeamManager::addTeam(const Team& team) {
    // 检查ID是否已存在
    if (teamExists(team.getId())) {
        return false;
    }
    m_teams.push_back(team);
    
    // 更新nextId
    try {
        int id = std::stoi(team.getId().substr(1));  // 假设ID格式为 T001
        if (id >= m_nextId) {
            m_nextId = id + 1;
        }
    } catch (...) {
        // 忽略非数字ID
    }
    
    return true;
}

bool TeamManager::updateTeam(const Team& team) {
    int index = findTeamIndex(team.getId());
    if (index < 0) {
        return false;
    }
    m_teams[index] = team;
    return true;
}

bool TeamManager::removeTeam(const std::string& teamId) {
    int index = findTeamIndex(teamId);
    if (index < 0) {
        return false;
    }
    m_teams.erase(m_teams.begin() + index);
    return true;
}

void TeamManager::clearAll() {
    m_teams.clear();
    m_nextId = 1;
}

Team* TeamManager::findTeamById(const std::string& teamId) {
    for (auto& team : m_teams) {
        if (team.getId() == teamId) {
            return &team;
        }
    }
    return nullptr;
}

const Team* TeamManager::findTeamById(const std::string& teamId) const {
    for (const auto& team : m_teams) {
        if (team.getId() == teamId) {
            return &team;
        }
    }
    return nullptr;
}

Team* TeamManager::findTeamByName(const std::string& name) {
    for (auto& team : m_teams) {
        if (team.getName() == name) {
            return &team;
        }
    }
    return nullptr;
}

const Team* TeamManager::findTeamByName(const std::string& name) const {
    for (const auto& team : m_teams) {
        if (team.getName() == name) {
            return &team;
        }
    }
    return nullptr;
}

std::vector<Team*> TeamManager::searchTeams(const std::string& keyword) {
    std::vector<Team*> results;
    std::string lowerKeyword = keyword;
    std::transform(lowerKeyword.begin(), lowerKeyword.end(), 
                   lowerKeyword.begin(), ::tolower);
    
    for (auto& team : m_teams) {
        std::string lowerName = team.getName();
        std::transform(lowerName.begin(), lowerName.end(), 
                       lowerName.begin(), ::tolower);
        
        if (lowerName.find(lowerKeyword) != std::string::npos) {
            results.push_back(&team);
        }
    }
    return results;
}

void TeamManager::sortByName(bool ascending) {
    if (ascending) {
        std::sort(m_teams.begin(), m_teams.end(),
            [](const Team& a, const Team& b) {
                return a.getName() < b.getName();
            });
    } else {
        std::sort(m_teams.begin(), m_teams.end(),
            [](const Team& a, const Team& b) {
                return a.getName() > b.getName();
            });
    }
}

void TeamManager::sortById(bool ascending) {
    if (ascending) {
        std::sort(m_teams.begin(), m_teams.end(),
            [](const Team& a, const Team& b) {
                return a.getId() < b.getId();
            });
    } else {
        std::sort(m_teams.begin(), m_teams.end(),
            [](const Team& a, const Team& b) {
                return a.getId() > b.getId();
            });
    }
}

void TeamManager::sortByCustom(std::function<bool(const Team&, const Team&)> comparator) {
    std::sort(m_teams.begin(), m_teams.end(), comparator);
}

bool TeamManager::loadFromCSV(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    m_teams.clear();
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
        
        Team team = Team::fromCSV(line);
        if (!team.getId().empty()) {
            addTeam(team);
        }
    }
    
    file.close();
    
    // 加载球员数据
    loadPlayersFromCSV(filename.substr(0, filename.rfind('/') + 1) + "players.csv");
    
    return true;
}

bool TeamManager::loadPlayersFromCSV(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;  // 球员文件不存在是正常的
    }
    
    std::string line;
    bool isHeader = true;
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        if (isHeader) {
            isHeader = false;
            continue;
        }
        
        // 解析: team_id,player_name,number,position
        std::stringstream ss(line);
        std::string teamId, name, numberStr, position;
        
        std::getline(ss, teamId, ',');
        std::getline(ss, name, ',');
        std::getline(ss, numberStr, ',');
        std::getline(ss, position, ',');
        
        Team* team = findTeamById(teamId);
        if (team) {
            int number = 0;
            try {
                number = std::stoi(numberStr);
            } catch (...) {}
            
            Player player(name, number, position);
            team->addPlayer(player);
        }
    }
    
    file.close();
    return true;
}

bool TeamManager::saveToCSV(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    // 写入表头
    file << "id,name,coach,logo_path\n";
    
    // 写入数据
    for (const auto& team : m_teams) {
        file << team.toCSV() << "\n";
    }
    
    file.close();
    
    // 保存球员数据
    savePlayersToCSV(filename.substr(0, filename.rfind('/') + 1) + "players.csv");
    
    return true;
}

bool TeamManager::savePlayersToCSV(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    // 写入表头
    file << "team_id,name,number,position\n";
    
    // 写入所有球队的球员数据
    for (const auto& team : m_teams) {
        for (const auto& player : team.getPlayers()) {
            file << team.getId() << ","
                 << player.getName() << ","
                 << player.getNumber() << ","
                 << player.getPosition() << "\n";
        }
    }
    
    file.close();
    return true;
}

std::string TeamManager::generateNewId() const {
    std::stringstream ss;
    ss << "T" << std::setfill('0') << std::setw(3) << m_nextId;
    return ss.str();
}

bool TeamManager::teamExists(const std::string& teamId) const {
    return findTeamById(teamId) != nullptr;
}

int TeamManager::findTeamIndex(const std::string& teamId) const {
    for (size_t i = 0; i < m_teams.size(); ++i) {
        if (m_teams[i].getId() == teamId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}
