/**
 * @file CSVHandler.cpp
 * @brief CSV文件处理类实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/CSVHandler.h"
#include <sstream>
#include <sys/stat.h>
#include <ctime>

CSVHandler::CSVHandler() 
    : m_filename(""), m_isOpen(false), m_delimiter(','), m_isReading(false) {}

CSVHandler::CSVHandler(const std::string& filename)
    : m_filename(filename), m_isOpen(false), m_delimiter(','), m_isReading(false) {}

CSVHandler::~CSVHandler() {
    close();
}

bool CSVHandler::open(const std::string& filename) {
    close();
    m_filename = filename;
    m_inFile.open(filename);
    m_isOpen = m_inFile.is_open();
    m_isReading = true;
    return m_isOpen;
}

void CSVHandler::close() {
    if (m_inFile.is_open()) {
        m_inFile.close();
    }
    if (m_outFile.is_open()) {
        m_outFile.close();
    }
    m_isOpen = false;
}

std::vector<std::vector<std::string>> CSVHandler::readAll() {
    std::vector<std::vector<std::string>> data;
    
    if (!m_isOpen && !m_filename.empty()) {
        open(m_filename);
    }
    
    if (!m_isOpen) return data;
    
    std::string line;
    while (std::getline(m_inFile, line)) {
        if (!line.empty()) {
            data.push_back(parseLine(line, m_delimiter));
        }
    }
    
    return data;
}

std::vector<std::string> CSVHandler::readLine() {
    std::vector<std::string> row;
    
    if (!m_isOpen) return row;
    
    std::string line;
    if (std::getline(m_inFile, line)) {
        row = parseLine(line, m_delimiter);
    }
    
    return row;
}

bool CSVHandler::hasMore() const {
    return m_isOpen && m_inFile.good() && !m_inFile.eof();
}

bool CSVHandler::writeAll(const std::vector<std::vector<std::string>>& data) {
    std::ofstream file(m_filename);
    if (!file.is_open()) return false;
    
    for (const auto& row : data) {
        file << formatLine(row, m_delimiter) << "\n";
    }
    
    file.close();
    return true;
}

bool CSVHandler::writeLine(const std::vector<std::string>& row) {
    if (!m_outFile.is_open()) {
        m_outFile.open(m_filename, std::ios::app);
        if (!m_outFile.is_open()) return false;
    }
    
    m_outFile << formatLine(row, m_delimiter) << "\n";
    return true;
}

bool CSVHandler::writeHeader(const std::vector<std::string>& header) {
    std::ofstream file(m_filename);
    if (!file.is_open()) return false;
    
    file << formatLine(header, m_delimiter) << "\n";
    file.close();
    return true;
}

bool CSVHandler::appendLine(const std::string& filename, 
                            const std::vector<std::string>& row) {
    std::ofstream file(filename, std::ios::app);
    if (!file.is_open()) return false;
    
    file << formatLine(row, m_delimiter) << "\n";
    file.close();
    return true;
}

std::vector<std::string> CSVHandler::parseLine(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    
    for (size_t i = 0; i < line.length(); ++i) {
        char c = line[i];
        
        if (c == '"') {
            if (inQuotes && i + 1 < line.length() && line[i + 1] == '"') {
                // 转义的引号
                field += '"';
                ++i;
            } else {
                // 切换引号状态
                inQuotes = !inQuotes;
            }
        } else if (c == delimiter && !inQuotes) {
            // 字段结束
            fields.push_back(unescapeField(field));
            field.clear();
        } else {
            field += c;
        }
    }
    
    // 添加最后一个字段
    fields.push_back(unescapeField(field));
    
    return fields;
}

std::string CSVHandler::formatLine(const std::vector<std::string>& fields, char delimiter) {
    std::stringstream ss;
    
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) ss << delimiter;
        ss << escapeField(fields[i]);
    }
    
    return ss.str();
}

std::string CSVHandler::escapeField(const std::string& field) {
    // 检查是否需要引号
    bool needsQuotes = false;
    for (char c : field) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            needsQuotes = true;
            break;
        }
    }
    
    if (!needsQuotes) return field;
    
    // 转义引号并添加外围引号
    std::string escaped = "\"";
    for (char c : field) {
        if (c == '"') {
            escaped += "\"\"";
        } else {
            escaped += c;
        }
    }
    escaped += "\"";
    
    return escaped;
}

std::string CSVHandler::unescapeField(const std::string& field) {
    if (field.empty()) return field;
    
    std::string result = field;
    
    // 去除首尾空白
    while (!result.empty() && (result.front() == ' ' || result.front() == '\t')) {
        result.erase(0, 1);
    }
    while (!result.empty() && (result.back() == ' ' || result.back() == '\t')) {
        result.pop_back();
    }
    
    // 去除引号
    if (result.length() >= 2 && result.front() == '"' && result.back() == '"') {
        result = result.substr(1, result.length() - 2);
    }
    
    return result;
}

bool CSVHandler::fileExists(const std::string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

bool CSVHandler::createBackup(const std::string& filename) {
    if (!fileExists(filename)) return false;
    
    // 生成备份文件名
    time_t now = time(nullptr);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", localtime(&now));
    
    std::string backupName = filename + ".backup_" + timestamp;
    
    // 复制文件
    std::ifstream src(filename, std::ios::binary);
    std::ofstream dst(backupName, std::ios::binary);
    
    if (!src.is_open() || !dst.is_open()) return false;
    
    dst << src.rdbuf();
    
    src.close();
    dst.close();
    
    return true;
}
