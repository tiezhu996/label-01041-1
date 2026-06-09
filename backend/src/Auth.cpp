/**
 * @file Auth.cpp
 * @brief 用户认证和权限管理实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/Auth.h"
#include <sstream>
#include <fstream>
#include <random>
#include <iomanip>
#include <algorithm>

// ==================== SimpleAuthProvider 实现 ====================

SimpleAuthProvider::SimpleAuthProvider(int sessionTimeout)
    : m_sessionTimeout(sessionTimeout)
    , m_nextUserId(1)
{
}

std::string SimpleAuthProvider::hashPassword(const std::string& password) const {
    // 简单的哈希实现（实际生产中应使用bcrypt或argon2）
    // 这里使用简单的字符串变换 + 固定盐值
    std::string salt = "FLM2026_SALT_";
    std::string salted = salt + password + salt;
    
    unsigned int hash = 0;
    for (char c : salted) {
        hash = hash * 31 + static_cast<unsigned char>(c);
    }
    
    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << std::setw(8) << hash;
    return oss.str();
}

std::string SimpleAuthProvider::generateToken() const {
    static const char alphanum[] =
        "0123456789"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz";
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, sizeof(alphanum) - 2);
    
    std::string token;
    token.reserve(64);
    for (int i = 0; i < 64; ++i) {
        token += alphanum[dis(gen)];
    }
    
    return token;
}

std::string SimpleAuthProvider::generateUserId() {
    std::ostringstream oss;
    oss << "USER" << std::setfill('0') << std::setw(6) << m_nextUserId++;
    return oss.str();
}

std::string SimpleAuthProvider::getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

bool SimpleAuthProvider::roleHasPermission(UserRole role, Permission permission) {
    switch (role) {
        case UserRole::ADMIN:
            // 管理员拥有所有权限
            return true;
            
        case UserRole::EDITOR:
            // 编辑者可以读写数据，但不能管理用户
            return permission != Permission::MANAGE_USERS;
            
        case UserRole::GUEST:
            // 访客只能读取
            return permission == Permission::READ_TEAMS ||
                   permission == Permission::READ_MATCHES ||
                   permission == Permission::READ_STANDINGS;
            
        default:
            return false;
    }
}

bool SimpleAuthProvider::createUser(const std::string& username, const std::string& password,
                                   const std::string& email, UserRole role) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // 检查用户名是否已存在
    for (const auto& user : m_users) {
        if (user.username == username) {
            return false;
        }
    }
    
    User newUser;
    newUser.id = generateUserId();
    newUser.username = username;
    newUser.passwordHash = hashPassword(password);
    newUser.email = email;
    newUser.role = role;
    newUser.isActive = true;
    newUser.createdAt = getCurrentTimestamp();
    
    m_users.push_back(newUser);
    return true;
}

bool SimpleAuthProvider::deleteUser(const std::string& userId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = std::find_if(m_users.begin(), m_users.end(),
        [&userId](const User& u) { return u.id == userId; });
    
    if (it != m_users.end()) {
        m_users.erase(it);
        
        // 删除该用户的所有会话
        auto sessionIt = m_sessions.begin();
        while (sessionIt != m_sessions.end()) {
            if (sessionIt->second.userId == userId) {
                sessionIt = m_sessions.erase(sessionIt);
            } else {
                ++sessionIt;
            }
        }
        
        return true;
    }
    
    return false;
}

bool SimpleAuthProvider::updateUser(const User& user) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    for (auto& u : m_users) {
        if (u.id == user.id) {
            u.username = user.username;
            u.email = user.email;
            u.role = user.role;
            u.isActive = user.isActive;
            return true;
        }
    }
    
    return false;
}

User* SimpleAuthProvider::findUserByUsername(const std::string& username) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    for (auto& user : m_users) {
        if (user.username == username) {
            return &user;
        }
    }
    
    return nullptr;
}

User* SimpleAuthProvider::findUserById(const std::string& userId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    for (auto& user : m_users) {
        if (user.id == userId) {
            return &user;
        }
    }
    
    return nullptr;
}

std::vector<User> SimpleAuthProvider::getAllUsers() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_users;
}

std::string SimpleAuthProvider::login(const std::string& username, const std::string& password,
                                      const std::string& ipAddress) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // 查找用户
    User* user = nullptr;
    for (auto& u : m_users) {
        if (u.username == username) {
            user = &u;
            break;
        }
    }
    
    if (!user) {
        return "";  // 用户不存在
    }
    
    // 验证密码
    if (user->passwordHash != hashPassword(password)) {
        return "";  // 密码错误
    }
    
    // 检查用户状态
    if (!user->isActive) {
        return "";  // 用户已禁用
    }
    
    // 创建会话
    Session session;
    session.token = generateToken();
    session.userId = user->id;
    session.createdAt = std::chrono::system_clock::now();
    session.expiresAt = session.createdAt + std::chrono::seconds(m_sessionTimeout);
    session.ipAddress = ipAddress;
    
    m_sessions[session.token] = session;
    
    // 更新最后登录时间
    user->lastLoginAt = getCurrentTimestamp();
    
    return session.token;
}

bool SimpleAuthProvider::logout(const std::string& token) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_sessions.find(token);
    if (it != m_sessions.end()) {
        m_sessions.erase(it);
        return true;
    }
    
    return false;
}

bool SimpleAuthProvider::validateToken(const std::string& token) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_sessions.find(token);
    if (it == m_sessions.end()) {
        return false;
    }
    
    if (it->second.isExpired()) {
        m_sessions.erase(it);
        return false;
    }
    
    return true;
}

User* SimpleAuthProvider::getUserByToken(const std::string& token) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_sessions.find(token);
    if (it == m_sessions.end() || it->second.isExpired()) {
        return nullptr;
    }
    
    for (auto& user : m_users) {
        if (user.id == it->second.userId) {
            return &user;
        }
    }
    
    return nullptr;
}

bool SimpleAuthProvider::hasPermission(const std::string& token, Permission permission) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_sessions.find(token);
    if (it == m_sessions.end() || it->second.isExpired()) {
        return false;
    }
    
    for (const auto& user : m_users) {
        if (user.id == it->second.userId) {
            return roleHasPermission(user.role, permission);
        }
    }
    
    return false;
}

bool SimpleAuthProvider::hasRole(const std::string& token, UserRole role) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_sessions.find(token);
    if (it == m_sessions.end() || it->second.isExpired()) {
        return false;
    }
    
    for (const auto& user : m_users) {
        if (user.id == it->second.userId) {
            return user.role >= role;
        }
    }
    
    return false;
}

bool SimpleAuthProvider::changePassword(const std::string& userId, const std::string& oldPassword,
                                        const std::string& newPassword) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    for (auto& user : m_users) {
        if (user.id == userId) {
            if (user.passwordHash != hashPassword(oldPassword)) {
                return false;  // 旧密码错误
            }
            
            user.passwordHash = hashPassword(newPassword);
            return true;
        }
    }
    
    return false;
}

bool SimpleAuthProvider::loadFromFile(const std::string& filename) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    m_users.clear();
    
    std::string line;
    bool isHeader = true;
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            isHeader = false;
            continue;
        }
        
        std::stringstream ss(line);
        std::string id, username, passwordHash, email, roleStr, isActiveStr, createdAt, lastLoginAt;
        
        std::getline(ss, id, ',');
        std::getline(ss, username, ',');
        std::getline(ss, passwordHash, ',');
        std::getline(ss, email, ',');
        std::getline(ss, roleStr, ',');
        std::getline(ss, isActiveStr, ',');
        std::getline(ss, createdAt, ',');
        std::getline(ss, lastLoginAt, ',');
        
        User user;
        user.id = id;
        user.username = username;
        user.passwordHash = passwordHash;
        user.email = email;
        user.role = stringToRole(roleStr);
        user.isActive = (isActiveStr == "1" || isActiveStr == "true");
        user.createdAt = createdAt;
        user.lastLoginAt = lastLoginAt;
        
        m_users.push_back(user);
        
        // 更新nextUserId
        if (id.substr(0, 4) == "USER") {
            try {
                int num = std::stoi(id.substr(4));
                if (num >= m_nextUserId) {
                    m_nextUserId = num + 1;
                }
            } catch (...) {}
        }
    }
    
    file.close();
    return true;
}

bool SimpleAuthProvider::saveToFile(const std::string& filename) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    file << "id,username,password_hash,email,role,is_active,created_at,last_login_at\n";
    
    for (const auto& user : m_users) {
        file << user.id << ","
             << user.username << ","
             << user.passwordHash << ","
             << user.email << ","
             << roleToString(user.role) << ","
             << (user.isActive ? "1" : "0") << ","
             << user.createdAt << ","
             << user.lastLoginAt << "\n";
    }
    
    file.close();
    return true;
}

void SimpleAuthProvider::initDefaultUsers() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // 检查是否已有用户
    if (!m_users.empty()) {
        return;
    }
    
    // 创建默认管理员
    User admin;
    admin.id = generateUserId();
    admin.username = "admin";
    admin.passwordHash = hashPassword("admin123");
    admin.email = "admin@example.com";
    admin.role = UserRole::ADMIN;
    admin.isActive = true;
    admin.createdAt = getCurrentTimestamp();
    m_users.push_back(admin);
}

size_t SimpleAuthProvider::getActiveSessionCount() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    size_t count = 0;
    auto now = std::chrono::system_clock::now();
    
    for (const auto& pair : m_sessions) {
        if (pair.second.expiresAt > now) {
            ++count;
        }
    }
    
    return count;
}

void SimpleAuthProvider::cleanupExpiredSessions() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto now = std::chrono::system_clock::now();
    auto it = m_sessions.begin();
    
    while (it != m_sessions.end()) {
        if (it->second.expiresAt <= now) {
            it = m_sessions.erase(it);
        } else {
            ++it;
        }
    }
}

// ==================== AuthMiddleware 实现 ====================

AuthMiddleware::AuthMiddleware(IAuthProvider* authProvider)
    : m_authProvider(authProvider)
{
}

std::string AuthMiddleware::extractToken(const std::string& authHeader) const {
    // 支持两种格式：
    // 1. Bearer <token>
    // 2. Token <token>
    
    if (authHeader.empty()) {
        return "";
    }
    
    if (authHeader.substr(0, 7) == "Bearer ") {
        return authHeader.substr(7);
    }
    
    if (authHeader.substr(0, 6) == "Token ") {
        return authHeader.substr(6);
    }
    
    // 直接返回token
    return authHeader;
}

bool AuthMiddleware::authorize(const std::string& token, Permission permission) const {
    if (!m_authProvider) {
        return false;
    }
    
    return m_authProvider->hasPermission(token, permission);
}

User* AuthMiddleware::getCurrentUser(const std::string& token) const {
    if (!m_authProvider) {
        return nullptr;
    }
    
    return m_authProvider->getUserByToken(token);
}

bool AuthMiddleware::isPublicEndpoint(const std::string& path, const std::string& method) const {
    // 公开的API端点（不需要认证）
    
    // 首页
    if (path == "/" && method == "GET") {
        return true;
    }
    
    // 登录API
    if (path == "/api/auth/login" && method == "POST") {
        return true;
    }
    
    // 所有GET请求的数据查询（只读）
    if (method == "GET") {
        if (path == "/api/teams" ||
            path.find("/api/teams/") == 0 ||
            path == "/api/matches" ||
            path.find("/api/matches/") == 0 ||
            path == "/api/standings" ||
            path == "/api/stats") {
            return true;
        }
    }
    
    return false;
}
