/**
 * @file CSVHandler.h
 * @brief CSV文件处理类定义
 * @author Football League Manager
 * @date 2026
 */

#ifndef CSVHANDLER_H
#define CSVHANDLER_H

#include <string>
#include <vector>
#include <fstream>

/**
 * @class CSVHandler
 * @brief CSV文件读写处理器
 */
class CSVHandler {
public:
    CSVHandler();
    CSVHandler(const std::string& filename);
    ~CSVHandler();
    
    // 文件操作
    bool open(const std::string& filename);
    void close();
    bool isOpen() const { return m_isOpen; }
    
    // 读取操作
    std::vector<std::vector<std::string>> readAll();
    std::vector<std::string> readLine();
    bool hasMore() const;
    
    // 写入操作
    bool writeAll(const std::vector<std::vector<std::string>>& data);
    bool writeLine(const std::vector<std::string>& row);
    bool writeHeader(const std::vector<std::string>& header);
    
    // 追加操作
    bool appendLine(const std::string& filename, const std::vector<std::string>& row);
    
    // 静态工具方法
    static std::vector<std::string> parseLine(const std::string& line, char delimiter = ',');
    static std::string formatLine(const std::vector<std::string>& fields, char delimiter = ',');
    static std::string escapeField(const std::string& field);
    static std::string unescapeField(const std::string& field);
    
    // 获取/设置分隔符
    char getDelimiter() const { return m_delimiter; }
    void setDelimiter(char delimiter) { m_delimiter = delimiter; }
    
    // 获取文件名
    std::string getFilename() const { return m_filename; }
    
    // 检查文件是否存在
    static bool fileExists(const std::string& filename);
    
    // 创建备份
    static bool createBackup(const std::string& filename);

private:
    std::string m_filename;     // 文件名
    std::ifstream m_inFile;     // 输入文件流
    std::ofstream m_outFile;    // 输出文件流
    bool m_isOpen;              // 文件是否打开
    char m_delimiter;           // 分隔符
    bool m_isReading;           // 是否处于读取模式
};

#endif // CSVHANDLER_H
