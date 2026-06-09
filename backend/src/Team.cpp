/**
 * @file Team.cpp
 * @brief 球队类和球员类实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/Team.h"
#include <sstream>
#include <algorithm>

// ==================== Player 类实现 ====================

Player::Player() : m_name(""), m_number(0), m_position("") {}

Player::Player(const std::string& name, int number, const std::string& position)
    : m_name(name), m_number(number), m_position(position) {}

std::string Player::toCSV() const {
    std::stringstream ss;
    ss << m_name << "," << m_number << "," << m_position;
    return ss.str();
}

Player Player::fromCSV(const std::string& csvLine) {
    Player player;
    std::stringstream ss(csvLine);
    std::string token;
    
    if (std::getline(ss, token, ',')) {
        player.setName(token);
    }
    if (std::getline(ss, token, ',')) {
        try {
            player.setNumber(std::stoi(token));
        } catch (...) {
            player.setNumber(0);
        }
    }
    if (std::getline(ss, token, ',')) {
        player.setPosition(token);
    }
    
    return player;
}

// ==================== Team 类实现 ====================

Team::Team() : m_id(""), m_name(""), m_coach(""), m_logoPath("") {}

Team::Team(const std::string& id, const std::string& name)
    : m_id(id), m_name(name), m_coach(""), m_logoPath("") {}

Team::Team(const std::string& id, const std::string& name,
           const std::string& coach, const std::string& logoPath)
    : m_id(id), m_name(name), m_coach(coach), m_logoPath(logoPath) {}

void Team::addPlayer(const Player& player) {
    m_players.push_back(player);
}

void Team::removePlayer(const std::string& playerName) {
    auto it = std::remove_if(m_players.begin(), m_players.end(),
        [&playerName](const Player& p) {
            return p.getName() == playerName;
        });
    m_players.erase(it, m_players.end());
}

void Team::clearPlayers() {
    m_players.clear();
}

Player* Team::findPlayer(const std::string& playerName) {
    for (auto& player : m_players) {
        if (player.getName() == playerName) {
            return &player;
        }
    }
    return nullptr;
}

std::string Team::toCSV() const {
    std::stringstream ss;
    // 格式: id,name,coach,logoPath
    ss << m_id << "," << m_name << "," << m_coach << "," << m_logoPath;
    return ss.str();
}

Team Team::fromCSV(const std::string& csvLine) {
    Team team;
    std::stringstream ss(csvLine);
    std::string token;
    
    if (std::getline(ss, token, ',')) {
        team.setId(token);
    }
    if (std::getline(ss, token, ',')) {
        team.setName(token);
    }
    if (std::getline(ss, token, ',')) {
        team.setCoach(token);
    }
    if (std::getline(ss, token, ',')) {
        team.setLogoPath(token);
    }
    
    return team;
}
