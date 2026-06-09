/**
 * @file main.cpp
 * @brief 足球联赛积分管理系统 - Web服务器入口
 * @author Football League Manager
 * @date 2026
 * 
 * 程序入口点，负责：
 * - 初始化系统配置
 * - 加载数据文件
 * - 启动Web服务器
 * - 处理系统信号
 */

#include <iostream>
#include <csignal>
#include <cstdlib>

#include "../include/TeamManager.h"
#include "../include/MatchManager.h"
#include "../include/LeagueTable.h"
#include "../include/WebServer.h"
#include "../include/Config.h"

// 全局服务器指针，用于信号处理
WebServer* g_server = nullptr;

/**
 * @brief 信号处理函数
 * @param signum 信号编号（SIGINT=2, SIGTERM=15）
 * 
 * 处理Ctrl+C和kill命令，优雅地关闭服务器。
 */
void signalHandler(int signum) {
    std::cout << "\n收到信号 " << signum << "，正在关闭服务器..." << std::endl;
    if (g_server) {
        g_server->stop();
    }
    exit(signum);
}

/**
 * @brief 打印启动横幅
 * 
 * 显示应用程序名称、版本和赛季信息。
 */
void printBanner() {
    std::cout << R"(
╔══════════════════════════════════════════════════════════════╗
║                                                              ║
║     ⚽  足球联赛积分管理系统  ⚽                              ║
║     Football League Management System                        ║
║                                                              ║
║     Version: 1.3.0                                           ║
║     Season: )" << Config::DEFAULT_SEASON << R"(                                        ║
║                                                              ║
╚══════════════════════════════════════════════════════════════╝
)" << std::endl;
}

/**
 * @brief 程序主入口
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return 程序退出码（0=成功，1=失败）
 * 
 * 使用方法：
 *   ./FootballLeagueManager [port]
 * 
 * 示例：
 *   ./FootballLeagueManager        # 使用默认端口8080
 *   ./FootballLeagueManager 8081   # 使用端口8081
 */
int main(int argc, char* argv[]) {
    printBanner();
    
    // 解析端口参数，使用配置中的默认值
    int port = Config::DEFAULT_PORT;
    if (argc > 1) {
        port = std::atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            std::cerr << "无效的端口号: " << argv[1] << std::endl;
            std::cerr << "端口号必须在1-65535之间" << std::endl;
            return 1;
        }
    }
    
    // 注册信号处理
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // 创建数据管理器
    TeamManager teamManager;
    MatchManager matchManager;
    LeagueTable leagueTable(Config::DEFAULT_LEAGUE_NAME, Config::DEFAULT_SEASON);
    
    // 加载数据（使用配置中的路径）
    std::cout << "正在加载数据..." << std::endl;
    
    if (teamManager.loadFromCSV(Config::getTeamsPath())) {
        std::cout << "  ✓ 已加载 " << teamManager.getTeamCount() << " 支球队" << std::endl;
    } else {
        std::cout << "  ⚠ 球队数据文件不存在，将创建新文件" << std::endl;
    }
    
    if (matchManager.loadFromCSV(Config::getMatchesPath())) {
        std::cout << "  ✓ 已加载 " << matchManager.getMatchCount() << " 场比赛" << std::endl;
    } else {
        std::cout << "  ⚠ 比赛数据文件不存在，将创建新文件" << std::endl;
    }
    
    // 创建Web服务器
    WebServer server(port);
    g_server = &server;
    
    server.setTeamManager(&teamManager);
    server.setMatchManager(&matchManager);
    server.setLeagueTable(&leagueTable);
    
    // 启动服务器
    std::cout << "\n正在启动Web服务器..." << std::endl;
    
    if (!server.start()) {
        std::cerr << "服务器启动失败！" << std::endl;
        return 1;
    }
    
    std::cout << "\n═══════════════════════════════════════════════════════" << std::endl;
    std::cout << "  服务器已启动！" << std::endl;
    std::cout << "  访问地址: http://localhost:" << port << std::endl;
    std::cout << "  API地址: http://localhost:" << port << "/api" << std::endl;
    std::cout << "═══════════════════════════════════════════════════════" << std::endl;
    std::cout << "\n按 Ctrl+C 停止服务器\n" << std::endl;
    
    // API接口说明
    std::cout << "可用的API接口:" << std::endl;
    std::cout << "  GET    /api/teams           - 获取所有球队" << std::endl;
    std::cout << "  POST   /api/teams           - 添加球队" << std::endl;
    std::cout << "  GET    /api/teams/{id}      - 获取球队详情" << std::endl;
    std::cout << "  PUT    /api/teams/{id}      - 更新球队" << std::endl;
    std::cout << "  DELETE /api/teams/{id}      - 删除球队" << std::endl;
    std::cout << "  GET    /api/matches         - 获取所有比赛" << std::endl;
    std::cout << "  POST   /api/matches         - 添加比赛" << std::endl;
    std::cout << "  POST   /api/matches/{id}/result - 录入比分" << std::endl;
    std::cout << "  GET    /api/standings       - 获取积分榜" << std::endl;
    std::cout << "  GET    /api/stats           - 获取统计数据" << std::endl;
    std::cout << "  POST   /api/schedule/generate - 生成赛程" << std::endl;
    std::cout << std::endl;
    
    // 主循环
    while (server.isRunning()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    std::cout << "服务器已停止" << std::endl;
    return 0;
}
