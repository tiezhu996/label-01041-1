/**
 * @file DataStore.cpp
 * @brief 数据存储抽象层实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/DataStore.h"
#include "../include/Config.h"
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <algorithm>

// ==================== CSVDataStore 实现 ====================

CSVDataStore::CSVDataStore(const std::string& dataDir)
    : m_dataDir(dataDir)
{
    // 确保目录以/结尾
    if (!m_dataDir.empty() && m_dataDir.back() != '/') {
        m_dataDir += '/';
    }
    m_teamsFile = m_dataDir + "teams.csv";
    m_playersFile = m_dataDir + "players.csv";
    m_matchesFile = m_dataDir + "matches.csv";
}

bool CSVDataStore::isAvailable() const {
    struct stat buffer;
    return (stat(m_dataDir.c_str(), &buffer) == 0);
}

std::vector<Team> CSVDataStore::loadTeams() {
    std::vector<Team> teams;
    
    std::ifstream file(m_teamsFile);
    if (!file.is_open()) {
        return teams;
    }
    
    std::string line;
    bool isHeader = true;
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            isHeader = false;
            continue;
        }
        
        Team team = Team::fromCSV(line);
        if (!team.getId().empty()) {
            teams.push_back(team);
        }
    }
    
    file.close();
    
    // 加载球员数据
    std::ifstream playersFile(m_playersFile);
    if (playersFile.is_open()) {
        isHeader = true;
        while (std::getline(playersFile, line)) {
            if (line.empty()) continue;
            if (isHeader) {
                isHeader = false;
                continue;
            }
            
            std::stringstream ss(line);
            std::string teamId, name, numberStr, position;
            
            std::getline(ss, teamId, ',');
            std::getline(ss, name, ',');
            std::getline(ss, numberStr, ',');
            std::getline(ss, position, ',');
            
            // 找到对应球队并添加球员
            for (auto& team : teams) {
                if (team.getId() == teamId) {
                    int number = 0;
                    try {
                        number = std::stoi(numberStr);
                    } catch (...) {}
                    
                    Player player(name, number, position);
                    team.addPlayer(player);
                    break;
                }
            }
        }
        playersFile.close();
    }
    
    return teams;
}

bool CSVDataStore::saveTeams(const std::vector<Team>& teams) {
    // 保存球队数据
    std::ofstream file(m_teamsFile);
    if (!file.is_open()) {
        return false;
    }
    
    file << "id,name,coach,logo_path\n";
    for (const auto& team : teams) {
        file << team.toCSV() << "\n";
    }
    file.close();
    
    // 保存球员数据
    std::ofstream playersFile(m_playersFile);
    if (!playersFile.is_open()) {
        return false;
    }
    
    playersFile << "team_id,name,number,position\n";
    for (const auto& team : teams) {
        for (const auto& player : team.getPlayers()) {
            playersFile << team.getId() << ","
                       << player.getName() << ","
                       << player.getNumber() << ","
                       << player.getPosition() << "\n";
        }
    }
    playersFile.close();
    
    return true;
}

std::vector<Match> CSVDataStore::loadMatches() {
    std::vector<Match> matches;
    
    std::ifstream file(m_matchesFile);
    if (!file.is_open()) {
        return matches;
    }
    
    std::string line;
    bool isHeader = true;
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            isHeader = false;
            continue;
        }
        
        Match match = Match::fromCSV(line);
        if (!match.getId().empty()) {
            matches.push_back(match);
        }
    }
    
    file.close();
    return matches;
}

bool CSVDataStore::saveMatches(const std::vector<Match>& matches) {
    std::ofstream file(m_matchesFile);
    if (!file.is_open()) {
        return false;
    }
    
    file << "id,home_team_id,away_team_id,date,venue,home_score,away_score,status,round\n";
    for (const auto& match : matches) {
        file << match.toCSV() << "\n";
    }
    
    file.close();
    return true;
}

// ==================== JSONDataStore 实现 ====================

JSONDataStore::JSONDataStore(const std::string& dataDir)
    : m_dataDir(dataDir)
{
    if (!m_dataDir.empty() && m_dataDir.back() != '/') {
        m_dataDir += '/';
    }
    m_teamsFile = m_dataDir + "teams.json";
    m_matchesFile = m_dataDir + "matches.json";
}

bool JSONDataStore::isAvailable() const {
    struct stat buffer;
    return (stat(m_dataDir.c_str(), &buffer) == 0);
}

std::string JSONDataStore::teamToJson(const Team& team) const {
    std::ostringstream json;
    json << "    {\n";
    json << "      \"id\": \"" << team.getId() << "\",\n";
    json << "      \"name\": \"" << team.getName() << "\",\n";
    json << "      \"coach\": \"" << team.getCoach() << "\",\n";
    json << "      \"logoPath\": \"" << team.getLogoPath() << "\",\n";
    json << "      \"players\": [\n";
    
    const auto& players = team.getPlayers();
    for (size_t i = 0; i < players.size(); ++i) {
        json << "        {\n";
        json << "          \"name\": \"" << players[i].getName() << "\",\n";
        json << "          \"number\": " << players[i].getNumber() << ",\n";
        json << "          \"position\": \"" << players[i].getPosition() << "\"\n";
        json << "        }";
        if (i < players.size() - 1) json << ",";
        json << "\n";
    }
    
    json << "      ]\n";
    json << "    }";
    return json.str();
}

std::string JSONDataStore::matchToJson(const Match& match) const {
    std::ostringstream json;
    json << "    {\n";
    json << "      \"id\": \"" << match.getId() << "\",\n";
    json << "      \"homeTeamId\": \"" << match.getHomeTeamId() << "\",\n";
    json << "      \"awayTeamId\": \"" << match.getAwayTeamId() << "\",\n";
    json << "      \"date\": \"" << match.getDate() << "\",\n";
    json << "      \"venue\": \"" << match.getVenue() << "\",\n";
    json << "      \"homeScore\": " << match.getHomeScore() << ",\n";
    json << "      \"awayScore\": " << match.getAwayScore() << ",\n";
    json << "      \"status\": \"" << Match::statusToString(match.getStatus()) << "\",\n";
    json << "      \"round\": " << match.getRound() << "\n";
    json << "    }";
    return json.str();
}

std::vector<Team> JSONDataStore::loadTeams() {
    std::vector<Team> teams;
    
    std::ifstream file(m_teamsFile);
    if (!file.is_open()) {
        return teams;
    }
    
    // 读取整个文件
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();
    
    // 简单JSON解析（查找对象）
    size_t pos = 0;
    while ((pos = content.find("\"id\":", pos)) != std::string::npos) {
        // 找到对象开始
        size_t objStart = content.rfind('{', pos);
        // 找到对应的结束括号
        int braceCount = 1;
        size_t objEnd = objStart + 1;
        while (objEnd < content.size() && braceCount > 0) {
            if (content[objEnd] == '{') braceCount++;
            else if (content[objEnd] == '}') braceCount--;
            objEnd++;
        }
        
        if (braceCount == 0) {
            std::string objJson = content.substr(objStart, objEnd - objStart);
            Team team = parseTeamJson(objJson);
            if (!team.getId().empty()) {
                teams.push_back(team);
            }
        }
        
        pos = objEnd;
    }
    
    return teams;
}

Team JSONDataStore::parseTeamJson(const std::string& json) const {
    Team team;
    
    // 简单提取字段值
    auto extractString = [&json](const std::string& key) -> std::string {
        std::string searchKey = "\"" + key + "\":";
        size_t pos = json.find(searchKey);
        if (pos == std::string::npos) return "";
        
        pos += searchKey.length();
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '"')) pos++;
        if (json[pos - 1] != '"') return "";
        
        size_t endPos = json.find('"', pos);
        if (endPos == std::string::npos) return "";
        
        return json.substr(pos, endPos - pos);
    };
    
    team.setId(extractString("id"));
    team.setName(extractString("name"));
    team.setCoach(extractString("coach"));
    team.setLogoPath(extractString("logoPath"));
    
    // 解析球员数组（简化实现）
    size_t playersStart = json.find("\"players\":");
    if (playersStart != std::string::npos) {
        size_t arrayStart = json.find('[', playersStart);
        size_t arrayEnd = json.find(']', arrayStart);
        if (arrayStart != std::string::npos && arrayEnd != std::string::npos) {
            std::string playersJson = json.substr(arrayStart, arrayEnd - arrayStart + 1);
            
            size_t pos = 0;
            while ((pos = playersJson.find("\"name\":", pos)) != std::string::npos) {
                // 提取球员信息
                size_t pStart = playersJson.rfind('{', pos);
                size_t pEnd = playersJson.find('}', pos);
                if (pStart != std::string::npos && pEnd != std::string::npos) {
                    std::string playerJson = playersJson.substr(pStart, pEnd - pStart + 1);
                    
                    auto extractPlayerString = [&playerJson](const std::string& key) -> std::string {
                        std::string searchKey = "\"" + key + "\":";
                        size_t p = playerJson.find(searchKey);
                        if (p == std::string::npos) return "";
                        p += searchKey.length();
                        while (p < playerJson.size() && (playerJson[p] == ' ' || playerJson[p] == '"')) p++;
                        if (playerJson[p - 1] != '"') return "";
                        size_t e = playerJson.find('"', p);
                        return e != std::string::npos ? playerJson.substr(p, e - p) : "";
                    };
                    
                    auto extractPlayerInt = [&playerJson](const std::string& key) -> int {
                        std::string searchKey = "\"" + key + "\":";
                        size_t p = playerJson.find(searchKey);
                        if (p == std::string::npos) return 0;
                        p += searchKey.length();
                        while (p < playerJson.size() && playerJson[p] == ' ') p++;
                        size_t e = p;
                        while (e < playerJson.size() && (isdigit(playerJson[e]) || playerJson[e] == '-')) e++;
                        try {
                            return std::stoi(playerJson.substr(p, e - p));
                        } catch (...) {
                            return 0;
                        }
                    };
                    
                    std::string name = extractPlayerString("name");
                    int number = extractPlayerInt("number");
                    std::string position = extractPlayerString("position");
                    
                    if (!name.empty()) {
                        team.addPlayer(Player(name, number, position));
                    }
                }
                pos = pEnd;
            }
        }
    }
    
    return team;
}

bool JSONDataStore::saveTeams(const std::vector<Team>& teams) {
    std::ofstream file(m_teamsFile);
    if (!file.is_open()) {
        return false;
    }
    
    file << "{\n";
    file << "  \"teams\": [\n";
    
    for (size_t i = 0; i < teams.size(); ++i) {
        file << teamToJson(teams[i]);
        if (i < teams.size() - 1) file << ",";
        file << "\n";
    }
    
    file << "  ]\n";
    file << "}\n";
    
    file.close();
    return true;
}

std::vector<Match> JSONDataStore::loadMatches() {
    std::vector<Match> matches;
    
    std::ifstream file(m_matchesFile);
    if (!file.is_open()) {
        return matches;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();
    
    size_t pos = 0;
    while ((pos = content.find("\"id\":", pos)) != std::string::npos) {
        size_t objStart = content.rfind('{', pos);
        int braceCount = 1;
        size_t objEnd = objStart + 1;
        while (objEnd < content.size() && braceCount > 0) {
            if (content[objEnd] == '{') braceCount++;
            else if (content[objEnd] == '}') braceCount--;
            objEnd++;
        }
        
        if (braceCount == 0) {
            std::string objJson = content.substr(objStart, objEnd - objStart);
            Match match = parseMatchJson(objJson);
            if (!match.getId().empty()) {
                matches.push_back(match);
            }
        }
        
        pos = objEnd;
    }
    
    return matches;
}

Match JSONDataStore::parseMatchJson(const std::string& json) const {
    Match match;
    
    auto extractString = [&json](const std::string& key) -> std::string {
        std::string searchKey = "\"" + key + "\":";
        size_t pos = json.find(searchKey);
        if (pos == std::string::npos) return "";
        pos += searchKey.length();
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '"')) pos++;
        if (json[pos - 1] != '"') return "";
        size_t endPos = json.find('"', pos);
        return endPos != std::string::npos ? json.substr(pos, endPos - pos) : "";
    };
    
    auto extractInt = [&json](const std::string& key) -> int {
        std::string searchKey = "\"" + key + "\":";
        size_t pos = json.find(searchKey);
        if (pos == std::string::npos) return 0;
        pos += searchKey.length();
        while (pos < json.size() && json[pos] == ' ') pos++;
        size_t endPos = pos;
        while (endPos < json.size() && (isdigit(json[endPos]) || json[endPos] == '-')) endPos++;
        try {
            return std::stoi(json.substr(pos, endPos - pos));
        } catch (...) {
            return 0;
        }
    };
    
    match.setId(extractString("id"));
    match.setHomeTeamId(extractString("homeTeamId"));
    match.setAwayTeamId(extractString("awayTeamId"));
    match.setDate(extractString("date"));
    match.setVenue(extractString("venue"));
    match.setHomeScore(extractInt("homeScore"));
    match.setAwayScore(extractInt("awayScore"));
    match.setStatus(Match::stringToStatus(extractString("status")));
    match.setRound(extractInt("round"));
    
    return match;
}

bool JSONDataStore::saveMatches(const std::vector<Match>& matches) {
    std::ofstream file(m_matchesFile);
    if (!file.is_open()) {
        return false;
    }
    
    file << "{\n";
    file << "  \"matches\": [\n";
    
    for (size_t i = 0; i < matches.size(); ++i) {
        file << matchToJson(matches[i]);
        if (i < matches.size() - 1) file << ",";
        file << "\n";
    }
    
    file << "  ]\n";
    file << "}\n";
    
    file.close();
    return true;
}

// ==================== DataStoreFactory 实现 ====================

std::unique_ptr<IDataStore> DataStoreFactory::create(StorageType type, 
                                                      const std::string& dataDir) {
    switch (type) {
        case StorageType::CSV:
            return std::make_unique<CSVDataStore>(dataDir);
        case StorageType::JSON:
            return std::make_unique<JSONDataStore>(dataDir);
        case StorageType::MEMORY:
            return std::make_unique<MemoryDataStore>();
        default:
            return std::make_unique<CSVDataStore>(dataDir);
    }
}

std::unique_ptr<IDataStore> DataStoreFactory::createByName(const std::string& typeName,
                                                            const std::string& dataDir) {
    std::string lower = typeName;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    
    if (lower == "csv") {
        return create(StorageType::CSV, dataDir);
    } else if (lower == "json") {
        return create(StorageType::JSON, dataDir);
    } else if (lower == "memory") {
        return create(StorageType::MEMORY, dataDir);
    }
    
    // 默认使用CSV
    return create(StorageType::CSV, dataDir);
}
