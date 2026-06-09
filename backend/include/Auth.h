/**
 * @file Auth.h
 * @brief 用户认证和权限管理
 * @author Football League Manager
 * @date 2026
 * 
 * 提供用户认证和权限控制功能：
 * - 用户管理（创建、验证、删除）
 * - 会话管理（登录、登出、token验证）
 * - 权限控制（管理员、编辑者、访客）
 */

#ifndef AUTH_H
#define AUTH_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <mutex>

/**
 * @enum UserRole
 * @brief 用户角色枚举
 */
enum class UserRole {
    GUEST,      ///< 访客：只读权限
    EDITOR,     ///< 编辑者：可编辑数据
    ADMIN       ///< 管理员：完全权限
};

/**
 * @enum Permission
 * @brief 权限枚举
 */
enum class Permission {
    READ_TEAMS,         ///< 读取球队信息
    WRITE_TEAMS,        ///< 修改球队信息
    READ_MATCHES,       ///< 读取比赛信息
    WRITE_MATCHES,      ///< 修改比赛信息
    READ_STANDINGS,     ///< 读取积分榜
    MANAGE_USERS        ///< 管理用户（仅管理员）
};

/**
 * @struct User
 * @brief 用户信息结构
 */
struct User {
    std::string id;                 ///< 用户ID
    std::string username;           ///< 用户名
    std::string passwordHash;       ///< 密码哈希
    std::string email;              ///< 邮箱
    UserRole role;                  ///< 用户角色
    bool isActive;                  ///< 是否激活
    std::string createdAt;          ///< 创建时间
    std::string lastLoginAt;        ///< 最后登录时间
    
    User() : role(UserRole::GUEST), isActive(true) {}
};

/**
 * @struct Session
 * @brief 会话信息结构
 */
struct Session {
    std::string token;              ///< 会话token
    std::string userId;             ///< 用户ID
    std::chrono::system_clock::time_point createdAt;    ///< 创建时间
    std::chrono::system_clock::time_point expiresAt;    ///< 过期时间
    std::string ipAddress;          ///< IP地址
    
    bool isExpired() const {
        return std::chrono::system_clock::now() > expiresAt;
    }
};

/**
 * @class IAuthProvider
 * @brief 认证提供者接口
 * 
 * 定义认证和授权的标准接口。
 */
class IAuthProvider {
public:
    virtual ~IAuthProvider() = default;
    
    // 用户管理
    virtual bool createUser(const std::string& username, const std::string& password,
                           const std::string& email, UserRole role) = 0;
    virtual bool deleteUser(const std::string& userId) = 0;
    virtual bool updateUser(const User& user) = 0;
    virtual User* findUserByUsername(const std::string& username) = 0;
    virtual User* findUserById(const std::string& userId) = 0;
    virtual std::vector<User> getAllUsers() = 0;
    
    // 认证
    virtual std::string login(const std::string& username, const std::string& password,
                             const std::string& ipAddress = "") = 0;
    virtual bool logout(const std::string& token) = 0;
    virtual bool validateToken(const std::string& token) = 0;
    virtual User* getUserByToken(const std::string& token) = 0;
    
    // 授权
    virtual bool hasPermission(const std::string& token, Permission permission) = 0;
    virtual bool hasRole(const std::string& token, UserRole role) = 0;
    
    // 密码管理
    virtual bool changePassword(const std::string& userId, const std::string& oldPassword,
                               const std::string& newPassword) = 0;
};

/**
 * @class SimpleAuthProvider
 * @brief 简单的内存认证实现
 * 
 * 适用于单机部署的简单场景。
 * 用户数据保存在内存中，可持久化到文件。
 */
class SimpleAuthProvider : public IAuthProvider {
public:
    /**
     * @brief 构造函数
     * @param sessionTimeout 会话超时时间（秒），默认1小时
     */
    explicit SimpleAuthProvider(int sessionTimeout = 3600);
    
    // IAuthProvider 接口实现
    bool createUser(const std::string& username, const std::string& password,
                   const std::string& email, UserRole role) override;
    bool deleteUser(const std::string& userId) override;
    bool updateUser(const User& user) override;
    User* findUserByUsername(const std::string& username) override;
    User* findUserById(const std::string& userId) override;
    std::vector<User> getAllUsers() override;
    
    std::string login(const std::string& username, const std::string& password,
                     const std::string& ipAddress = "") override;
    bool logout(const std::string& token) override;
    bool validateToken(const std::string& token) override;
    User* getUserByToken(const std::string& token) override;
    
    bool hasPermission(const std::string& token, Permission permission) override;
    bool hasRole(const std::string& token, UserRole role) override;
    
    bool changePassword(const std::string& userId, const std::string& oldPassword,
                       const std::string& newPassword) override;
    
    // 持久化
    bool loadFromFile(const std::string& filename);
    bool saveToFile(const std::string& filename) const;
    
    // 初始化默认用户
    void initDefaultUsers();
    
    // 获取活跃会话数
    size_t getActiveSessionCount() const;
    
    // 清理过期会话
    void cleanupExpiredSessions();

private:
    std::vector<User> m_users;
    std::map<std::string, Session> m_sessions;
    int m_sessionTimeout;  // 秒
    mutable std::mutex m_mutex;
    int m_nextUserId;
    
    // 辅助方法
    std::string hashPassword(const std::string& password) const;
    std::string generateToken() const;
    std::string generateUserId();
    std::string getCurrentTimestamp() const;
    
    // 检查权限映射
    static bool roleHasPermission(UserRole role, Permission permission);
};

/**
 * @class AuthMiddleware
 * @brief 认证中间件
 * 
 * 用于在HTTP请求中提取和验证认证信息。
 */
class AuthMiddleware {
public:
    /**
     * @brief 构造函数
     * @param authProvider 认证提供者
     */
    explicit AuthMiddleware(IAuthProvider* authProvider);
    
    /**
     * @brief 从HTTP头中提取token
     * @param authHeader Authorization头内容
     * @return token字符串，如果无效返回空
     */
    std::string extractToken(const std::string& authHeader) const;
    
    /**
     * @brief 验证请求是否有权限
     * @param token 认证token
     * @param permission 所需权限
     * @return 是否有权限
     */
    bool authorize(const std::string& token, Permission permission) const;
    
    /**
     * @brief 获取当前用户
     * @param token 认证token
     * @return 用户指针，如果无效返回nullptr
     */
    User* getCurrentUser(const std::string& token) const;
    
    /**
     * @brief 检查是否为公开API（不需要认证）
     * @param path API路径
     * @param method HTTP方法
     * @return 是否为公开API
     */
    bool isPublicEndpoint(const std::string& path, const std::string& method) const;

private:
    IAuthProvider* m_authProvider;
};

// ==================== 辅助函数 ====================

/**
 * @brief 角色转字符串
 */
inline std::string roleToString(UserRole role) {
    switch (role) {
        case UserRole::GUEST: return "guest";
        case UserRole::EDITOR: return "editor";
        case UserRole::ADMIN: return "admin";
        default: return "unknown";
    }
}

/**
 * @brief 字符串转角色
 */
inline UserRole stringToRole(const std::string& str) {
    if (str == "admin") return UserRole::ADMIN;
    if (str == "editor") return UserRole::EDITOR;
    return UserRole::GUEST;
}

/**
 * @brief 权限转字符串
 */
inline std::string permissionToString(Permission perm) {
    switch (perm) {
        case Permission::READ_TEAMS: return "read_teams";
        case Permission::WRITE_TEAMS: return "write_teams";
        case Permission::READ_MATCHES: return "read_matches";
        case Permission::WRITE_MATCHES: return "write_matches";
        case Permission::READ_STANDINGS: return "read_standings";
        case Permission::MANAGE_USERS: return "manage_users";
        default: return "unknown";
    }
}

#endif // AUTH_H
