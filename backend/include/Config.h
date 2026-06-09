/**
 * @file Config.h
 * @brief 系统配置常量和配置管理
 * @author Football League Manager
 * @date 2026
 * 
 * 本文件定义了系统中使用的所有配置常量，
 * 避免硬编码，提高代码的可维护性和可配置性。
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <string>

/**
 * @namespace Config
 * @brief 系统配置命名空间
 */
namespace Config {

    // ==================== 服务器配置 ====================
    
    /**
     * @brief 默认服务器端口号
     * @note 可通过命令行参数覆盖
     */
    constexpr int DEFAULT_PORT = 8080;
    
    /**
     * @brief 最大并发连接数
     */
    constexpr int MAX_CONNECTIONS = 100;
    
    /**
     * @brief HTTP请求缓冲区大小
     */
    constexpr int REQUEST_BUFFER_SIZE = 8192;
    
    /**
     * @brief 连接超时时间（秒）
     */
    constexpr int CONNECTION_TIMEOUT = 30;

    // ==================== 数据文件路径 ====================
    
    /**
     * @brief 数据目录路径
     */
    const std::string DATA_DIR = "data/";
    
    /**
     * @brief 球队数据文件名
     */
    const std::string TEAMS_FILE = "teams.csv";
    
    /**
     * @brief 球员数据文件名
     */
    const std::string PLAYERS_FILE = "players.csv";
    
    /**
     * @brief 比赛数据文件名
     */
    const std::string MATCHES_FILE = "matches.csv";
    
    /**
     * @brief 获取球队数据完整路径
     * @return 球队CSV文件的完整路径
     */
    inline std::string getTeamsPath() {
        return DATA_DIR + TEAMS_FILE;
    }
    
    /**
     * @brief 获取球员数据完整路径
     * @return 球员CSV文件的完整路径
     */
    inline std::string getPlayersPath() {
        return DATA_DIR + PLAYERS_FILE;
    }
    
    /**
     * @brief 获取比赛数据完整路径
     * @return 比赛CSV文件的完整路径
     */
    inline std::string getMatchesPath() {
        return DATA_DIR + MATCHES_FILE;
    }

    // ==================== 积分规则配置 ====================
    
    /**
     * @brief 胜利获得的积分
     */
    constexpr int POINTS_WIN = 3;
    
    /**
     * @brief 平局获得的积分
     */
    constexpr int POINTS_DRAW = 1;
    
    /**
     * @brief 失败获得的积分
     */
    constexpr int POINTS_LOSS = 0;

    // ==================== 联赛配置 ====================
    
    /**
     * @brief 默认联赛名称
     */
    const std::string DEFAULT_LEAGUE_NAME = "中超联赛";
    
    /**
     * @brief 默认赛季
     */
    const std::string DEFAULT_SEASON = "2025-2026";
    
    /**
     * @brief 显示的最近战绩场次数
     */
    constexpr int RECENT_FORM_COUNT = 5;

    // ==================== 球队配置 ====================
    
    /**
     * @brief 球队ID前缀
     */
    const std::string TEAM_ID_PREFIX = "T";
    
    /**
     * @brief 球队ID数字位数
     */
    constexpr int TEAM_ID_DIGITS = 3;

    // ==================== 比赛配置 ====================
    
    /**
     * @brief 比赛ID前缀
     */
    const std::string MATCH_ID_PREFIX = "M";
    
    /**
     * @brief 比赛ID数字位数
     */
    constexpr int MATCH_ID_DIGITS = 3;
    
    /**
     * @brief 默认比赛场地
     */
    const std::string DEFAULT_VENUE = "主场";

    // ==================== 球员配置 ====================
    
    /**
     * @brief 最小球衣号码
     */
    constexpr int MIN_PLAYER_NUMBER = 1;
    
    /**
     * @brief 最大球衣号码
     */
    constexpr int MAX_PLAYER_NUMBER = 99;
    
    /**
     * @brief 球员位置列表
     */
    const std::string POSITIONS[] = {"门将", "后卫", "中场", "前锋"};

    // ==================== API路径配置 ====================
    
    /**
     * @brief API基础路径
     */
    const std::string API_BASE = "/api";
    
    /**
     * @brief 球队API路径
     */
    const std::string API_TEAMS = "/api/teams";
    
    /**
     * @brief 比赛API路径
     */
    const std::string API_MATCHES = "/api/matches";
    
    /**
     * @brief 积分榜API路径
     */
    const std::string API_STANDINGS = "/api/standings";
    
    /**
     * @brief 统计API路径
     */
    const std::string API_STATS = "/api/stats";

    // ==================== HTTP配置 ====================
    
    /**
     * @brief HTTP版本
     */
    const std::string HTTP_VERSION = "HTTP/1.1";
    
    /**
     * @brief 默认Content-Type
     */
    const std::string CONTENT_TYPE_JSON = "application/json; charset=utf-8";
    
    /**
     * @brief HTML Content-Type
     */
    const std::string CONTENT_TYPE_HTML = "text/html; charset=utf-8";

} // namespace Config

#endif // CONFIG_H
