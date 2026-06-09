/**
 * @file WebServer.h
 * @brief HTTP Web服务器类定义
 * @author Football League Manager
 * @date 2026
 * 
 * 实现了一个支持并发的HTTP Web服务器：
 * - 线程池处理并发请求
 * - RESTful API接口
 * - 静态HTML页面服务
 */

#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <string>
#include <map>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <memory>
#include <netinet/in.h>

#include "TeamManager.h"
#include "MatchManager.h"
#include "LeagueTable.h"
#include "ThreadPool.h"
#include "Auth.h"

/**
 * @struct HttpRequest
 * @brief HTTP请求结构
 */
struct HttpRequest {
    std::string method;
    std::string path;
    std::string query;
    std::map<std::string, std::string> headers;
    std::string body;
    std::map<std::string, std::string> params;
};

/**
 * @struct HttpResponse
 * @brief HTTP响应结构
 */
struct HttpResponse {
    int statusCode;
    std::string statusText;
    std::map<std::string, std::string> headers;
    std::string body;
    
    HttpResponse() : statusCode(200), statusText("OK") {
        headers["Content-Type"] = "application/json; charset=utf-8";
        headers["Access-Control-Allow-Origin"] = "*";
        headers["Access-Control-Allow-Methods"] = "GET, POST, PUT, DELETE, OPTIONS";
        headers["Access-Control-Allow-Headers"] = "Content-Type";
    }
    
    void setJson(const std::string& json) {
        body = json;
        headers["Content-Type"] = "application/json; charset=utf-8";
    }
    
    void setHtml(const std::string& html) {
        body = html;
        headers["Content-Type"] = "text/html; charset=utf-8";
    }
    
    void setStatus(int code, const std::string& text) {
        statusCode = code;
        statusText = text;
    }
};

/**
 * @class WebServer
 * @brief 支持并发的HTTP Web服务器
 * 
 * 特性：
 * - 线程池处理并发请求（默认4个工作线程）
 * - 支持GET、POST、PUT、DELETE方法
 * - RESTful API接口
 * - 内嵌HTML前端页面
 * - 线程安全的数据访问
 * 
 * 使用示例：
 * @code
 * WebServer server(8080, 4);  // 端口8080，4个工作线程
 * server.setTeamManager(&teamMgr);
 * server.setMatchManager(&matchMgr);
 * server.start();
 * @endcode
 */
class WebServer {
public:
    /**
     * @brief 构造函数
     * @param port 监听端口，默认8080
     * @param threadCount 线程池大小，默认4
     */
    WebServer(int port = 8080, size_t threadCount = 4);
    ~WebServer();
    
    // 启动和停止服务器
    bool start();
    void stop();
    bool isRunning() const { return m_running; }
    
    // 设置数据管理器（线程安全）
    void setTeamManager(TeamManager* mgr) { m_teamManager = mgr; }
    void setMatchManager(MatchManager* mgr) { m_matchManager = mgr; }
    void setLeagueTable(LeagueTable* table) { m_leagueTable = table; }
    
    // 获取服务器信息
    int getPort() const { return m_port; }
    size_t getThreadCount() const { return m_threadCount; }
    size_t getPendingRequests() const;

private:
    // 处理连接
    void acceptConnections();
    void handleClient(int clientSocket);
    
    // 解析HTTP请求
    HttpRequest parseRequest(const std::string& rawRequest);
    std::string buildResponse(const HttpResponse& response);
    
    // 路由处理
    HttpResponse handleRequest(const HttpRequest& request);
    
    // API处理器
    HttpResponse handleIndex(const HttpRequest& request);
    HttpResponse handleGetTeams(const HttpRequest& request);
    HttpResponse handleGetTeam(const HttpRequest& request);
    HttpResponse handleAddTeam(const HttpRequest& request);
    HttpResponse handleUpdateTeam(const HttpRequest& request);
    HttpResponse handleDeleteTeam(const HttpRequest& request);
    HttpResponse handleGetMatches(const HttpRequest& request);
    HttpResponse handleGetMatch(const HttpRequest& request);
    HttpResponse handleAddMatch(const HttpRequest& request);
    HttpResponse handleUpdateMatch(const HttpRequest& request);
    HttpResponse handleDeleteMatch(const HttpRequest& request);
    HttpResponse handleRecordResult(const HttpRequest& request);
    HttpResponse handleGetStandings(const HttpRequest& request);
    HttpResponse handleGetStats(const HttpRequest& request);
    HttpResponse handleGenerateSchedule(const HttpRequest& request);
    HttpResponse handleAddPlayer(const HttpRequest& request);
    HttpResponse handleRemovePlayer(const HttpRequest& request);
    HttpResponse handleStaticFile(const HttpRequest& request);
    HttpResponse handleLogin(const HttpRequest& request);
    HttpResponse handleLogout(const HttpRequest& request);
    HttpResponse handleGetCurrentUser(const HttpRequest& request);
    
    // JSON辅助方法
    std::string teamToJson(const Team& team);
    std::string matchToJson(const Match& match);
    std::string standingToJson(const TeamStanding& standing);
    std::string parseJsonValue(const std::string& json, const std::string& key);
    
    // 服务器状态
    int m_port;
    size_t m_threadCount;
    int m_serverSocket;
    std::atomic<bool> m_running;
    std::thread m_acceptThread;
    
    // 线程池
    std::unique_ptr<ThreadPool> m_threadPool;
    
    // 数据访问互斥锁（保护共享数据）
    mutable std::mutex m_dataMutex;
    
    // 数据管理器
    TeamManager* m_teamManager;
    MatchManager* m_matchManager;
    LeagueTable* m_leagueTable;
    
    // 认证提供者
    std::unique_ptr<SimpleAuthProvider> m_authProvider;
};

#endif // WEBSERVER_H
