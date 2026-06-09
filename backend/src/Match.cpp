/**
 * @file Match.cpp
 * @brief 比赛类实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/Match.h"
#include <sstream>

// ==================== Match 类实现 ====================

Match::Match() 
    : m_id(""), m_homeTeamId(""), m_awayTeamId(""), 
      m_date(""), m_venue(""), m_homeScore(0), m_awayScore(0),
      m_status(MatchStatus::SCHEDULED), m_round(1) {}

Match::Match(const std::string& id, const std::string& homeTeamId,
             const std::string& awayTeamId, const std::string& date)
    : m_id(id), m_homeTeamId(homeTeamId), m_awayTeamId(awayTeamId),
      m_date(date), m_venue(""), m_homeScore(0), m_awayScore(0),
      m_status(MatchStatus::SCHEDULED), m_round(1) {}

void Match::setResult(int homeScore, int awayScore) {
    m_homeScore = homeScore;
    m_awayScore = awayScore;
    m_status = MatchStatus::COMPLETED;
}

int Match::getHomePoints() const {
    if (!isCompleted()) return 0;
    if (isHomeWin()) return 3;
    if (isDraw()) return 1;
    return 0;
}

int Match::getAwayPoints() const {
    if (!isCompleted()) return 0;
    if (isAwayWin()) return 3;
    if (isDraw()) return 1;
    return 0;
}

std::string Match::statusToString(MatchStatus status) {
    switch (status) {
        case MatchStatus::SCHEDULED:   return "SCHEDULED";
        case MatchStatus::IN_PROGRESS: return "IN_PROGRESS";
        case MatchStatus::COMPLETED:   return "COMPLETED";
        case MatchStatus::POSTPONED:   return "POSTPONED";
        case MatchStatus::CANCELLED:   return "CANCELLED";
        default:                       return "UNKNOWN";
    }
}

MatchStatus Match::stringToStatus(const std::string& str) {
    if (str == "SCHEDULED")   return MatchStatus::SCHEDULED;
    if (str == "IN_PROGRESS") return MatchStatus::IN_PROGRESS;
    if (str == "COMPLETED")   return MatchStatus::COMPLETED;
    if (str == "POSTPONED")   return MatchStatus::POSTPONED;
    if (str == "CANCELLED")   return MatchStatus::CANCELLED;
    return MatchStatus::SCHEDULED;
}

std::string Match::toCSV() const {
    std::stringstream ss;
    // 格式: id,homeTeamId,awayTeamId,date,venue,homeScore,awayScore,status,round
    ss << m_id << ","
       << m_homeTeamId << ","
       << m_awayTeamId << ","
       << m_date << ","
       << m_venue << ","
       << m_homeScore << ","
       << m_awayScore << ","
       << statusToString(m_status) << ","
       << m_round;
    return ss.str();
}

Match Match::fromCSV(const std::string& csvLine) {
    Match match;
    std::stringstream ss(csvLine);
    std::string token;
    
    if (std::getline(ss, token, ',')) {
        match.setId(token);
    }
    if (std::getline(ss, token, ',')) {
        match.setHomeTeamId(token);
    }
    if (std::getline(ss, token, ',')) {
        match.setAwayTeamId(token);
    }
    if (std::getline(ss, token, ',')) {
        match.setDate(token);
    }
    if (std::getline(ss, token, ',')) {
        match.setVenue(token);
    }
    if (std::getline(ss, token, ',')) {
        try {
            match.setHomeScore(std::stoi(token));
        } catch (...) {
            match.setHomeScore(0);
        }
    }
    if (std::getline(ss, token, ',')) {
        try {
            match.setAwayScore(std::stoi(token));
        } catch (...) {
            match.setAwayScore(0);
        }
    }
    if (std::getline(ss, token, ',')) {
        match.setStatus(stringToStatus(token));
    }
    if (std::getline(ss, token, ',')) {
        try {
            match.setRound(std::stoi(token));
        } catch (...) {
            match.setRound(1);
        }
    }
    
    return match;
}
