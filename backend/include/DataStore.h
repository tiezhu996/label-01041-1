/**
 * @file DataStore.h
 * @brief 数据存储抽象层
 * @author Football League Manager
 * @date 2026
 * 
 * 定义数据存储的抽象接口，支持多种存储后端：
 * - CSV文件存储（默认）
 * - JSON文件存储
 * - 内存存储（测试用）
 * - 可扩展支持数据库存储
 */

#ifndef DATASTORE_H
#define DATASTORE_H

#include <string>
#include <vector>
#include <memory>
#include <functional>

#include "Team.h"
#include "Match.h"

/**
 * @enum StorageType
 * @brief 存储类型枚举
 */
enum class StorageType {
    CSV,        ///< CSV文件存储
    JSON,       ///< JSON文件存储
    MEMORY,     ///< 内存存储（测试用）
    // 未来可扩展：
    // SQLITE,  ///< SQLite数据库
    // MYSQL,   ///< MySQL数据库
    // MONGODB  ///< MongoDB数据库
};

/**
 * @class IDataStore
 * @brief 数据存储抽象接口
 * 
 * 定义了数据持久化的标准接口，所有存储后端必须实现这些方法。
 * 使用接口隔离原则，便于切换不同的存储实现。
 */
class IDataStore {
public:
    virtual ~IDataStore() = default;
    
    // ==================== 球队操作 ====================
    
    /**
     * @brief 加载所有球队
     * @return 球队列表
     */
    virtual std::vector<Team> loadTeams() = 0;
    
    /**
     * @brief 保存所有球队
     * @param teams 球队列表
     * @return 是否成功
     */
    virtual bool saveTeams(const std::vector<Team>& teams) = 0;
    
    // ==================== 比赛操作 ====================
    
    /**
     * @brief 加载所有比赛
     * @return 比赛列表
     */
    virtual std::vector<Match> loadMatches() = 0;
    
    /**
     * @brief 保存所有比赛
     * @param matches 比赛列表
     * @return 是否成功
     */
    virtual bool saveMatches(const std::vector<Match>& matches) = 0;
    
    // ==================== 存储信息 ====================
    
    /**
     * @brief 获取存储类型
     * @return 存储类型
     */
    virtual StorageType getType() const = 0;
    
    /**
     * @brief 获取存储类型名称
     * @return 类型名称字符串
     */
    virtual std::string getTypeName() const = 0;
    
    /**
     * @brief 检查存储是否可用
     * @return 是否可用
     */
    virtual bool isAvailable() const = 0;
};

/**
 * @class CSVDataStore
 * @brief CSV文件存储实现
 * 
 * 使用CSV文件作为数据存储后端，适合小型应用。
 */
class CSVDataStore : public IDataStore {
public:
    /**
     * @brief 构造函数
     * @param dataDir 数据目录路径
     */
    explicit CSVDataStore(const std::string& dataDir = "data/");
    
    // IDataStore 接口实现
    std::vector<Team> loadTeams() override;
    bool saveTeams(const std::vector<Team>& teams) override;
    std::vector<Match> loadMatches() override;
    bool saveMatches(const std::vector<Match>& matches) override;
    StorageType getType() const override { return StorageType::CSV; }
    std::string getTypeName() const override { return "CSV"; }
    bool isAvailable() const override;

private:
    std::string m_dataDir;
    std::string m_teamsFile;
    std::string m_playersFile;
    std::string m_matchesFile;
};

/**
 * @class JSONDataStore
 * @brief JSON文件存储实现
 * 
 * 使用JSON文件作为数据存储后端，可读性更好。
 */
class JSONDataStore : public IDataStore {
public:
    /**
     * @brief 构造函数
     * @param dataDir 数据目录路径
     */
    explicit JSONDataStore(const std::string& dataDir = "data/");
    
    // IDataStore 接口实现
    std::vector<Team> loadTeams() override;
    bool saveTeams(const std::vector<Team>& teams) override;
    std::vector<Match> loadMatches() override;
    bool saveMatches(const std::vector<Match>& matches) override;
    StorageType getType() const override { return StorageType::JSON; }
    std::string getTypeName() const override { return "JSON"; }
    bool isAvailable() const override;

private:
    std::string m_dataDir;
    std::string m_teamsFile;
    std::string m_matchesFile;
    
    // JSON解析辅助方法
    std::string teamToJson(const Team& team) const;
    std::string matchToJson(const Match& match) const;
    Team parseTeamJson(const std::string& json) const;
    Match parseMatchJson(const std::string& json) const;
};

/**
 * @class MemoryDataStore
 * @brief 内存存储实现（测试用）
 * 
 * 数据仅保存在内存中，不持久化。适合单元测试。
 */
class MemoryDataStore : public IDataStore {
public:
    MemoryDataStore() = default;
    
    // IDataStore 接口实现
    std::vector<Team> loadTeams() override { return m_teams; }
    bool saveTeams(const std::vector<Team>& teams) override { m_teams = teams; return true; }
    std::vector<Match> loadMatches() override { return m_matches; }
    bool saveMatches(const std::vector<Match>& matches) override { m_matches = matches; return true; }
    StorageType getType() const override { return StorageType::MEMORY; }
    std::string getTypeName() const override { return "Memory"; }
    bool isAvailable() const override { return true; }
    
    // 清空数据（测试用）
    void clear() { m_teams.clear(); m_matches.clear(); }

private:
    std::vector<Team> m_teams;
    std::vector<Match> m_matches;
};

/**
 * @class DataStoreFactory
 * @brief 数据存储工厂
 * 
 * 使用工厂模式创建不同类型的数据存储实例。
 */
class DataStoreFactory {
public:
    /**
     * @brief 创建数据存储实例
     * @param type 存储类型
     * @param dataDir 数据目录
     * @return 数据存储实例的智能指针
     */
    static std::unique_ptr<IDataStore> create(StorageType type, 
                                               const std::string& dataDir = "data/");
    
    /**
     * @brief 根据字符串创建数据存储实例
     * @param typeName 类型名称（"csv", "json", "memory"）
     * @param dataDir 数据目录
     * @return 数据存储实例的智能指针
     */
    static std::unique_ptr<IDataStore> createByName(const std::string& typeName,
                                                     const std::string& dataDir = "data/");
};

#endif // DATASTORE_H
