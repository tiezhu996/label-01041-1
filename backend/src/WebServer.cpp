/**
 * @file WebServer.cpp
 * @brief HTTP Web服务器类实现
 * @author Football League Manager
 * @date 2026
 * 
 * 实现了一个轻量级的HTTP Web服务器，提供：
 * - RESTful API接口
 * - 嵌入式前端Web界面
 * - JSON数据交换
 * 
 * @see WebServer.h 服务器类定义
 * @see Config.h 配置常量
 */

#include "../include/WebServer.h"
#include "../include/Config.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <algorithm>
#include <iomanip>

WebServer::WebServer(int port, size_t threadCount)
    : m_port(port)
    , m_threadCount(threadCount > 0 ? threadCount : 4)
    , m_serverSocket(-1)
    , m_running(false)
    , m_threadPool(nullptr)
    , m_teamManager(nullptr)
    , m_matchManager(nullptr)
    , m_leagueTable(nullptr)
    , m_authProvider(std::make_unique<SimpleAuthProvider>())
{
    // 初始化默认用户
    m_authProvider->initDefaultUsers();
}

WebServer::~WebServer() {
    stop();
}

size_t WebServer::getPendingRequests() const {
    if (m_threadPool) {
        return m_threadPool->getQueueSize();
    }
    return 0;
}

bool WebServer::start() {
    // 创建socket
    m_serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_serverSocket < 0) {
        std::cerr << "Error creating socket" << std::endl;
        return false;
    }
    
    // 设置socket选项
    int opt = 1;
    setsockopt(m_serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // 绑定地址
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(m_port);
    
    if (bind(m_serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Error binding to port " << m_port << std::endl;
        close(m_serverSocket);
        return false;
    }
    
    // 监听连接
    if (listen(m_serverSocket, 10) < 0) {
        std::cerr << "Error listening on socket" << std::endl;
        close(m_serverSocket);
        return false;
    }
    
    m_running = true;
    
    // 创建线程池
    m_threadPool = std::make_unique<ThreadPool>(m_threadCount);
    std::cout << "Thread pool created with " << m_threadCount << " workers" << std::endl;
    
    // 启动接受连接的线程
    m_acceptThread = std::thread(&WebServer::acceptConnections, this);
    
    std::cout << "Server started on port " << m_port << std::endl;
    return true;
}

void WebServer::stop() {
    m_running = false;
    
    // 先关闭socket，停止接受新连接
    if (m_serverSocket >= 0) {
        close(m_serverSocket);
        m_serverSocket = -1;
    }
    
    // 销毁线程池（会等待所有任务完成）
    if (m_threadPool) {
        m_threadPool.reset();
    }
    
    if (m_acceptThread.joinable()) {
        m_acceptThread.join();
    }
}

void WebServer::acceptConnections() {
    while (m_running) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        
        int clientSocket = accept(m_serverSocket, (struct sockaddr*)&clientAddr, &clientLen);
        if (clientSocket < 0) {
            if (m_running) {
                std::cerr << "Error accepting connection" << std::endl;
            }
            continue;
        }
        
        // 使用线程池异步处理客户端请求
        if (m_threadPool && m_threadPool->isRunning()) {
            m_threadPool->enqueue([this, clientSocket]() {
                handleClient(clientSocket);
            });
        } else {
            // 回退到同步处理
            handleClient(clientSocket);
        }
    }
}

void WebServer::handleClient(int clientSocket) {
    char buffer[8192];
    memset(buffer, 0, sizeof(buffer));
    
    ssize_t bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesRead <= 0) {
        close(clientSocket);
        return;
    }
    
    std::string rawRequest(buffer, bytesRead);
    HttpRequest request = parseRequest(rawRequest);
    HttpResponse response = handleRequest(request);
    
    std::string responseStr = buildResponse(response);
    send(clientSocket, responseStr.c_str(), responseStr.size(), 0);
    
    close(clientSocket);
}

HttpRequest WebServer::parseRequest(const std::string& rawRequest) {
    HttpRequest request;
    std::istringstream stream(rawRequest);
    std::string line;
    
    // 解析请求行
    if (std::getline(stream, line)) {
        std::istringstream requestLine(line);
        requestLine >> request.method >> request.path;
        
        // 解析查询参数
        size_t queryPos = request.path.find('?');
        if (queryPos != std::string::npos) {
            request.query = request.path.substr(queryPos + 1);
            request.path = request.path.substr(0, queryPos);
        }
    }
    
    // 解析头部
    while (std::getline(stream, line) && line != "\r" && !line.empty()) {
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string key = line.substr(0, colonPos);
            std::string value = line.substr(colonPos + 1);
            // 去除空白
            while (!value.empty() && (value[0] == ' ' || value[0] == '\t')) {
                value = value.substr(1);
            }
            while (!value.empty() && (value.back() == '\r' || value.back() == '\n')) {
                value.pop_back();
            }
            request.headers[key] = value;
        }
    }
    
    // 解析body
    size_t bodyPos = rawRequest.find("\r\n\r\n");
    if (bodyPos != std::string::npos) {
        request.body = rawRequest.substr(bodyPos + 4);
    }
    
    return request;
}

std::string WebServer::buildResponse(const HttpResponse& response) {
    std::ostringstream stream;
    
    stream << "HTTP/1.1 " << response.statusCode << " " << response.statusText << "\r\n";
    
    for (const auto& header : response.headers) {
        stream << header.first << ": " << header.second << "\r\n";
    }
    
    stream << "Content-Length: " << response.body.size() << "\r\n";
    stream << "\r\n";
    stream << response.body;
    
    return stream.str();
}

HttpResponse WebServer::handleRequest(const HttpRequest& request) {
    // CORS预检请求
    if (request.method == "OPTIONS") {
        HttpResponse response;
        response.setStatus(204, "No Content");
        return response;
    }
    
    // 路由
    if (request.path == "/" || request.path == "/index.html") {
        return handleIndex(request);
    }
    else if (request.path == "/api/teams") {
        if (request.method == "GET") return handleGetTeams(request);
        if (request.method == "POST") return handleAddTeam(request);
    }
    else if (request.path.find("/api/teams/") == 0) {
        // 检查是否是球员相关API
        if (request.path.find("/players") != std::string::npos) {
            if (request.method == "POST") return handleAddPlayer(request);
            if (request.method == "DELETE") return handleRemovePlayer(request);
        }
        if (request.method == "GET") return handleGetTeam(request);
        if (request.method == "PUT") return handleUpdateTeam(request);
        if (request.method == "DELETE") return handleDeleteTeam(request);
    }
    else if (request.path == "/api/matches") {
        if (request.method == "GET") return handleGetMatches(request);
        if (request.method == "POST") return handleAddMatch(request);
    }
    else if (request.path.find("/api/matches/") == 0) {
        if (request.path.find("/result") != std::string::npos) {
            return handleRecordResult(request);
        }
        if (request.method == "GET") return handleGetMatch(request);
        if (request.method == "PUT") return handleUpdateMatch(request);
        if (request.method == "DELETE") return handleDeleteMatch(request);
    }
    else if (request.path == "/api/standings") {
        return handleGetStandings(request);
    }
    else if (request.path == "/api/stats") {
        return handleGetStats(request);
    }
    else if (request.path == "/api/schedule/generate" && request.method == "POST") {
        return handleGenerateSchedule(request);
    }
    // 认证API
    else if (request.path == "/api/auth/login" && request.method == "POST") {
        return handleLogin(request);
    }
    else if (request.path == "/api/auth/logout" && request.method == "POST") {
        return handleLogout(request);
    }
    else if (request.path == "/api/auth/me" && request.method == "GET") {
        return handleGetCurrentUser(request);
    }
    // 静态文件服务 - 队徽图片
    else if (request.path.find("/logos/") == 0 && request.method == "GET") {
        return handleStaticFile(request);
    }
    
    // 404
    HttpResponse response;
    response.setStatus(404, "Not Found");
    response.setJson("{\"error\": \"Not Found\"}");
    return response;
}

HttpResponse WebServer::handleIndex(const HttpRequest& request) {
    HttpResponse response;
    
    std::ostringstream html;
    html << "<!DOCTYPE html>\n"
         << "<html lang=\"zh-CN\">\n"
         << "<head>\n"
         << "    <meta charset=\"UTF-8\">\n"
         << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
         << u8"    <title>足球联赛积分管理系统</title>\n"
         << "    <style>\n"
         << "        * { margin: 0; padding: 0; box-sizing: border-box; }\n"
         << "        body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; background: linear-gradient(135deg, #1a5f2a 0%, #0d3015 100%); min-height: 100vh; color: #333; }\n"
         << "        .container { max-width: 1200px; margin: 0 auto; padding: 20px; display: none; }\n"
         << "        .container.show { display: block; }\n"
         << "        header { background: rgba(255,255,255,0.95); padding: 20px; border-radius: 10px; margin-bottom: 20px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); position: relative; }\n"
         << "        .header-content { text-align: center; }\n"
         << "        header h1 { color: #1a5f2a; font-size: 2em; margin-bottom: 5px; }\n"
         << "        header p { color: #666; }\n"
         << "        /* User Status */\n"
         << "        .user-status { position: absolute; top: 50%; right: 20px; transform: translateY(-50%); display: flex; align-items: center; gap: 10px; }\n"
         << "        .user-info { display: flex; align-items: center; gap: 8px; padding: 8px 15px; background: #f0f9eb; border-radius: 20px; }\n"
         << "        .user-avatar { width: 32px; height: 32px; border-radius: 50%; background: linear-gradient(135deg, #1a5f2a, #28a745); color: white; display: flex; align-items: center; justify-content: center; font-weight: bold; font-size: 14px; }\n"
         << "        .user-name { color: #1a5f2a; font-weight: 500; }\n"
         << "        .user-role { font-size: 12px; color: #909399; }\n"
         << "        .btn-logout { padding: 6px 12px; font-size: 13px; background: #909399; }\n"
         << "        .btn-logout:hover { background: #606266; }\n"
         << "        .btn-login { padding: 6px 12px; font-size: 13px; }\n"
         << "        /* Login Page */\n"
         << "        .login-container { display: flex; position: fixed; top: 0; left: 0; right: 0; bottom: 0; background: linear-gradient(135deg, #1a5f2a 0%, #0d3015 100%); z-index: 1000; align-items: center; justify-content: center; }\n"
         << "        .login-container.hidden { display: none; }\n"
         << "        .login-box { background: white; padding: 40px; border-radius: 15px; box-shadow: 0 20px 60px rgba(0,0,0,0.3); width: 100%; max-width: 400px; animation: fadeInUp 0.5s ease; }\n"
         << "        .login-header { text-align: center; margin-bottom: 30px; }\n"
         << "        .login-header h2 { color: #1a5f2a; font-size: 24px; margin-bottom: 8px; }\n"
         << "        .login-header p { color: #909399; font-size: 14px; }\n"
         << "        .login-form .form-group { margin-bottom: 20px; }\n"
         << "        .login-form .form-group label { display: block; margin-bottom: 8px; color: #333; font-weight: 500; }\n"
         << "        .login-form .form-group input { width: 100%; padding: 12px 15px; border: 2px solid #dcdfe6; border-radius: 8px; font-size: 14px; transition: all 0.3s; }\n"
         << "        .login-form .form-group input:focus { outline: none; border-color: #1a5f2a; box-shadow: 0 0 0 3px rgba(26, 95, 42, 0.1); }\n"
         << "        .login-form .btn-submit { width: 100%; padding: 14px; font-size: 16px; border-radius: 8px; }\n"
         << "        .login-error { color: #dc3545; font-size: 14px; text-align: center; margin-top: 15px; display: none; padding: 10px; background: #fff5f5; border-radius: 5px; }\n"
         << "        .login-error.show { display: block; }\n"
         << "        .card { background: white; border-radius: 10px; padding: 20px; margin-bottom: 20px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }\n"
         << "        .card h2 { color: #1a5f2a; margin-bottom: 15px; border-bottom: 2px solid #1a5f2a; padding-bottom: 10px; }\n"
         << "        table { width: 100%; border-collapse: collapse; }\n"
         << "        th, td { padding: 12px; text-align: left; border-bottom: 1px solid #eee; }\n"
         << "        th { background: #f8f9fa; color: #1a5f2a; font-weight: bold; }\n"
         << "        tr:hover { background: #f5f5f5; }\n"
         << "        .rank-1, .rank-2, .rank-3 { font-weight: bold; }\n"
         << "        .btn { display: inline-block; padding: 8px 16px; background: #1a5f2a; color: white; border: none; border-radius: 5px; cursor: pointer; text-decoration: none; margin: 5px; font-size: 14px; transition: all 0.3s; }\n"
         << "        .btn:hover { background: #2d8a3e; transform: translateY(-1px); }\n"
         << "        .btn-danger { background: #dc3545; }\n"
         << "        .btn-danger:hover { background: #c82333; }\n"
         << "        .btn-secondary { background: #6c757d; }\n"
         << "        .btn-secondary:hover { background: #5a6268; }\n"
         << "        /* Toolbar */\n"
         << "        .toolbar { display: flex; flex-wrap: wrap; gap: 10px; align-items: center; margin-bottom: 10px; justify-content: space-between; }\n"
         << "        .toolbar-left { display: flex; flex-wrap: wrap; gap: 10px; align-items: center; flex: 1; }\n"
         << "        .toolbar-right { display: flex; flex-wrap: wrap; gap: 10px; align-items: center; }\n"
         << "        .search-box { min-width: 200px; max-width: 300px; }\n"
         << "        .search-box input { width: 100%; padding: 8px 12px; border: 1px solid #ddd; border-radius: 5px; font-size: 14px; transition: border-color 0.3s, box-shadow 0.3s; }\n"
         << "        .search-box input:focus { border-color: #1a5f2a; box-shadow: 0 0 5px rgba(26, 95, 42, 0.3); outline: none; }\n"
         << "        .sort-box { display: flex; align-items: center; gap: 5px; }\n"
         << "        .sort-box select { padding: 8px 12px; border: 1px solid #ddd; border-radius: 5px; font-size: 14px; background: white; cursor: pointer; }\n"
         << "        .sort-box select:focus { border-color: #1a5f2a; outline: none; }\n"
         << "        /* Enhanced Stats Grid */\n"
         << "        .stats-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 20px; }\n"
         << "        .stat-card { background: linear-gradient(135deg, #fff 0%, #f8f9fa 100%); padding: 25px 20px; border-radius: 12px; text-align: center; border: 1px solid #e9ecef; transition: all 0.3s ease; position: relative; overflow: hidden; }\n"
         << "        .stat-card::before { content: ''; position: absolute; top: 0; left: 0; right: 0; height: 4px; background: linear-gradient(90deg, #1a5f2a, #28a745); }\n"
         << "        .stat-card:hover { transform: translateY(-5px); box-shadow: 0 10px 30px rgba(0,0,0,0.1); }\n"
         << "        .stat-card .icon { font-size: 32px; margin-bottom: 10px; }\n"
         << "        .stat-card .value { font-size: 2.5em; color: #1a5f2a; font-weight: 700; line-height: 1.2; }\n"
         << "        .stat-card .label { color: #666; font-size: 0.95em; margin-top: 8px; font-weight: 500; }\n"
         << "        .stat-card.highlight { background: linear-gradient(135deg, #1a5f2a 0%, #28a745 100%); }\n"
         << "        .stat-card.highlight .value, .stat-card.highlight .label, .stat-card.highlight .icon { color: white; }\n"
         << "        .stat-card.highlight::before { background: linear-gradient(90deg, #ffd700, #ffeb3b); }\n"
         << "        .form-group { margin-bottom: 15px; }\n"
         << "        .form-group label { display: block; margin-bottom: 8px; color: #333; font-weight: 500; }\n"
         << "        .form-group input { width: 100%; padding: 12px 15px; border: 1px solid #dcdfe6; border-radius: 6px; font-size: 14px; transition: all 0.3s; }\n"
         << "        .form-group input:focus { outline: none; border-color: #1a5f2a; box-shadow: 0 0 0 3px rgba(26, 95, 42, 0.1); }\n"
         << "        /* Custom Select Dropdown - Element Plus Style */\n"
         << "        .custom-select { position: relative; width: 100%; }\n"
         << "        .custom-select .select-trigger { width: 100%; padding: 12px 35px 12px 15px; border: 1px solid #dcdfe6; border-radius: 6px; background: white; cursor: pointer; font-size: 14px; text-align: left; transition: all 0.3s; position: relative; }\n"
         << "        .custom-select .select-trigger:hover { border-color: #c0c4cc; }\n"
         << "        .custom-select.open .select-trigger { border-color: #1a5f2a; box-shadow: 0 0 0 3px rgba(26, 95, 42, 0.1); }\n"
         << "        .custom-select .select-trigger::after { content: ''; position: absolute; right: 12px; top: 50%; transform: translateY(-50%); width: 0; height: 0; border-left: 5px solid transparent; border-right: 5px solid transparent; border-top: 5px solid #909399; transition: transform 0.3s; }\n"
         << "        .custom-select.open .select-trigger::after { transform: translateY(-50%) rotate(180deg); }\n"
         << "        .custom-select .select-dropdown { position: absolute; top: calc(100% + 5px); left: 0; right: 0; background: white; border: 1px solid #e4e7ed; border-radius: 6px; box-shadow: 0 6px 16px rgba(0,0,0,0.12); max-height: 274px; overflow-y: auto; z-index: 100; display: none; }\n"
         << "        .custom-select.open .select-dropdown { display: block; animation: selectDropIn 0.2s ease; }\n"
         << "        @keyframes selectDropIn { from { opacity: 0; transform: translateY(-10px); } to { opacity: 1; transform: translateY(0); } }\n"
         << "        .custom-select .select-option { padding: 10px 15px; cursor: pointer; font-size: 14px; color: #606266; transition: all 0.2s; }\n"
         << "        .custom-select .select-option:hover { background: #f5f7fa; color: #1a5f2a; }\n"
         << "        .custom-select .select-option.selected { color: #1a5f2a; font-weight: 600; background: #f0f9eb; }\n"
         << "        .custom-select .select-placeholder { color: #909399; }\n"
         << "        /* Small Custom Select for Sort Box */\n"
         << "        .custom-select-sm { width: auto; min-width: 100px; }\n"
         << "        .custom-select-sm .select-trigger { padding: 8px 30px 8px 12px; font-size: 13px; }\n"
         << "        .custom-select-sm .select-dropdown { min-width: 120px; }\n"
         << "        .custom-select-sm .select-option { padding: 8px 12px; font-size: 13px; }\n"
         << "        .tabs { display: flex; gap: 10px; margin-bottom: 20px; flex-wrap: wrap; }\n"
         << "        .tab { padding: 10px 20px; background: rgba(255,255,255,0.3); color: white; border-radius: 5px; cursor: pointer; transition: all 0.3s; }\n"
         << "        .tab:hover { background: rgba(255,255,255,0.5); }\n"
         << "        .tab.active { background: white; color: #1a5f2a; }\n"
         << "        .tab-content { display: none; }\n"
         << "        .tab-content.active { display: block; }\n"
         << "        .match-score { font-weight: bold; font-size: 1.2em; color: #1a5f2a; }\n"
         << "        .status-completed { color: #28a745; font-weight: 500; }\n"
         << "        .status-scheduled { color: #909399; }\n"
         << "        .status-ongoing { color: #e6a23c; font-weight: 500; }\n"
         << "        .form-win { color: #28a745; font-weight: bold; }\n"
         << "        .form-draw { color: #e6a23c; font-weight: bold; }\n"
         << "        .form-loss { color: #dc3545; font-weight: bold; }\n"
         << "        .gd-positive { color: #28a745; }\n"
         << "        .gd-negative { color: #dc3545; }\n"
         << "        #loading { text-align: center; padding: 40px; color: #666; }\n"
         << "        .modal { display: none; position: fixed; top: 0; left: 0; width: 100%; height: 100%; background: rgba(0,0,0,0.5); z-index: 1000; }\n"
         << "        .modal.show { display: flex; align-items: center; justify-content: center; }\n"
         << "        .modal-content { background: white; max-width: 500px; width: 90%; margin: 0 auto; padding: 25px; border-radius: 12px; animation: modalIn 0.3s ease; }\n"
         << "        @keyframes modalIn { from { opacity: 0; transform: scale(0.9); } to { opacity: 1; transform: scale(1); } }\n"
         << "        .modal-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px; }\n"
         << "        .modal-header h3 { color: #303133; font-size: 18px; }\n"
         << "        .modal-close { font-size: 24px; cursor: pointer; color: #909399; background: none; border: none; transition: color 0.3s; }\n"
         << "        .modal-close:hover { color: #303133; }\n"
         << "        .modal-body { margin-bottom: 20px; }\n"
         << "        .modal-body p { font-size: 15px; color: #606266; line-height: 1.6; }\n"
         << "        .modal-footer { display: flex; justify-content: flex-end; gap: 10px; }\n"
         << "        .form-actions { display: flex; justify-content: flex-end; margin-top: 20px; padding-top: 15px; border-top: 1px solid #ebeef5; }\n"
         << "        .confirm-icon { font-size: 48px; text-align: center; margin-bottom: 15px; }\n"
         << "        .confirm-icon.warning { color: #e6a23c; }\n"
         << "        .confirm-icon.danger { color: #f56c6c; }\n"
         << "        .confirm-icon.info { color: #409eff; }\n"
         << "        @media (max-width: 768px) { .tabs { flex-direction: column; } .tab { text-align: center; } .stats-grid { grid-template-columns: repeat(2, 1fr); } }\n"
         << "        /* Enhanced Animations */\n"
         << "        @keyframes fadeInUp { from { opacity: 0; transform: translateY(20px); } to { opacity: 1; transform: translateY(0); } }\n"
         << "        @keyframes pulse { 0%, 100% { transform: scale(1); } 50% { transform: scale(1.05); } }\n"
         << "        @keyframes slideIn { from { opacity: 0; transform: translateX(-20px); } to { opacity: 1; transform: translateX(0); } }\n"
         << "        @keyframes spin { 0% { transform: rotate(0deg); } 100% { transform: rotate(360deg); } }\n"
         << "        @keyframes shimmer { 0% { background-position: -200% 0; } 100% { background-position: 200% 0; } }\n"
         << "        @keyframes bounce { 0%, 100% { transform: translateY(0); } 50% { transform: translateY(-10px); } }\n"
         << "        .animate-fade-in { animation: fadeInUp 0.5s ease forwards; }\n"
         << "        .card { animation: fadeInUp 0.5s ease forwards; }\n"
         << "        header { animation: fadeInUp 0.4s ease forwards; }\n"
         << "        .tab { animation: slideIn 0.3s ease forwards; }\n"
         << "        tr { animation: fadeInUp 0.3s ease forwards; }\n"
         << "        /* Loading Spinner */\n"
         << "        .loading-spinner { width: 50px; height: 50px; border: 4px solid #e9ecef; border-top: 4px solid #1a5f2a; border-radius: 50%; animation: spin 1s linear infinite; margin: 20px auto; }\n"
         << "        .loading-text { color: #666; margin-top: 10px; animation: pulse 1.5s ease infinite; }\n"
         << "        /* Progress Bar for Standings */\n"
         << "        .progress-bar { height: 8px; background: #e9ecef; border-radius: 4px; overflow: hidden; margin-top: 5px; }\n"
         << "        .progress-fill { height: 100%; background: linear-gradient(90deg, #1a5f2a, #28a745); border-radius: 4px; transition: width 0.8s ease; }\n"
         << "        .progress-fill.negative { background: linear-gradient(90deg, #dc3545, #e57373); }\n"
         << "        /* Team Badge */\n"
         << "        .team-badge { width: 32px; height: 32px; background: linear-gradient(135deg, #1a5f2a, #28a745); border-radius: 50%; display: inline-flex; align-items: center; justify-content: center; color: white; font-weight: bold; font-size: 14px; margin-right: 8px; vertical-align: middle; }\n"
         << "        /* Team Logo */\n"
         << "        .team-logo { width: 40px; height: 40px; border-radius: 50%; object-fit: contain; vertical-align: middle; box-shadow: 0 2px 4px rgba(0,0,0,0.15); background: white; padding: 2px; }\n"
         << "        .team-logo-small { width: 32px; height: 32px; border-radius: 50%; object-fit: contain; vertical-align: middle; margin-right: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.15); background: white; padding: 2px; }\n"
         << "        /* Rank Badge */\n"
         << "        .rank-badge { display: inline-flex; align-items: center; justify-content: center; width: 28px; height: 28px; border-radius: 50%; font-weight: bold; font-size: 12px; }\n"
         << "        .rank-badge.gold { background: linear-gradient(135deg, #ffd700, #ffed4a); color: #856404; }\n"
         << "        .rank-badge.silver { background: linear-gradient(135deg, #c0c0c0, #e8e8e8); color: #5a5a5a; }\n"
         << "        .rank-badge.bronze { background: linear-gradient(135deg, #cd7f32, #daa06d); color: #5c3d2e; }\n"
         << "        /* Chart Container */\n"
         << "        .chart-container { margin-top: 20px; padding: 20px; background: #f8f9fa; border-radius: 8px; }\n"
         << "        .chart-title { font-size: 14px; color: #666; margin-bottom: 15px; text-align: center; }\n"
         << "        /* Bar Chart */\n"
         << "        .bar-chart { display: flex; align-items: flex-end; justify-content: space-around; height: 200px; padding: 10px 0; }\n"
         << "        .bar-item { display: flex; flex-direction: column; align-items: center; width: 60px; }\n"
         << "        .bar { width: 40px; background: linear-gradient(180deg, #1a5f2a, #28a745); border-radius: 4px 4px 0 0; transition: height 0.8s ease; min-height: 5px; }\n"
         << "        .bar-label { font-size: 11px; color: #666; margin-top: 8px; text-align: center; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; max-width: 55px; }\n"
         << "        .bar-value { font-size: 12px; color: #1a5f2a; font-weight: bold; margin-bottom: 5px; }\n"
         << "        /* Donut Chart */\n"
         << "        .donut-chart { position: relative; width: 150px; height: 150px; margin: 0 auto; }\n"
         << "        .donut-chart svg { transform: rotate(-90deg); }\n"
         << "        .donut-segment { transition: stroke-dasharray 0.8s ease; }\n"
         << "        .donut-center { position: absolute; top: 50%; left: 50%; transform: translate(-50%, -50%); text-align: center; }\n"
         << "        .donut-value { font-size: 28px; font-weight: bold; color: #1a5f2a; }\n"
         << "        .donut-label { font-size: 12px; color: #666; }\n"
         << "        /* Legend */\n"
         << "        .chart-legend { display: flex; justify-content: center; gap: 20px; margin-top: 15px; flex-wrap: wrap; }\n"
         << "        .legend-item { display: flex; align-items: center; gap: 6px; font-size: 12px; color: #666; }\n"
         << "        .legend-color { width: 12px; height: 12px; border-radius: 3px; }\n"
         << "        /* Trophy Animation */\n"
         << "        .trophy-icon { animation: bounce 2s ease infinite; }\n"
         << "        /* Match Card Visual */\n"
         << "        .match-vs { font-size: 12px; color: #909399; padding: 0 10px; }\n"
         << "        .score-display { display: flex; align-items: center; justify-content: center; gap: 10px; }\n"
         << "        .score-num { font-size: 24px; font-weight: bold; color: #1a5f2a; }\n"
         << "        /* Shimmer Loading Effect */\n"
         << "        .skeleton { background: linear-gradient(90deg, #f0f0f0 25%, #e0e0e0 50%, #f0f0f0 75%); background-size: 200% 100%; animation: shimmer 1.5s infinite; border-radius: 4px; }\n"
         << "        /* Status Icons */\n"
         << "        .status-icon { display: inline-block; width: 8px; height: 8px; border-radius: 50%; margin-right: 6px; }\n"
         << "        .status-icon.completed { background: #28a745; box-shadow: 0 0 6px rgba(40, 167, 69, 0.5); }\n"
         << "        .status-icon.scheduled { background: #909399; }\n"
         << "        .status-icon.ongoing { background: #e6a23c; animation: pulse 1.5s ease infinite; box-shadow: 0 0 6px rgba(230, 162, 60, 0.5); }\n"
         << "    </style>\n"
         << "</head>\n"
         << "<body>\n"
         << "    <div id=\"mainContainer\" class=\"container\">\n"
         << u8"        <header>\n"
         << u8"            <div class=\"header-content\">\n"
         << u8"                <h1>足球联赛积分管理系统</h1>\n"
         << u8"                <p>Football League Management System - 2025-2026 赛季</p>\n"
         << u8"            </div>\n"
         << u8"            <div class=\"user-status\" id=\"userStatus\">\n"
         << u8"                <button class=\"btn btn-login\" onclick=\"showLoginPage()\">登录</button>\n"
         << u8"            </div>\n"
         << u8"        </header>\n"
         << u8"        \n"
         << u8"        <div class=\"tabs\">\n"
         << u8"            <div class=\"tab active\" onclick=\"showTab('standings')\">积分榜</div>\n"
         << u8"            <div class=\"tab\" onclick=\"showTab('teams')\">球队管理</div>\n"
         << u8"            <div class=\"tab\" onclick=\"showTab('matches')\">比赛管理</div>\n"
         << u8"            <div class=\"tab\" onclick=\"showTab('stats')\">统计分析</div>\n"
         << u8"        </div>\n"
         << u8"        \n"
         << u8"        <div id=\"standings\" class=\"tab-content active\">\n"
         << u8"            <div class=\"card\">\n"
         << u8"                <h2>联赛积分榜</h2>\n"
         << u8"                <div id=\"standings-table\"><div style=\"text-align:center;padding:40px;\"><div class=\"loading-spinner\"></div><p class=\"loading-text\">加载积分榜...</p></div></div>\n"
         << u8"                <div id=\"standings-chart\"></div>\n"
         << u8"            </div>\n"
         << u8"        </div>\n"
         << u8"        \n"
         << u8"        <div id=\"teams\" class=\"tab-content\">\n"
         << u8"            <div class=\"card\">\n"
         << u8"                <h2>球队管理</h2>\n"
         << u8"                <div class=\"toolbar\">\n"
         << u8"                    <div class=\"toolbar-left\">\n"
         << u8"                        <div class=\"search-box\">\n"
         << u8"                            <input type=\"text\" id=\"teamSearch\" placeholder=\"搜索球队名称/教练...\" oninput=\"filterTeams()\">\n"
         << u8"                        </div>\n"
         << u8"                        <div class=\"sort-box\">\n"
         << u8"                            <span>排序：</span>\n"
         << u8"                            <div class=\"custom-select custom-select-sm\" id=\"teamSortSelect\">\n"
         << u8"                                <div class=\"select-trigger\" onclick=\"toggleSelect('teamSortSelect')\">\n"
         << u8"                                    <span>按ID</span>\n"
         << u8"                                </div>\n"
         << u8"                                <div class=\"select-dropdown\">\n"
         << u8"                                    <div class=\"select-option selected\" onclick=\"selectSortOption('teamSortSelect', 'id', '按ID', sortTeams)\">按ID</div>\n"
         << u8"                                    <div class=\"select-option\" onclick=\"selectSortOption('teamSortSelect', 'name', '按名称', sortTeams)\">按名称</div>\n"
         << u8"                                    <div class=\"select-option\" onclick=\"selectSortOption('teamSortSelect', 'coach', '按教练', sortTeams)\">按教练</div>\n"
         << u8"                                    <div class=\"select-option\" onclick=\"selectSortOption('teamSortSelect', 'players', '按球员数', sortTeams)\">按球员数</div>\n"
         << u8"                                </div>\n"
         << u8"                            </div>\n"
         << u8"                            <input type=\"hidden\" id=\"teamSort\" value=\"id\">\n"
         << u8"                        </div>\n"
         << u8"                    </div>\n"
         << u8"                    <div class=\"toolbar-right\">\n"
         << u8"                        <button class=\"btn\" onclick=\"showAddTeamModal()\">+ 添加球队</button>\n"
         << u8"                        <button class=\"btn\" onclick=\"loadTeams()\">刷新</button>\n"
         << u8"                    </div>\n"
         << u8"                </div>\n"
         << u8"                <div id=\"teams-table\" style=\"margin-top: 15px;\"><div style=\"text-align:center;padding:40px;\"><div class=\"loading-spinner\"></div><p class=\"loading-text\">加载球队数据...</p></div></div>\n"
         << u8"            </div>\n"
         << u8"        </div>\n"
         << u8"        \n"
         << u8"        <div id=\"matches\" class=\"tab-content\">\n"
         << u8"            <div class=\"card\">\n"
         << u8"                <h2>比赛管理</h2>\n"
         << u8"                <div class=\"toolbar\">\n"
         << u8"                    <div class=\"toolbar-left\">\n"
         << u8"                        <div class=\"search-box\">\n"
         << u8"                            <input type=\"text\" id=\"matchSearch\" placeholder=\"搜索球队/场地...\" oninput=\"filterMatches()\">\n"
         << u8"                        </div>\n"
         << u8"                        <div class=\"sort-box\">\n"
         << u8"                            <span>排序：</span>\n"
         << u8"                            <div class=\"custom-select custom-select-sm\" id=\"matchSortSelect\">\n"
         << u8"                                <div class=\"select-trigger\" onclick=\"toggleSelect('matchSortSelect')\">\n"
         << u8"                                    <span>按日期</span>\n"
         << u8"                                </div>\n"
         << u8"                                <div class=\"select-dropdown\">\n"
         << u8"                                    <div class=\"select-option selected\" onclick=\"selectSortOption('matchSortSelect', 'date', '按日期', sortMatches)\">按日期</div>\n"
         << u8"                                    <div class=\"select-option\" onclick=\"selectSortOption('matchSortSelect', 'round', '按轮次', sortMatches)\">按轮次</div>\n"
         << u8"                                    <div class=\"select-option\" onclick=\"selectSortOption('matchSortSelect', 'status', '按状态', sortMatches)\">按状态</div>\n"
         << u8"                                </div>\n"
         << u8"                            </div>\n"
         << u8"                            <input type=\"hidden\" id=\"matchSort\" value=\"date\">\n"
         << u8"                        </div>\n"
         << u8"                    </div>\n"
         << u8"                    <div class=\"toolbar-right\">\n"
         << u8"                        <button class=\"btn\" onclick=\"showAddMatchModal()\">+ 添加比赛</button>\n"
         << u8"                        <button class=\"btn\" onclick=\"showGenerateScheduleConfirm()\">生成赛程</button>\n"
         << u8"                        <button class=\"btn\" onclick=\"loadMatches()\">刷新</button>\n"
         << u8"                    </div>\n"
         << u8"                </div>\n"
         << u8"                <div id=\"matches-table\" style=\"margin-top: 15px;\"><div style=\"text-align:center;padding:40px;\"><div class=\"loading-spinner\"></div><p class=\"loading-text\">加载比赛数据...</p></div></div>\n"
         << u8"            </div>\n"
         << u8"        </div>\n"
         << u8"        \n"
         << u8"        <div id=\"stats\" class=\"tab-content\">\n"
         << u8"            <div class=\"card\">\n"
         << u8"                <h2>统计分析</h2>\n"
         << u8"                <div id=\"stats-content\" class=\"stats-grid\"><div style=\"text-align:center;padding:40px;grid-column:1/-1;\"><div class=\"loading-spinner\"></div><p class=\"loading-text\">加载统计数据...</p></div></div>\n"
         << u8"                <div id=\"stats-charts\"></div>\n"
         << u8"            </div>\n"
         << u8"        </div>\n"
         << u8"    </div>\n"
         << u8"    \n"
         << u8"    <!-- Add Team Modal -->\n"
         << u8"    <div id=\"teamModal\" class=\"modal\">\n"
         << u8"        <div class=\"modal-content\">\n"
         << u8"            <div class=\"modal-header\">\n"
         << u8"                <h3>添加球队</h3>\n"
         << u8"                <button class=\"modal-close\" onclick=\"closeModal('teamModal')\">&times;</button>\n"
         << u8"            </div>\n"
         << u8"            <form id=\"teamForm\" onsubmit=\"submitTeam(event)\">\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>球队名称</label>\n"
         << u8"                    <input type=\"text\" id=\"teamName\" required placeholder=\"请输入球队名称\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>主教练</label>\n"
         << u8"                    <input type=\"text\" id=\"teamCoach\" placeholder=\"请输入教练姓名\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-actions\">\n"
         << u8"                    <button type=\"submit\" class=\"btn\">保存</button>\n"
         << u8"                </div>\n"
         << u8"            </form>\n"
         << u8"        </div>\n"
         << u8"    </div>\n"
         << u8"    \n"
         << u8"    <!-- Add Match Modal -->\n"
         << u8"    <div id=\"matchModal\" class=\"modal\">\n"
         << u8"        <div class=\"modal-content\">\n"
         << u8"            <div class=\"modal-header\">\n"
         << u8"                <h3>添加比赛</h3>\n"
         << u8"                <button class=\"modal-close\" onclick=\"closeModal('matchModal')\">&times;</button>\n"
         << u8"            </div>\n"
         << u8"            <form id=\"matchForm\" onsubmit=\"submitMatch(event)\">\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>主队</label>\n"
         << u8"                    <div class=\"custom-select\" id=\"homeTeamSelect\">\n"
         << u8"                        <div class=\"select-trigger\" onclick=\"toggleSelect('homeTeamSelect')\">\n"
         << u8"                            <span class=\"select-placeholder\">请选择主队</span>\n"
         << u8"                        </div>\n"
         << u8"                        <div class=\"select-dropdown\" id=\"homeTeamDropdown\"></div>\n"
         << u8"                    </div>\n"
         << u8"                    <input type=\"hidden\" id=\"homeTeam\" required>\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>客队</label>\n"
         << u8"                    <div class=\"custom-select\" id=\"awayTeamSelect\">\n"
         << u8"                        <div class=\"select-trigger\" onclick=\"toggleSelect('awayTeamSelect')\">\n"
         << u8"                            <span class=\"select-placeholder\">请选择客队</span>\n"
         << u8"                        </div>\n"
         << u8"                        <div class=\"select-dropdown\" id=\"awayTeamDropdown\"></div>\n"
         << u8"                    </div>\n"
         << u8"                    <input type=\"hidden\" id=\"awayTeam\" required>\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>比赛日期</label>\n"
         << u8"                    <input type=\"date\" id=\"matchDate\" required>\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>比赛场地</label>\n"
         << u8"                    <input type=\"text\" id=\"matchVenue\" placeholder=\"请输入场地\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>轮次</label>\n"
         << u8"                    <input type=\"number\" id=\"matchRound\" min=\"1\" value=\"1\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-actions\">\n"
         << u8"                    <button type=\"submit\" class=\"btn\">保存</button>\n"
         << u8"                </div>\n"
         << u8"            </form>\n"
         << u8"        </div>\n"
         << u8"    </div>\n"
         << u8"    \n"
         << u8"    <!-- Record Score Modal -->\n"
         << u8"    <div id=\"scoreModal\" class=\"modal\">\n"
         << u8"        <div class=\"modal-content\">\n"
         << u8"            <div class=\"modal-header\">\n"
         << u8"                <h3>录入比分</h3>\n"
         << u8"                <button class=\"modal-close\" onclick=\"closeModal('scoreModal')\">&times;</button>\n"
         << u8"            </div>\n"
         << u8"            <form id=\"scoreForm\" onsubmit=\"submitScore(event)\">\n"
         << u8"                <input type=\"hidden\" id=\"scoreMatchId\">\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label id=\"homeTeamLabel\">主队</label>\n"
         << u8"                    <input type=\"number\" id=\"homeScore\" min=\"0\" value=\"0\" required>\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label id=\"awayTeamLabel\">客队</label>\n"
         << u8"                    <input type=\"number\" id=\"awayScore\" min=\"0\" value=\"0\" required>\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-actions\">\n"
         << u8"                    <button type=\"submit\" class=\"btn\">确认</button>\n"
         << u8"                </div>\n"
         << u8"            </form>\n"
         << u8"        </div>\n"
         << u8"    </div>\n"
         << u8"    \n"
         << u8"    <!-- Custom Confirm Modal -->\n"
         << u8"    <div id=\"confirmModal\" class=\"modal\">\n"
         << u8"        <div class=\"modal-content\">\n"
         << u8"            <div class=\"modal-header\">\n"
         << u8"                <h3 id=\"confirmTitle\">确认</h3>\n"
         << u8"                <button class=\"modal-close\" onclick=\"closeConfirmModal()\">&times;</button>\n"
         << u8"            </div>\n"
         << u8"            <div class=\"modal-body\">\n"
         << u8"                <div id=\"confirmIcon\" class=\"confirm-icon\"></div>\n"
         << u8"                <p id=\"confirmMessage\"></p>\n"
         << u8"            </div>\n"
         << u8"            <div class=\"modal-footer\">\n"
         << u8"                <button class=\"btn btn-secondary\" onclick=\"closeConfirmModal()\">取消</button>\n"
         << u8"                <button id=\"confirmOkBtn\" class=\"btn btn-danger\" onclick=\"confirmAction()\">确认</button>\n"
         << u8"            </div>\n"
         << u8"        </div>\n"
         << u8"    </div>\n"
         << u8"    \n"
         << u8"    <!-- Players Modal -->\n"
         << u8"    <div id=\"playersModal\" class=\"modal\">\n"
         << u8"        <div class=\"modal-content\" style=\"max-width: 600px;\">\n"
         << u8"            <div class=\"modal-header\">\n"
         << u8"                <h3 id=\"playersModalTitle\">球员管理</h3>\n"
         << u8"                <button class=\"modal-close\" onclick=\"closeModal('playersModal')\">&times;</button>\n"
         << u8"            </div>\n"
         << u8"            <div style=\"margin-bottom: 15px;\">\n"
         << u8"                <button class=\"btn\" onclick=\"showAddPlayerForm()\">+ 添加球员</button>\n"
         << u8"            </div>\n"
         << u8"            <div id=\"addPlayerForm\" style=\"display:none; margin-bottom: 15px; padding: 15px; background: #f5f7fa; border-radius: 8px;\">\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>球员姓名</label>\n"
         << u8"                    <input type=\"text\" id=\"playerName\" placeholder=\"请输入球员姓名\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>球衣号码</label>\n"
         << u8"                    <input type=\"number\" id=\"playerNumber\" min=\"1\" max=\"99\" placeholder=\"1-99\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>位置</label>\n"
         << u8"                    <div class=\"custom-select\" id=\"playerPositionSelect\">\n"
         << u8"                        <div class=\"select-trigger\" onclick=\"toggleSelect('playerPositionSelect')\">\n"
         << u8"                            <span class=\"select-placeholder\">请选择位置</span>\n"
         << u8"                        </div>\n"
         << u8"                        <div class=\"select-dropdown\">\n"
         << u8"                            <div class=\"select-option\" onclick=\"selectPlayerPosition('门将')\">门将</div>\n"
         << u8"                            <div class=\"select-option\" onclick=\"selectPlayerPosition('后卫')\">后卫</div>\n"
         << u8"                            <div class=\"select-option\" onclick=\"selectPlayerPosition('中场')\">中场</div>\n"
         << u8"                            <div class=\"select-option\" onclick=\"selectPlayerPosition('前锋')\">前锋</div>\n"
         << u8"                        </div>\n"
         << u8"                    </div>\n"
         << u8"                    <input type=\"hidden\" id=\"playerPosition\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-actions\">\n"
         << u8"                    <button class=\"btn btn-secondary\" onclick=\"hideAddPlayerForm()\">取消</button>\n"
         << u8"                    <button class=\"btn\" onclick=\"addPlayer()\">添加</button>\n"
         << u8"                </div>\n"
         << u8"            </div>\n"
         << u8"            <div id=\"playersList\"></div>\n"
         << u8"        </div>\n"
         << u8"    </div>\n"
         << "\n"
         << "    <script>\n"
         << "        let teamsData = [];\n"
         << "        let matchesData = [];\n"
         << "        let pendingConfirmAction = null;\n"
         << "        let currentTeamId = null;\n"
         << "        let currentTeamName = null;\n"
         << "        \n"
         << u8"        // 球员管理功能\n"
         << u8"        function selectPlayerPosition(position) {\n"
         << u8"            const select = document.getElementById('playerPositionSelect');\n"
         << u8"            const trigger = select.querySelector('.select-trigger');\n"
         << u8"            trigger.innerHTML = `<span>${position}</span>`;\n"
         << u8"            document.getElementById('playerPosition').value = position;\n"
         << u8"            select.classList.remove('open');\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        async function showPlayersModal(teamId, teamName) {\n"
         << u8"            currentTeamId = teamId;\n"
         << u8"            currentTeamName = teamName;\n"
         << u8"            document.getElementById('playersModalTitle').textContent = teamName + ' - 球员管理';\n"
         << u8"            hideAddPlayerForm();\n"
         << u8"            await loadPlayers();\n"
         << u8"            document.getElementById('playersModal').classList.add('show');\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        async function loadPlayers() {\n"
         << u8"            try {\n"
         << u8"                const res = await fetch(`/api/teams/${currentTeamId}`);\n"
         << u8"                const team = await res.json();\n"
         << u8"                const players = team.players || [];\n"
         << u8"                let html = '';\n"
         << u8"                if (players.length === 0) {\n"
         << u8"                    html = '<p style=\"color:#909399;text-align:center;padding:20px;\">暂无球员，请添加球员</p>';\n"
         << u8"                } else {\n"
         << u8"                    html = '<table><tr><th>号码</th><th>姓名</th><th>位置</th><th>操作</th></tr>';\n"
         << u8"                    players.forEach(p => {\n"
         << u8"                        html += `<tr><td>${p.number}</td><td>${p.name}</td><td>${p.position}</td><td><button class=\"btn btn-danger\" onclick=\"removePlayer('${p.name}')\">移除</button></td></tr>`;\n"
         << u8"                    });\n"
         << u8"                    html += '</table>';\n"
         << u8"                }\n"
         << u8"                document.getElementById('playersList').innerHTML = html;\n"
         << u8"            } catch (e) {\n"
         << u8"                document.getElementById('playersList').innerHTML = '<p>加载失败</p>';\n"
         << u8"            }\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function showAddPlayerForm() {\n"
         << u8"            document.getElementById('addPlayerForm').style.display = 'block';\n"
         << u8"            document.getElementById('playerName').value = '';\n"
         << u8"            document.getElementById('playerNumber').value = '';\n"
         << u8"            document.getElementById('playerPosition').value = '';\n"
         << u8"            const trigger = document.querySelector('#playerPositionSelect .select-trigger');\n"
         << u8"            trigger.innerHTML = '<span class=\"select-placeholder\">请选择位置</span>';\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function hideAddPlayerForm() {\n"
         << u8"            document.getElementById('addPlayerForm').style.display = 'none';\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        async function addPlayer() {\n"
         << u8"            const name = document.getElementById('playerName').value.trim();\n"
         << u8"            const number = parseInt(document.getElementById('playerNumber').value) || 0;\n"
         << u8"            const position = document.getElementById('playerPosition').value;\n"
         << u8"            \n"
         << u8"            if (!name) { alert('请输入球员姓名'); return; }\n"
         << u8"            if (number < 1 || number > 99) { alert('球衣号码应在1-99之间'); return; }\n"
         << u8"            if (!position) { alert('请选择位置'); return; }\n"
         << u8"            \n"
         << u8"            await fetch(`/api/teams/${currentTeamId}/players`, {\n"
         << u8"                method: 'POST',\n"
         << u8"                headers: {'Content-Type': 'application/json'},\n"
         << u8"                body: JSON.stringify({name, number, position})\n"
         << u8"            });\n"
         << u8"            hideAddPlayerForm();\n"
         << u8"            await loadPlayers();\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        async function removePlayer(playerName) {\n"
         << u8"            showConfirm(\n"
         << u8"                '移除球员',\n"
         << u8"                `确定要将 \"${playerName}\" 从球队中移除吗？`,\n"
         << u8"                'danger',\n"
         << u8"                async () => {\n"
         << u8"                    await fetch(`/api/teams/${currentTeamId}/players/${encodeURIComponent(playerName)}`, {method: 'DELETE'});\n"
         << u8"                    await loadPlayers();\n"
         << u8"                }\n"
         << u8"            );\n"
         << u8"        }\n"
         << "        \n"
         << "        // Custom Confirm Dialog\n"
         << "        function showConfirm(title, message, iconType, onConfirm) {\n"
         << "            document.getElementById('confirmTitle').textContent = title;\n"
         << "            document.getElementById('confirmMessage').textContent = message;\n"
         << "            const iconEl = document.getElementById('confirmIcon');\n"
         << "            iconEl.className = 'confirm-icon ' + iconType;\n"
         << "            if (iconType === 'danger') {\n"
         << "                iconEl.innerHTML = '&#9888;';\n"
         << "                document.getElementById('confirmOkBtn').className = 'btn btn-danger';\n"
         << "            } else if (iconType === 'warning') {\n"
         << "                iconEl.innerHTML = '&#9888;';\n"
         << "                document.getElementById('confirmOkBtn').className = 'btn';\n"
         << "            } else {\n"
         << "                iconEl.innerHTML = '&#8505;';\n"
         << "                document.getElementById('confirmOkBtn').className = 'btn';\n"
         << "            }\n"
         << "            pendingConfirmAction = onConfirm;\n"
         << "            document.getElementById('confirmModal').classList.add('show');\n"
         << "        }\n"
         << "        \n"
         << "        function closeConfirmModal() {\n"
         << "            document.getElementById('confirmModal').classList.remove('show');\n"
         << "            pendingConfirmAction = null;\n"
         << "        }\n"
         << "        \n"
         << "        function confirmAction() {\n"
         << "            if (pendingConfirmAction) {\n"
         << "                pendingConfirmAction();\n"
         << "            }\n"
         << "            closeConfirmModal();\n"
         << "        }\n"
         << "        \n"
         << "        function showTab(tabId) {\n"
         << "            document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));\n"
         << "            document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));\n"
         << "            document.querySelector(`[onclick=\"showTab('${tabId}')\"]`).classList.add('active');\n"
         << "            document.getElementById(tabId).classList.add('active');\n"
         << "            \n"
         << "            if (tabId === 'standings') loadStandings();\n"
         << "            if (tabId === 'teams') loadTeams();\n"
         << "            if (tabId === 'matches') loadMatches();\n"
         << "            if (tabId === 'stats') loadStats();\n"
         << "        }\n"
         << "        \n"
         << u8"        async function loadStandings() {\n"
         << u8"            try {\n"
         << u8"                const res = await fetch('/api/standings');\n"
         << u8"                const data = await res.json();\n"
         << u8"                const maxPoints = Math.max(...data.standings.map(s => s.points), 1);\n"
         << u8"                const maxGoals = Math.max(...data.standings.map(s => s.goalsFor), 1);\n"
         << u8"                let html = '<table><tr><th>排名</th><th>球队</th><th>场</th><th>胜</th><th>平</th><th>负</th><th>进球</th><th>失球</th><th>净胜球</th><th>积分</th><th>近期</th></tr>';\n"
         << u8"                data.standings.forEach((s, idx) => {\n"
         << u8"                    const rankClass = s.rank <= 3 ? `rank-${s.rank}` : '';\n"
         << u8"                    const gdClass = s.goalDifference > 0 ? 'gd-positive' : (s.goalDifference < 0 ? 'gd-negative' : '');\n"
         << u8"                    const gdText = s.goalDifference > 0 ? `+${s.goalDifference}` : s.goalDifference;\n"
         << u8"                    // Rank Badge with medal colors\n"
         << u8"                    let rankBadge = '';\n"
         << u8"                    if (s.rank === 1) rankBadge = '<span class=\"rank-badge gold\">1</span>';\n"
         << u8"                    else if (s.rank === 2) rankBadge = '<span class=\"rank-badge silver\">2</span>';\n"
         << u8"                    else if (s.rank === 3) rankBadge = '<span class=\"rank-badge bronze\">3</span>';\n"
         << u8"                    else rankBadge = s.rank;\n"
         << u8"                    // Team badge with logo or initial\n"
         << u8"                    const initial = s.teamName.charAt(0);\n"
         << u8"                    const teamDisplay = s.logoPath ? `<img src=\"/${s.logoPath}\" class=\"team-logo-small\" alt=\"${s.teamName}\" onerror=\"this.outerHTML='<span class=team-badge>${initial}</span>';\"><strong>${s.teamName}</strong>` : `<span class=\"team-badge\">${initial}</span><strong>${s.teamName}</strong>`;\n"
         << u8"                    // Form badges\n"
         << u8"                    const form = s.recentForm.map(f => {\n"
         << u8"                        if (f === 'W') return '<span class=\"form-win\">胜</span>';\n"
         << u8"                        if (f === 'D') return '<span class=\"form-draw\">平</span>';\n"
         << u8"                        return '<span class=\"form-loss\">负</span>';\n"
         << u8"                    }).join(' ');\n"
         << u8"                    // Points progress bar\n"
         << u8"                    const pointsPct = (s.points / maxPoints * 100).toFixed(0);\n"
         << u8"                    const pointsBar = `<div style=\"display:flex;align-items:center;gap:8px;\"><strong>${s.points}</strong><div class=\"progress-bar\" style=\"flex:1;min-width:50px;\"><div class=\"progress-fill\" style=\"width:${pointsPct}%\"></div></div></div>`;\n"
         << u8"                    html += `<tr class=\"${rankClass}\" style=\"animation-delay:${idx * 0.05}s\"><td>${rankBadge}</td><td>${teamDisplay}</td><td>${s.played}</td><td>${s.won}</td><td>${s.drawn}</td><td>${s.lost}</td><td>${s.goalsFor}</td><td>${s.goalsAgainst}</td><td class=\"${gdClass}\">${gdText}</td><td>${pointsBar}</td><td>${form}</td></tr>`;\n"
         << u8"                });\n"
         << u8"                html += '</table>';\n"
         << u8"                document.getElementById('standings-table').innerHTML = html;\n"
         << u8"                // Generate bar chart\n"
         << u8"                renderStandingsChart(data.standings);\n"
         << u8"            } catch (e) {\n"
         << u8"                document.getElementById('standings-table').innerHTML = '<p>加载失败</p>';\n"
         << u8"            }\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function renderStandingsChart(standings) {\n"
         << u8"            const maxPoints = Math.max(...standings.map(s => s.points), 1);\n"
         << u8"            const top8 = standings.slice(0, 8);\n"
         << u8"            let chartHtml = '<div class=\"chart-container\">';\n"
         << u8"            chartHtml += '<div class=\"chart-title\">📊 各队积分对比</div>';\n"
         << u8"            chartHtml += '<div class=\"bar-chart\">';\n"
         << u8"            top8.forEach((s, idx) => {\n"
         << u8"                const height = (s.points / maxPoints * 150).toFixed(0);\n"
         << u8"                const delay = idx * 0.1;\n"
         << u8"                chartHtml += `<div class=\"bar-item\" style=\"animation-delay:${delay}s\">`;\n"
         << u8"                chartHtml += `<div class=\"bar-value\">${s.points}</div>`;\n"
         << u8"                chartHtml += `<div class=\"bar\" style=\"height:${height}px;\"></div>`;\n"
         << u8"                chartHtml += `<div class=\"bar-label\">${s.teamName.substring(0,4)}</div>`;\n"
         << u8"                chartHtml += '</div>';\n"
         << u8"            });\n"
         << u8"            chartHtml += '</div></div>';\n"
         << u8"            document.getElementById('standings-chart').innerHTML = chartHtml;\n"
         << u8"        }\n"
         << "        \n"
         << u8"        async function loadTeams() {\n"
         << u8"            try {\n"
         << u8"                const res = await fetch('/api/teams');\n"
         << u8"                const data = await res.json();\n"
         << u8"                teamsData = data.teams;\n"
         << u8"                renderTeamsTable(teamsData);\n"
         << u8"            } catch (e) {\n"
         << u8"                document.getElementById('teams-table').innerHTML = '<p>加载失败</p>';\n"
         << u8"            }\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function renderTeamsTable(teams) {\n"
         << u8"            let html = '<table><tr><th>队徽</th><th>ID</th><th>球队名称</th><th>教练</th><th>球员人数</th><th>操作</th></tr>';\n"
         << u8"            teams.forEach(t => {\n"
         << u8"                const playerCount = t.players ? t.players.length : 0;\n"
         << u8"                const logoHtml = t.logoPath ? `<img src=\"/${t.logoPath}\" class=\"team-logo\" alt=\"${t.name}\" onerror=\"this.style.display='none';this.nextSibling.style.display='flex';\"><span class=\"team-badge\" style=\"display:none\">${t.name.charAt(0)}</span>` : `<span class=\"team-badge\">${t.name.charAt(0)}</span>`;\n"
         << u8"                html += `<tr><td>${logoHtml}</td><td>${t.id}</td><td><strong>${t.name}</strong></td><td>${t.coach || '-'}</td><td>${playerCount}人</td><td><button class=\"btn\" onclick=\"showPlayersModal('${t.id}', '${t.name}')\">管理球员</button><button class=\"btn btn-danger\" onclick=\"showDeleteTeamConfirm('${t.id}', '${t.name}')\">删除</button></td></tr>`;\n"
         << u8"            });\n"
         << u8"            html += '</table>';\n"
         << u8"            document.getElementById('teams-table').innerHTML = html;\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function filterTeams() {\n"
         << u8"            const keyword = document.getElementById('teamSearch').value.toLowerCase();\n"
         << u8"            const filtered = teamsData.filter(t => \n"
         << u8"                t.name.toLowerCase().includes(keyword) || \n"
         << u8"                (t.coach && t.coach.toLowerCase().includes(keyword))\n"
         << u8"            );\n"
         << u8"            renderTeamsTable(filtered);\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function sortTeams() {\n"
         << u8"            const sortBy = document.getElementById('teamSort').value;\n"
         << u8"            const sorted = [...teamsData].sort((a, b) => {\n"
         << u8"                if (sortBy === 'name') return a.name.localeCompare(b.name);\n"
         << u8"                if (sortBy === 'coach') return (a.coach || '').localeCompare(b.coach || '');\n"
         << u8"                if (sortBy === 'players') return (b.players?.length || 0) - (a.players?.length || 0);\n"
         << u8"                return a.id.localeCompare(b.id);\n"
         << u8"            });\n"
         << u8"            renderTeamsTable(sorted);\n"
         << u8"        }\n"
         << "        \n"
         << u8"        async function loadMatches() {\n"
         << u8"            try {\n"
         << u8"                const res = await fetch('/api/matches');\n"
         << u8"                const data = await res.json();\n"
         << u8"                matchesData = data.matches;\n"
         << u8"                renderMatchesTable(matchesData);\n"
         << u8"            } catch (e) {\n"
         << u8"                document.getElementById('matches-table').innerHTML = '<p>加载失败</p>';\n"
         << u8"            }\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function renderMatchesTable(matches) {\n"
         << u8"            const today = new Date();\n"
         << u8"            today.setHours(0, 0, 0, 0);\n"
         << u8"            let html = '<table><tr><th>ID</th><th>轮次</th><th>日期</th><th>主队</th><th>比分</th><th>客队</th><th>状态</th><th>操作</th></tr>';\n"
         << u8"            matches.forEach((m, idx) => {\n"
         << u8"                const matchDate = new Date(m.date);\n"
         << u8"                matchDate.setHours(0, 0, 0, 0);\n"
         << u8"                let statusClass, statusText, statusIcon;\n"
         << u8"                if (m.status === 'COMPLETED') {\n"
         << u8"                    statusClass = 'status-completed';\n"
         << u8"                    statusText = '已结束';\n"
         << u8"                    statusIcon = 'completed';\n"
         << u8"                } else if (matchDate < today) {\n"
         << u8"                    statusClass = 'status-ongoing';\n"
         << u8"                    statusText = '待录入';\n"
         << u8"                    statusIcon = 'ongoing';\n"
         << u8"                } else if (matchDate.getTime() === today.getTime()) {\n"
         << u8"                    statusClass = 'status-ongoing';\n"
         << u8"                    statusText = '进行中';\n"
         << u8"                    statusIcon = 'ongoing';\n"
         << u8"                } else {\n"
         << u8"                    statusClass = 'status-scheduled';\n"
         << u8"                    statusText = '未开始';\n"
         << u8"                    statusIcon = 'scheduled';\n"
         << u8"                }\n"
         << u8"                const homeInitial = m.homeTeamName.charAt(0);\n"
         << u8"                const awayInitial = m.awayTeamName.charAt(0);\n"
         << u8"                const score = m.status === 'COMPLETED' ? `<span class=\"match-score\">${m.homeScore} - ${m.awayScore}</span>` : '<span class=\"match-vs\">vs</span>';\n"
         << u8"                const homeTeamDisplay = `<span class=\"team-badge\">${homeInitial}</span>${m.homeTeamName}`;\n"
         << u8"                const awayTeamDisplay = `<span class=\"team-badge\">${awayInitial}</span>${m.awayTeamName}`;\n"
         << u8"                const statusDisplay = `<span class=\"status-icon ${statusIcon}\"></span><span class=\"${statusClass}\">${statusText}</span>`;\n"
         << u8"                const canRecord = m.status !== 'COMPLETED' && matchDate <= today;\n"
         << u8"                const actionBtn = canRecord ? `<button class=\"btn\" onclick=\"showScoreModal('${m.id}', '${m.homeTeamName}', '${m.awayTeamName}')\">录入比分</button>` : '';\n"
         << u8"                html += `<tr style=\"animation-delay:${idx * 0.03}s\"><td>${m.id}</td><td>第${m.round}轮</td><td>${m.date}</td><td>${homeTeamDisplay}</td><td style=\"text-align:center;\">${score}</td><td>${awayTeamDisplay}</td><td>${statusDisplay}</td><td>${actionBtn}<button class=\"btn btn-danger\" onclick=\"showDeleteMatchConfirm('${m.id}')\">删除</button></td></tr>`;\n"
         << u8"            });\n"
         << u8"            html += '</table>';\n"
         << u8"            document.getElementById('matches-table').innerHTML = html;\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function filterMatches() {\n"
         << u8"            const keyword = document.getElementById('matchSearch').value.toLowerCase();\n"
         << u8"            const filtered = matchesData.filter(m => \n"
         << u8"                m.homeTeamName.toLowerCase().includes(keyword) || \n"
         << u8"                m.awayTeamName.toLowerCase().includes(keyword) ||\n"
         << u8"                (m.venue && m.venue.toLowerCase().includes(keyword))\n"
         << u8"            );\n"
         << u8"            renderMatchesTable(filtered);\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function sortMatches() {\n"
         << u8"            const sortBy = document.getElementById('matchSort').value;\n"
         << u8"            const sorted = [...matchesData].sort((a, b) => {\n"
         << u8"                if (sortBy === 'date') return a.date.localeCompare(b.date);\n"
         << u8"                if (sortBy === 'round') return a.round - b.round;\n"
         << u8"                if (sortBy === 'status') {\n"
         << u8"                    const order = {'COMPLETED': 0, 'SCHEDULED': 1};\n"
         << u8"                    return (order[a.status] || 2) - (order[b.status] || 2);\n"
         << u8"                }\n"
         << u8"                return 0;\n"
         << u8"            });\n"
         << u8"            renderMatchesTable(sorted);\n"
         << u8"        }\n"
         << "        \n"
         << u8"        async function loadStats() {\n"
         << u8"            try {\n"
         << u8"                const res = await fetch('/api/stats');\n"
         << u8"                const data = await res.json();\n"
         << u8"                // Fetch standings for additional visualizations\n"
         << u8"                const standingsRes = await fetch('/api/standings');\n"
         << u8"                const standingsData = await standingsRes.json();\n"
         << u8"                const standings = standingsData.standings || [];\n"
         << u8"                \n"
         << u8"                // Calculate win/draw/loss totals\n"
         << u8"                let totalWins = 0, totalDraws = 0, totalLosses = 0;\n"
         << u8"                standings.forEach(s => { totalWins += s.won; totalDraws += s.drawn; totalLosses += s.lost; });\n"
         << u8"                totalDraws = totalDraws / 2; // Each draw counted twice\n"
         << u8"                const totalResults = totalWins + totalDraws;\n"
         << u8"                \n"
         << u8"                document.getElementById('stats-content').innerHTML = `\n"
         << u8"                    <div class=\"stat-card highlight\">\n"
         << u8"                        <div class=\"icon trophy-icon\">&#127942;</div>\n"
         << u8"                        <div class=\"value\">${data.topTeam || '-'}</div>\n"
         << u8"                        <div class=\"label\">领头羊</div>\n"
         << u8"                    </div>\n"
         << u8"                    <div class=\"stat-card\">\n"
         << u8"                        <div class=\"icon\">&#9917;</div>\n"
         << u8"                        <div class=\"value\">${data.totalMatches}</div>\n"
         << u8"                        <div class=\"label\">总场次</div>\n"
         << u8"                    </div>\n"
         << u8"                    <div class=\"stat-card\">\n"
         << u8"                        <div class=\"icon\">&#127945;</div>\n"
         << u8"                        <div class=\"value\">${data.totalGoals}</div>\n"
         << u8"                        <div class=\"label\">总进球</div>\n"
         << u8"                    </div>\n"
         << u8"                    <div class=\"stat-card\">\n"
         << u8"                        <div class=\"icon\">&#128202;</div>\n"
         << u8"                        <div class=\"value\">${data.avgGoals}</div>\n"
         << u8"                        <div class=\"label\">场均进球</div>\n"
         << u8"                    </div>\n"
         << u8"                    <div class=\"stat-card\">\n"
         << u8"                        <div class=\"icon\">&#9889;</div>\n"
         << u8"                        <div class=\"value\">${data.topScorer || '-'}</div>\n"
         << u8"                        <div class=\"label\">最强攻击</div>\n"
         << u8"                    </div>\n"
         << u8"                    <div class=\"stat-card\">\n"
         << u8"                        <div class=\"icon\">&#128737;</div>\n"
         << u8"                        <div class=\"value\">${data.bestDefense || '-'}</div>\n"
         << u8"                        <div class=\"label\">最佳防守</div>\n"
         << u8"                    </div>\n"
         << u8"                `;\n"
         << u8"                // Render visualizations\n"
         << u8"                renderStatsCharts(standings, totalWins, totalDraws);\n"
         << u8"            } catch (e) {\n"
         << u8"                document.getElementById('stats-content').innerHTML = '<p>加载失败</p>';\n"
         << u8"            }\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function renderStatsCharts(standings, totalWins, totalDraws) {\n"
         << u8"            const total = totalWins + totalDraws;\n"
         << u8"            const winPct = total > 0 ? (totalWins / total * 100).toFixed(1) : 0;\n"
         << u8"            const drawPct = total > 0 ? (totalDraws / total * 100).toFixed(1) : 0;\n"
         << u8"            \n"
         << u8"            // SVG Donut Chart for Win/Draw ratio\n"
         << u8"            const circumference = 2 * Math.PI * 45;\n"
         << u8"            const winDash = (totalWins / Math.max(total, 1)) * circumference;\n"
         << u8"            const drawDash = (totalDraws / Math.max(total, 1)) * circumference;\n"
         << u8"            \n"
         << u8"            let chartHtml = '<div style=\"display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:20px;margin-top:20px;\">';\n"
         << u8"            \n"
         << u8"            // Donut Chart\n"
         << u8"            chartHtml += '<div class=\"chart-container\">';\n"
         << u8"            chartHtml += '<div class=\"chart-title\">&#128200; 比赛结果分布</div>';\n"
         << u8"            chartHtml += '<div class=\"donut-chart\">';\n"
         << u8"            chartHtml += `<svg width=\"150\" height=\"150\" viewBox=\"0 0 100 100\">`;\n"
         << u8"            chartHtml += `<circle cx=\"50\" cy=\"50\" r=\"45\" fill=\"none\" stroke=\"#e9ecef\" stroke-width=\"10\"/>`;\n"
         << u8"            chartHtml += `<circle class=\"donut-segment\" cx=\"50\" cy=\"50\" r=\"45\" fill=\"none\" stroke=\"#28a745\" stroke-width=\"10\" stroke-dasharray=\"${winDash} ${circumference}\" stroke-linecap=\"round\"/>`;\n"
         << u8"            chartHtml += `<circle class=\"donut-segment\" cx=\"50\" cy=\"50\" r=\"45\" fill=\"none\" stroke=\"#e6a23c\" stroke-width=\"10\" stroke-dasharray=\"${drawDash} ${circumference}\" stroke-dashoffset=\"-${winDash}\" stroke-linecap=\"round\"/>`;\n"
         << u8"            chartHtml += '</svg>';\n"
         << u8"            chartHtml += `<div class=\"donut-center\"><div class=\"donut-value\">${total}</div><div class=\"donut-label\">场比赛</div></div>`;\n"
         << u8"            chartHtml += '</div>';\n"
         << u8"            chartHtml += '<div class=\"chart-legend\">';\n"
         << u8"            chartHtml += `<div class=\"legend-item\"><span class=\"legend-color\" style=\"background:#28a745\"></span>分胜负 ${totalWins}场 (${winPct}%)</div>`;\n"
         << u8"            chartHtml += `<div class=\"legend-item\"><span class=\"legend-color\" style=\"background:#e6a23c\"></span>平局 ${Math.round(totalDraws)}场 (${drawPct}%)</div>`;\n"
         << u8"            chartHtml += '</div></div>';\n"
         << u8"            \n"
         << u8"            // Goals Bar Chart\n"
         << u8"            const top5 = standings.slice(0, 5);\n"
         << u8"            const maxGoals = Math.max(...top5.map(s => s.goalsFor), 1);\n"
         << u8"            chartHtml += '<div class=\"chart-container\">';\n"
         << u8"            chartHtml += '<div class=\"chart-title\">&#9918; 进球榜TOP5</div>';\n"
         << u8"            chartHtml += '<div style=\"padding:10px 0;\">';\n"
         << u8"            top5.forEach((s, idx) => {\n"
         << u8"                const pct = (s.goalsFor / maxGoals * 100).toFixed(0);\n"
         << u8"                const colors = ['#1a5f2a', '#28a745', '#48bb78', '#68d391', '#9ae6b4'];\n"
         << u8"                chartHtml += `<div style=\"display:flex;align-items:center;margin-bottom:12px;animation:fadeInUp 0.3s ease forwards;animation-delay:${idx * 0.1}s;opacity:0;\">`;\n"
         << u8"                chartHtml += `<span style=\"width:24px;height:24px;background:${colors[idx]};border-radius:50%;display:flex;align-items:center;justify-content:center;color:white;font-size:12px;font-weight:bold;margin-right:10px;\">${idx + 1}</span>`;\n"
         << u8"                chartHtml += `<span style=\"width:80px;font-size:13px;color:#333;\">${s.teamName.substring(0,5)}</span>`;\n"
         << u8"                chartHtml += `<div style=\"flex:1;height:20px;background:#e9ecef;border-radius:10px;overflow:hidden;margin:0 10px;\">`;\n"
         << u8"                chartHtml += `<div style=\"width:${pct}%;height:100%;background:linear-gradient(90deg,${colors[idx]},${colors[Math.min(idx+1,4)]});border-radius:10px;transition:width 0.8s ease;\"></div>`;\n"
         << u8"                chartHtml += '</div>';\n"
         << u8"                chartHtml += `<span style=\"font-weight:bold;color:#1a5f2a;min-width:30px;\">${s.goalsFor}</span>`;\n"
         << u8"                chartHtml += '</div>';\n"
         << u8"            });\n"
         << u8"            chartHtml += '</div></div>';\n"
         << u8"            chartHtml += '</div>';\n"
         << u8"            \n"
         << u8"            document.getElementById('stats-charts').innerHTML = chartHtml;\n"
         << u8"        }\n"
         << "        \n"
         << "        function showAddTeamModal() {\n"
         << "            document.getElementById('teamModal').classList.add('show');\n"
         << "        }\n"
         << "        \n"
         << u8"        // Custom Select Functions\n"
         << u8"        function toggleSelect(selectId) {\n"
         << u8"            const select = document.getElementById(selectId);\n"
         << u8"            const isOpen = select.classList.contains('open');\n"
         << u8"            // Close all other selects\n"
         << u8"            document.querySelectorAll('.custom-select.open').forEach(s => s.classList.remove('open'));\n"
         << u8"            if (!isOpen) {\n"
         << u8"                select.classList.add('open');\n"
         << u8"            }\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function selectOption(selectId, hiddenInputId, value, text) {\n"
         << u8"            const select = document.getElementById(selectId);\n"
         << u8"            const trigger = select.querySelector('.select-trigger');\n"
         << u8"            const hiddenInput = document.getElementById(hiddenInputId);\n"
         << u8"            \n"
         << u8"            trigger.innerHTML = `<span>${text}</span>`;\n"
         << u8"            hiddenInput.value = value;\n"
         << u8"            select.classList.remove('open');\n"
         << u8"            \n"
         << u8"            // Update selected state\n"
         << u8"            select.querySelectorAll('.select-option').forEach(opt => {\n"
         << u8"                opt.classList.toggle('selected', opt.dataset.value === value);\n"
         << u8"            });\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        // Sort Select Function for toolbar sort dropdowns\n"
         << u8"        function selectSortOption(selectId, value, text, callback) {\n"
         << u8"            const select = document.getElementById(selectId);\n"
         << u8"            const trigger = select.querySelector('.select-trigger');\n"
         << u8"            \n"
         << u8"            // Update trigger text\n"
         << u8"            trigger.innerHTML = `<span>${text}</span>`;\n"
         << u8"            \n"
         << u8"            // Update hidden input (id is selectId without 'Select' suffix)\n"
         << u8"            const inputId = selectId.replace('Select', '');\n"
         << u8"            const hiddenInput = document.getElementById(inputId);\n"
         << u8"            if (hiddenInput) hiddenInput.value = value;\n"
         << u8"            \n"
         << u8"            // Update selected state\n"
         << u8"            select.querySelectorAll('.select-option').forEach(opt => {\n"
         << u8"                opt.classList.toggle('selected', opt.textContent === text);\n"
         << u8"            });\n"
         << u8"            \n"
         << u8"            // Close dropdown\n"
         << u8"            select.classList.remove('open');\n"
         << u8"            \n"
         << u8"            // Execute callback\n"
         << u8"            if (typeof callback === 'function') callback();\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        function populateCustomSelect(selectId, hiddenInputId, dropdownId, options, placeholder) {\n"
         << u8"            const dropdown = document.getElementById(dropdownId);\n"
         << u8"            const trigger = document.querySelector(`#${selectId} .select-trigger`);\n"
         << u8"            \n"
         << u8"            dropdown.innerHTML = options.map(opt => \n"
         << u8"                `<div class=\"select-option\" data-value=\"${opt.id}\" onclick=\"selectOption('${selectId}', '${hiddenInputId}', '${opt.id}', '${opt.name}')\">${opt.name}</div>`\n"
         << u8"            ).join('');\n"
         << u8"            \n"
         << u8"            trigger.innerHTML = `<span class=\"select-placeholder\">${placeholder}</span>`;\n"
         << u8"            document.getElementById(hiddenInputId).value = '';\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        // Close select when clicking outside\n"
         << u8"        document.addEventListener('click', function(e) {\n"
         << u8"            if (!e.target.closest('.custom-select')) {\n"
         << u8"                document.querySelectorAll('.custom-select.open').forEach(s => s.classList.remove('open'));\n"
         << u8"            }\n"
         << u8"        });\n"
         << "        \n"
         << "        async function showAddMatchModal() {\n"
         << "            await loadTeams();\n"
         << u8"            populateCustomSelect('homeTeamSelect', 'homeTeam', 'homeTeamDropdown', teamsData, '请选择主队');\n"
         << u8"            populateCustomSelect('awayTeamSelect', 'awayTeam', 'awayTeamDropdown', teamsData, '请选择客队');\n"
         << "            document.getElementById('matchModal').classList.add('show');\n"
         << "        }\n"
         << "        \n"
         << "        function showScoreModal(matchId, homeName, awayName) {\n"
         << "            document.getElementById('scoreMatchId').value = matchId;\n"
         << "            document.getElementById('homeTeamLabel').textContent = homeName;\n"
         << "            document.getElementById('awayTeamLabel').textContent = awayName;\n"
         << "            document.getElementById('homeScore').value = 0;\n"
         << "            document.getElementById('awayScore').value = 0;\n"
         << "            document.getElementById('scoreModal').classList.add('show');\n"
         << "        }\n"
         << "        \n"
         << "        function closeModal(id) {\n"
         << "            document.getElementById(id).classList.remove('show');\n"
         << "            // 关闭球员管理弹窗时刷新球队列表\n"
         << "            if (id === 'playersModal') {\n"
         << "                loadTeams();\n"
         << "            }\n"
         << "        }\n"
         << "        \n"
         << u8"        // Delete Team Confirm\n"
         << u8"        function showDeleteTeamConfirm(id, name) {\n"
         << u8"            showConfirm(\n"
         << u8"                '删除球队',\n"
         << u8"                `确定要删除球队 \"${name}\" 吗？此操作无法撤销。`,\n"
         << u8"                'danger',\n"
         << u8"                async () => {\n"
         << u8"                    await fetch(`/api/teams/${id}`, {method: 'DELETE'});\n"
         << u8"                    loadTeams();\n"
         << u8"                }\n"
         << u8"            );\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        // Delete Match Confirm\n"
         << u8"        function showDeleteMatchConfirm(id) {\n"
         << u8"            showConfirm(\n"
         << u8"                '删除比赛',\n"
         << u8"                '确定要删除此场比赛吗？此操作无法撤销。',\n"
         << u8"                'danger',\n"
         << u8"                async () => {\n"
         << u8"                    await fetch(`/api/matches/${id}`, {method: 'DELETE'});\n"
         << u8"                    loadMatches();\n"
         << u8"                }\n"
         << u8"            );\n"
         << u8"        }\n"
         << u8"        \n"
         << u8"        // Generate Schedule Confirm\n"
         << u8"        function showGenerateScheduleConfirm() {\n"
         << u8"            showConfirm(\n"
         << u8"                '生成赛程',\n"
         << u8"                '将为所有球队生成主客双循环赛程。现有比赛将被清空。是否继续？',\n"
         << u8"                'warning',\n"
         << u8"                async () => {\n"
         << u8"                    await fetch('/api/schedule/generate', {method: 'POST'});\n"
         << u8"                    loadMatches();\n"
         << u8"                }\n"
         << u8"            );\n"
         << u8"        }\n"
         << "        \n"
         << "        async function submitTeam(e) {\n"
         << "            e.preventDefault();\n"
         << "            const name = document.getElementById('teamName').value;\n"
         << "            const coach = document.getElementById('teamCoach').value;\n"
         << "            await fetch('/api/teams', {\n"
         << "                method: 'POST',\n"
         << "                headers: {'Content-Type': 'application/json'},\n"
         << "                body: JSON.stringify({name, coach})\n"
         << "            });\n"
         << "            closeModal('teamModal');\n"
         << "            document.getElementById('teamForm').reset();\n"
         << "            loadTeams();\n"
         << "        }\n"
         << "        \n"
         << "        async function submitMatch(e) {\n"
         << "            e.preventDefault();\n"
         << "            const data = {\n"
         << "                homeTeamId: document.getElementById('homeTeam').value,\n"
         << "                awayTeamId: document.getElementById('awayTeam').value,\n"
         << "                date: document.getElementById('matchDate').value,\n"
         << "                venue: document.getElementById('matchVenue').value,\n"
         << "                round: parseInt(document.getElementById('matchRound').value)\n"
         << "            };\n"
         << "            await fetch('/api/matches', {\n"
         << "                method: 'POST',\n"
         << "                headers: {'Content-Type': 'application/json'},\n"
         << "                body: JSON.stringify(data)\n"
         << "            });\n"
         << "            closeModal('matchModal');\n"
         << "            document.getElementById('matchForm').reset();\n"
         << "            loadMatches();\n"
         << "        }\n"
         << "        \n"
         << "        async function submitScore(e) {\n"
         << "            e.preventDefault();\n"
         << "            const matchId = document.getElementById('scoreMatchId').value;\n"
         << "            const homeScore = parseInt(document.getElementById('homeScore').value);\n"
         << "            const awayScore = parseInt(document.getElementById('awayScore').value);\n"
         << "            await fetch(`/api/matches/${matchId}/result`, {\n"
         << "                method: 'POST',\n"
         << "                headers: {'Content-Type': 'application/json'},\n"
         << "                body: JSON.stringify({homeScore, awayScore})\n"
         << "            });\n"
         << "            closeModal('scoreModal');\n"
         << "            loadMatches();\n"
         << "            loadStandings();\n"
         << "        }\n"
         << "        \n"
         << "        // Close modal on outside click\n"
         << "        document.querySelectorAll('.modal').forEach(modal => {\n"
         << "            modal.addEventListener('click', (e) => {\n"
         << "                if (e.target === modal) {\n"
         << "                    modal.classList.remove('show');\n"
         << "                    if (modal.id === 'confirmModal') {\n"
         << "                        pendingConfirmAction = null;\n"
         << "                    }\n"
         << "                }\n"
         << "            });\n"
         << "        });\n"
         << "        \n"
         << "        // Close modal on Escape key\n"
         << "        document.addEventListener('keydown', (e) => {\n"
         << "            if (e.key === 'Escape') {\n"
         << "                document.querySelectorAll('.modal.show').forEach(modal => {\n"
         << "                    modal.classList.remove('show');\n"
         << "                });\n"
         << "                pendingConfirmAction = null;\n"
         << "            }\n"
         << "        });\n"
         << "        \n"
         << "        // ==================== 登录功能 ====================\n"
         << "        let currentUser = null;\n"
         << "        let authToken = localStorage.getItem('authToken');\n"
         << "        \n"
         << "        function showLoginPage() {\n"
         << "            document.getElementById('loginContainer').classList.remove('hidden');\n"
         << "            document.getElementById('mainContainer').classList.remove('show');\n"
         << "            document.getElementById('loginUsername').focus();\n"
         << "        }\n"
         << "        \n"
         << "        function hideLoginPage() {\n"
         << "            document.getElementById('loginContainer').classList.add('hidden');\n"
         << "            document.getElementById('mainContainer').classList.add('show');\n"
         << "            document.getElementById('loginError').classList.remove('show');\n"
         << "            document.getElementById('loginForm').reset();\n"
         << "            // 登录成功后加载数据\n"
         << "            loadStandings();\n"
         << "        }\n"
         << "        \n"
         << "        async function handleLogin(e) {\n"
         << "            e.preventDefault();\n"
         << "            const username = document.getElementById('loginUsername').value;\n"
         << "            const password = document.getElementById('loginPassword').value;\n"
         << "            const errorEl = document.getElementById('loginError');\n"
         << "            \n"
         << "            try {\n"
         << "                const res = await fetch('/api/auth/login', {\n"
         << "                    method: 'POST',\n"
         << "                    headers: {'Content-Type': 'application/json'},\n"
         << "                    body: JSON.stringify({username, password})\n"
         << "                });\n"
         << "                const data = await res.json();\n"
         << "                \n"
         << "                if (data.success && data.token) {\n"
         << "                    authToken = data.token;\n"
         << "                    currentUser = data.user;\n"
         << "                    localStorage.setItem('authToken', authToken);\n"
         << "                    updateUserStatus();\n"
         << "                    hideLoginPage();\n"
         << "                } else {\n"
         << "                    errorEl.textContent = data.error || '登录失败';\n"
         << "                    errorEl.classList.add('show');\n"
         << "                }\n"
         << "            } catch (err) {\n"
         << "                errorEl.textContent = '网络错误，请稍后重试';\n"
         << "                errorEl.classList.add('show');\n"
         << "            }\n"
         << "        }\n"
         << "        \n"
         << "        async function handleLogout() {\n"
         << "            try {\n"
         << "                await fetch('/api/auth/logout', {\n"
         << "                    method: 'POST',\n"
         << "                    headers: {\n"
         << "                        'Content-Type': 'application/json',\n"
         << "                        'Authorization': 'Bearer ' + authToken\n"
         << "                    }\n"
         << "                });\n"
         << "            } catch (err) {\n"
         << "                console.error('Logout error:', err);\n"
         << "            }\n"
         << "            \n"
         << "            authToken = null;\n"
         << "            currentUser = null;\n"
         << "            localStorage.removeItem('authToken');\n"
         << "            updateUserStatus();\n"
         << "            showLoginPage();\n"
         << "        }\n"
         << "        \n"
         << "        function updateUserStatus() {\n"
         << "            const statusEl = document.getElementById('userStatus');\n"
         << "            \n"
         << "            if (currentUser) {\n"
         << "                const roleText = '管理员';\n"
         << "                statusEl.innerHTML = `\n"
         << "                    <div class=\"user-info\">\n"
         << "                        <div class=\"user-avatar\">${currentUser.username.charAt(0).toUpperCase()}</div>\n"
         << "                        <div>\n"
         << "                            <div class=\"user-name\">${currentUser.username}</div>\n"
         << "                            <div class=\"user-role\">${roleText}</div>\n"
         << "                        </div>\n"
         << "                    </div>\n"
         << "                    <button class=\"btn btn-logout\" onclick=\"handleLogout()\">退出</button>\n"
         << "                `;\n"
         << "            } else {\n"
         << "                statusEl.innerHTML = `<button class=\"btn btn-login\" onclick=\"showLoginPage()\">登录</button>`;\n"
         << "            }\n"
         << "        }\n"
         << "        \n"
         << "        async function checkAuth() {\n"
         << "            if (!authToken) {\n"
         << "                // 未登录，显示登录页面\n"
         << "                showLoginPage();\n"
         << "                return;\n"
         << "            }\n"
         << "            \n"
         << "            try {\n"
         << "                const res = await fetch('/api/auth/me', {\n"
         << "                    headers: {'Authorization': 'Bearer ' + authToken}\n"
         << "                });\n"
         << "                const data = await res.json();\n"
         << "                \n"
         << "                if (data.isLoggedIn && data.user) {\n"
         << "                    currentUser = data.user;\n"
         << "                    updateUserStatus();\n"
         << "                    hideLoginPage();\n"
         << "                } else {\n"
         << "                    authToken = null;\n"
         << "                    currentUser = null;\n"
         << "                    localStorage.removeItem('authToken');\n"
         << "                    showLoginPage();\n"
         << "                }\n"
         << "            } catch (err) {\n"
         << "                authToken = null;\n"
         << "                currentUser = null;\n"
         << "                localStorage.removeItem('authToken');\n"
         << "                showLoginPage();\n"
         << "            }\n"
         << "        }\n"
         << "        \n"
         << "        // 初始化\n"
         << "        checkAuth();\n"
         << "    </script>\n"
         << "    \n"
         << u8"    <!-- 登录页面 -->\n"
         << u8"    <div id=\"loginContainer\" class=\"login-container\">\n"
         << u8"        <div class=\"login-box\">\n"
         << u8"            <div class=\"login-header\">\n"
         << u8"                <h2>⚽ 登录系统</h2>\n"
         << u8"                <p>足球联赛积分管理系统</p>\n"
         << u8"            </div>\n"
         << u8"            <form id=\"loginForm\" class=\"login-form\" onsubmit=\"handleLogin(event)\">\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>用户名</label>\n"
         << u8"                    <input type=\"text\" id=\"loginUsername\" placeholder=\"请输入用户名\" required autocomplete=\"username\">\n"
         << u8"                </div>\n"
         << u8"                <div class=\"form-group\">\n"
         << u8"                    <label>密码</label>\n"
         << u8"                    <input type=\"password\" id=\"loginPassword\" placeholder=\"请输入密码\" required autocomplete=\"current-password\">\n"
         << u8"                </div>\n"
         << u8"                <button type=\"submit\" class=\"btn btn-submit\">登录</button>\n"
         << u8"                <div id=\"loginError\" class=\"login-error\"></div>\n"
         << u8"            </form>\n"
         << u8"        </div>\n"
         << u8"    </div>\n"
         << "</body>\n"
         << "</html>\n";
    
    response.setHtml(html.str());
    return response;
}

HttpResponse WebServer::handleGetTeams(const HttpRequest& request) {
    HttpResponse response;
    
    if (!m_teamManager) {
        response.setStatus(500, "Internal Server Error");
        response.setJson("{\"error\": \"Team manager not initialized\"}");
        return response;
    }
    
    std::ostringstream json;
    json << "{\"teams\": [";
    
    const auto& teams = m_teamManager->getAllTeams();
    for (size_t i = 0; i < teams.size(); ++i) {
        if (i > 0) json << ",";
        json << teamToJson(teams[i]);
    }
    
    json << "]}";
    response.setJson(json.str());
    return response;
}

HttpResponse WebServer::handleGetTeam(const HttpRequest& request) {
    HttpResponse response;
    
    // 提取ID: /api/teams/{id}
    std::string id = request.path.substr(11);  // "/api/teams/" = 11 chars
    
    const Team* team = m_teamManager->findTeamById(id);
    if (!team) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Team not found\"}");
        return response;
    }
    
    response.setJson(teamToJson(*team));
    return response;
}

HttpResponse WebServer::handleAddTeam(const HttpRequest& request) {
    HttpResponse response;
    
    std::string name = parseJsonValue(request.body, "name");
    std::string coach = parseJsonValue(request.body, "coach");
    
    if (name.empty()) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"Name is required\"}");
        return response;
    }
    
    Team team(m_teamManager->generateNewId(), name, coach, "");
    
    if (m_teamManager->addTeam(team)) {
        m_teamManager->saveToCSV(Config::getTeamsPath());
        response.setStatus(201, "Created");
        response.setJson(teamToJson(team));
    } else {
        response.setStatus(500, "Internal Server Error");
        response.setJson("{\"error\": \"Failed to add team\"}");
    }
    
    return response;
}

HttpResponse WebServer::handleUpdateTeam(const HttpRequest& request) {
    HttpResponse response;
    
    std::string id = request.path.substr(11);  // "/api/teams/" = 11 chars
    
    Team* team = m_teamManager->findTeamById(id);
    if (!team) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Team not found\"}");
        return response;
    }
    
    std::string name = parseJsonValue(request.body, "name");
    std::string coach = parseJsonValue(request.body, "coach");
    
    if (!name.empty()) team->setName(name);
    if (!coach.empty()) team->setCoach(coach);
    
    m_teamManager->saveToCSV("data/teams.csv");
    response.setJson(teamToJson(*team));
    return response;
}

HttpResponse WebServer::handleDeleteTeam(const HttpRequest& request) {
    HttpResponse response;
    
    std::string id = request.path.substr(11);  // "/api/teams/" = 11 chars
    
    if (m_teamManager->removeTeam(id)) {
        m_teamManager->saveToCSV(Config::getTeamsPath());
        response.setJson("{\"success\": true}");
    } else {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Team not found\"}");
    }
    
    return response;
}

HttpResponse WebServer::handleGetMatches(const HttpRequest& request) {
    HttpResponse response;
    
    std::ostringstream json;
    json << "{\"matches\": [";
    
    const auto& matches = m_matchManager->getAllMatches();
    for (size_t i = 0; i < matches.size(); ++i) {
        if (i > 0) json << ",";
        json << matchToJson(matches[i]);
    }
    
    json << "]}";
    response.setJson(json.str());
    return response;
}

HttpResponse WebServer::handleGetMatch(const HttpRequest& request) {
    HttpResponse response;
    
    std::string id = request.path.substr(13);  // "/api/matches/" = 13 chars
    
    const Match* match = m_matchManager->findMatchById(id);
    if (!match) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Match not found\"}");
        return response;
    }
    
    response.setJson(matchToJson(*match));
    return response;
}

HttpResponse WebServer::handleAddMatch(const HttpRequest& request) {
    HttpResponse response;
    
    std::string homeTeamId = parseJsonValue(request.body, "homeTeamId");
    std::string awayTeamId = parseJsonValue(request.body, "awayTeamId");
    std::string date = parseJsonValue(request.body, "date");
    std::string venue = parseJsonValue(request.body, "venue");
    std::string roundStr = parseJsonValue(request.body, "round");
    
    if (homeTeamId.empty() || awayTeamId.empty()) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"Home and away teams are required\"}");
        return response;
    }
    
    Match match(m_matchManager->generateNewId(), homeTeamId, awayTeamId, date);
    match.setVenue(venue);
    if (!roundStr.empty()) {
        match.setRound(std::stoi(roundStr));
    }
    
    if (m_matchManager->addMatch(match)) {
        m_matchManager->saveToCSV(Config::getMatchesPath());
        response.setStatus(201, "Created");
        response.setJson(matchToJson(match));
    } else {
        response.setStatus(500, "Internal Server Error");
        response.setJson("{\"error\": \"Failed to add match\"}");
    }
    
    return response;
}

HttpResponse WebServer::handleUpdateMatch(const HttpRequest& request) {
    HttpResponse response;
    
    std::string id = request.path.substr(13);  // "/api/matches/" = 13 chars
    
    Match* match = m_matchManager->findMatchById(id);
    if (!match) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Match not found\"}");
        return response;
    }
    
    std::string date = parseJsonValue(request.body, "date");
    std::string venue = parseJsonValue(request.body, "venue");
    
    if (!date.empty()) match->setDate(date);
    if (!venue.empty()) match->setVenue(venue);
    
    m_matchManager->saveToCSV(Config::getMatchesPath());
    response.setJson(matchToJson(*match));
    return response;
}

HttpResponse WebServer::handleDeleteMatch(const HttpRequest& request) {
    HttpResponse response;
    
    std::string id = request.path.substr(13);  // "/api/matches/" = 13 chars
    
    if (m_matchManager->removeMatch(id)) {
        m_matchManager->saveToCSV(Config::getMatchesPath());
        response.setJson("{\"success\": true}");
    } else {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Match not found\"}");
    }
    
    return response;
}

HttpResponse WebServer::handleRecordResult(const HttpRequest& request) {
    HttpResponse response;
    
    // 提取ID: /api/matches/{id}/result
    std::string path = request.path;
    size_t start = 13;  // "/api/matches/" = 13 chars
    size_t end = path.find("/result");
    std::string id = path.substr(start, end - start);
    
    Match* match = m_matchManager->findMatchById(id);
    if (!match) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Match not found\"}");
        return response;
    }
    
    std::string homeScoreStr = parseJsonValue(request.body, "homeScore");
    std::string awayScoreStr = parseJsonValue(request.body, "awayScore");
    
    int homeScore = homeScoreStr.empty() ? 0 : std::stoi(homeScoreStr);
    int awayScore = awayScoreStr.empty() ? 0 : std::stoi(awayScoreStr);
    
    match->setResult(homeScore, awayScore);
    m_matchManager->saveToCSV(Config::getMatchesPath());
    
    response.setJson(matchToJson(*match));
    return response;
}

HttpResponse WebServer::handleGetStandings(const HttpRequest& request) {
    HttpResponse response;
    
    m_leagueTable->calculate(*m_teamManager, *m_matchManager);
    
    std::ostringstream json;
    json << "{\"standings\": [";
    
    const auto& standings = m_leagueTable->getStandings();
    for (size_t i = 0; i < standings.size(); ++i) {
        if (i > 0) json << ",";
        json << standingToJson(standings[i]);
    }
    
    json << "]}";
    response.setJson(json.str());
    return response;
}

HttpResponse WebServer::handleGetStats(const HttpRequest& request) {
    HttpResponse response;
    
    m_leagueTable->calculate(*m_teamManager, *m_matchManager);
    
    int totalMatches = m_leagueTable->getTotalMatches();
    int totalGoals = m_leagueTable->getTotalGoals();
    double avgGoals = m_leagueTable->getAverageGoalsPerMatch();
    
    std::string topTeamId = m_leagueTable->getTopTeamId();
    std::string topScorerId = m_leagueTable->getTopScoringTeamId();
    std::string bestDefenseId = m_leagueTable->getBestDefenseTeamId();
    
    const Team* topTeam = m_teamManager->findTeamById(topTeamId);
    const Team* topScorer = m_teamManager->findTeamById(topScorerId);
    const Team* bestDefense = m_teamManager->findTeamById(bestDefenseId);
    
    std::ostringstream json;
    json << "{";
    json << "\"totalMatches\": " << totalMatches << ",";
    json << "\"totalGoals\": " << totalGoals << ",";
    json << "\"avgGoals\": \"" << std::fixed << std::setprecision(2) << avgGoals << "\",";
    json << "\"topTeam\": \"" << (topTeam ? topTeam->getName() : "") << "\",";
    json << "\"topScorer\": \"" << (topScorer ? topScorer->getName() : "") << "\",";
    json << "\"bestDefense\": \"" << (bestDefense ? bestDefense->getName() : "") << "\"";
    json << "}";
    
    response.setJson(json.str());
    return response;
}

HttpResponse WebServer::handleGenerateSchedule(const HttpRequest& request) {
    HttpResponse response;
    
    std::vector<std::string> teamIds;
    for (const auto& team : m_teamManager->getAllTeams()) {
        teamIds.push_back(team.getId());
    }
    
    if (teamIds.size() < 2) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"At least 2 teams required\"}");
        return response;
    }
    
    m_matchManager->clearAll();
    m_matchManager->generateRoundRobinSchedule(teamIds, "2025-08-15");
    m_matchManager->saveToCSV(Config::getMatchesPath());
    
    response.setJson("{\"success\": true, \"matchCount\": " + 
                     std::to_string(m_matchManager->getMatchCount()) + "}");
    return response;
}

std::string WebServer::teamToJson(const Team& team) {
    std::ostringstream json;
    json << "{";
    json << "\"id\": \"" << team.getId() << "\",";
    json << "\"name\": \"" << team.getName() << "\",";
    json << "\"coach\": \"" << team.getCoach() << "\",";
    json << "\"logoPath\": \"" << team.getLogoPath() << "\",";
    json << "\"players\": [";
    const auto& players = team.getPlayers();
    for (size_t i = 0; i < players.size(); ++i) {
        if (i > 0) json << ",";
        json << "{";
        json << "\"name\": \"" << players[i].getName() << "\",";
        json << "\"number\": " << players[i].getNumber() << ",";
        json << "\"position\": \"" << players[i].getPosition() << "\"";
        json << "}";
    }
    json << "]";
    json << "}";
    return json.str();
}

std::string WebServer::matchToJson(const Match& match) {
    std::ostringstream json;
    
    const Team* homeTeam = m_teamManager->findTeamById(match.getHomeTeamId());
    const Team* awayTeam = m_teamManager->findTeamById(match.getAwayTeamId());
    
    json << "{";
    json << "\"id\": \"" << match.getId() << "\",";
    json << "\"homeTeamId\": \"" << match.getHomeTeamId() << "\",";
    json << "\"awayTeamId\": \"" << match.getAwayTeamId() << "\",";
    json << "\"homeTeamName\": \"" << (homeTeam ? homeTeam->getName() : match.getHomeTeamId()) << "\",";
    json << "\"awayTeamName\": \"" << (awayTeam ? awayTeam->getName() : match.getAwayTeamId()) << "\",";
    json << "\"date\": \"" << match.getDate() << "\",";
    json << "\"venue\": \"" << match.getVenue() << "\",";
    json << "\"homeScore\": " << match.getHomeScore() << ",";
    json << "\"awayScore\": " << match.getAwayScore() << ",";
    json << "\"status\": \"" << Match::statusToString(match.getStatus()) << "\",";
    json << "\"round\": " << match.getRound();
    json << "}";
    return json.str();
}

std::string WebServer::standingToJson(const TeamStanding& standing) {
    std::ostringstream json;
    
    // 获取球队的队徽路径
    std::string logoPath = "";
    if (m_teamManager) {
        const Team* team = m_teamManager->findTeamById(standing.teamId);
        if (team) {
            logoPath = team->getLogoPath();
        }
    }
    
    json << "{";
    json << "\"rank\": " << standing.rank << ",";
    json << "\"teamId\": \"" << standing.teamId << "\",";
    json << "\"teamName\": \"" << standing.teamName << "\",";
    json << "\"logoPath\": \"" << logoPath << "\",";
    json << "\"played\": " << standing.played << ",";
    json << "\"won\": " << standing.won << ",";
    json << "\"drawn\": " << standing.drawn << ",";
    json << "\"lost\": " << standing.lost << ",";
    json << "\"goalsFor\": " << standing.goalsFor << ",";
    json << "\"goalsAgainst\": " << standing.goalsAgainst << ",";
    json << "\"goalDifference\": " << standing.goalDifference << ",";
    json << "\"points\": " << standing.points << ",";
    json << "\"recentForm\": [";
    for (size_t i = 0; i < standing.recentForm.size(); ++i) {
        if (i > 0) json << ",";
        json << "\"" << standing.recentForm[i] << "\"";
    }
    json << "]";
    json << "}";
    return json.str();
}

std::string WebServer::parseJsonValue(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    if (keyPos == std::string::npos) return "";
    
    size_t colonPos = json.find(':', keyPos);
    if (colonPos == std::string::npos) return "";
    
    size_t valueStart = colonPos + 1;
    while (valueStart < json.size() && (json[valueStart] == ' ' || json[valueStart] == '\t')) {
        valueStart++;
    }
    
    if (valueStart >= json.size()) return "";
    
    if (json[valueStart] == '"') {
        // 字符串值
        size_t valueEnd = json.find('"', valueStart + 1);
        if (valueEnd == std::string::npos) return "";
        return json.substr(valueStart + 1, valueEnd - valueStart - 1);
    } else {
        // 数字或其他值
        size_t valueEnd = valueStart;
        while (valueEnd < json.size() && json[valueEnd] != ',' && json[valueEnd] != '}' && json[valueEnd] != ']') {
            valueEnd++;
        }
        std::string value = json.substr(valueStart, valueEnd - valueStart);
        // 去除空白
        while (!value.empty() && (value.back() == ' ' || value.back() == '\t' || value.back() == '\r' || value.back() == '\n')) {
            value.pop_back();
        }
        return value;
    }
}

HttpResponse WebServer::handleAddPlayer(const HttpRequest& request) {
    HttpResponse response;
    
    // 解析路径: /api/teams/{teamId}/players
    std::string path = request.path;
    size_t start = 11;  // "/api/teams/"
    size_t end = path.find("/players");
    if (end == std::string::npos) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"Invalid path\"}");
        return response;
    }
    std::string teamId = path.substr(start, end - start);
    
    Team* team = m_teamManager->findTeamById(teamId);
    if (!team) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Team not found\"}");
        return response;
    }
    
    std::string name = parseJsonValue(request.body, "name");
    std::string numberStr = parseJsonValue(request.body, "number");
    std::string position = parseJsonValue(request.body, "position");
    
    if (name.empty()) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"Player name is required\"}");
        return response;
    }
    
    int number = 0;
    try {
        number = std::stoi(numberStr);
    } catch (...) {
        number = 0;
    }
    
    Player player(name, number, position);
    team->addPlayer(player);
    m_teamManager->saveToCSV("data/teams.csv");
    
    response.setStatus(201, "Created");
    response.setJson("{\"success\": true}");
    return response;
}

HttpResponse WebServer::handleRemovePlayer(const HttpRequest& request) {
    HttpResponse response;
    
    // 解析路径: /api/teams/{teamId}/players/{playerName}
    std::string path = request.path;
    size_t start = 11;  // "/api/teams/"
    size_t playersPos = path.find("/players/");
    if (playersPos == std::string::npos) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"Invalid path\"}");
        return response;
    }
    
    std::string teamId = path.substr(start, playersPos - start);
    std::string playerName = path.substr(playersPos + 9);  // "/players/" = 9 chars
    
    // URL解码球员名称
    std::string decodedName;
    for (size_t i = 0; i < playerName.size(); ++i) {
        if (playerName[i] == '%' && i + 2 < playerName.size()) {
            int hex = 0;
            std::istringstream iss(playerName.substr(i + 1, 2));
            iss >> std::hex >> hex;
            decodedName += static_cast<char>(hex);
            i += 2;
        } else if (playerName[i] == '+') {
            decodedName += ' ';
        } else {
            decodedName += playerName[i];
        }
    }
    
    Team* team = m_teamManager->findTeamById(teamId);
    if (!team) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Team not found\"}");
        return response;
    }
    
    team->removePlayer(decodedName);
    m_teamManager->saveToCSV("data/teams.csv");
    
    response.setJson("{\"success\": true}");
    return response;
}

HttpResponse WebServer::handleStaticFile(const HttpRequest& request) {
    HttpResponse response;
    
    // 从路径中提取文件名，防止目录遍历攻击
    std::string path = request.path;
    
    // 移除开头的 /
    if (path[0] == '/') {
        path = path.substr(1);
    }
    
    // 安全检查：不允许 .. 
    if (path.find("..") != std::string::npos) {
        response.setStatus(403, "Forbidden");
        response.setJson("{\"error\": \"Access denied\"}");
        return response;
    }
    
    // 构建完整路径
    std::string filePath = "data/" + path;
    
    // 读取文件
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"File not found\"}");
        return response;
    }
    
    // 读取文件内容
    std::ostringstream content;
    content << file.rdbuf();
    file.close();
    
    response.body = content.str();
    
    // 根据扩展名设置Content-Type
    if (path.find(".svg") != std::string::npos) {
        response.headers["Content-Type"] = "image/svg+xml";
    } else if (path.find(".png") != std::string::npos) {
        response.headers["Content-Type"] = "image/png";
    } else if (path.find(".jpg") != std::string::npos || path.find(".jpeg") != std::string::npos) {
        response.headers["Content-Type"] = "image/jpeg";
    } else if (path.find(".gif") != std::string::npos) {
        response.headers["Content-Type"] = "image/gif";
    } else if (path.find(".webp") != std::string::npos) {
        response.headers["Content-Type"] = "image/webp";
    } else {
        response.headers["Content-Type"] = "application/octet-stream";
    }
    
    // 添加缓存头
    response.headers["Cache-Control"] = "public, max-age=86400";
    
    return response;
}

HttpResponse WebServer::handleLogin(const HttpRequest& request) {
    HttpResponse response;
    
    std::string username = parseJsonValue(request.body, "username");
    std::string password = parseJsonValue(request.body, "password");
    
    if (username.empty() || password.empty()) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"用户名和密码不能为空\"}");
        return response;
    }
    
    std::string token = m_authProvider->login(username, password);
    
    if (token.empty()) {
        response.setStatus(401, "Unauthorized");
        response.setJson("{\"error\": \"用户名或密码错误\"}");
        return response;
    }
    
    User* user = m_authProvider->getUserByToken(token);
    if (!user) {
        response.setStatus(500, "Internal Server Error");
        response.setJson("{\"error\": \"登录失败\"}");
        return response;
    }
    
    std::ostringstream json;
    json << "{";
    json << "\"success\": true,";
    json << "\"token\": \"" << token << "\",";
    json << "\"user\": {";
    json << "\"id\": \"" << user->id << "\",";
    json << "\"username\": \"" << user->username << "\",";
    json << "\"role\": \"" << roleToString(user->role) << "\"";
    json << "}}";
    
    response.setJson(json.str());
    return response;
}

HttpResponse WebServer::handleLogout(const HttpRequest& request) {
    HttpResponse response;
    
    // 从请求头或body中获取token
    std::string token;
    auto it = request.headers.find("Authorization");
    if (it != request.headers.end()) {
        std::string authHeader = it->second;
        if (authHeader.find("Bearer ") == 0) {
            token = authHeader.substr(7);
        }
    }
    
    if (token.empty()) {
        token = parseJsonValue(request.body, "token");
    }
    
    if (token.empty()) {
        response.setStatus(400, "Bad Request");
        response.setJson("{\"error\": \"缺少token\"}");
        return response;
    }
    
    bool success = m_authProvider->logout(token);
    
    if (success) {
        response.setJson("{\"success\": true, \"message\": \"已退出登录\"}");
    } else {
        response.setJson("{\"success\": false, \"message\": \"token无效或已过期\"}");
    }
    
    return response;
}

HttpResponse WebServer::handleGetCurrentUser(const HttpRequest& request) {
    HttpResponse response;
    
    // 从请求头获取token
    std::string token;
    auto it = request.headers.find("Authorization");
    if (it != request.headers.end()) {
        std::string authHeader = it->second;
        if (authHeader.find("Bearer ") == 0) {
            token = authHeader.substr(7);
        }
    }
    
    if (token.empty()) {
        response.setStatus(401, "Unauthorized");
        response.setJson("{\"error\": \"未登录\", \"isLoggedIn\": false}");
        return response;
    }
    
    if (!m_authProvider->validateToken(token)) {
        response.setStatus(401, "Unauthorized");
        response.setJson("{\"error\": \"token无效或已过期\", \"isLoggedIn\": false}");
        return response;
    }
    
    User* user = m_authProvider->getUserByToken(token);
    if (!user) {
        response.setStatus(401, "Unauthorized");
        response.setJson("{\"error\": \"用户不存在\", \"isLoggedIn\": false}");
        return response;
    }
    
    std::ostringstream json;
    json << "{";
    json << "\"isLoggedIn\": true,";
    json << "\"user\": {";
    json << "\"id\": \"" << user->id << "\",";
    json << "\"username\": \"" << user->username << "\",";
    json << "\"role\": \"" << roleToString(user->role) << "\"";
    json << "}}";
    
    response.setJson(json.str());
    return response;
}
