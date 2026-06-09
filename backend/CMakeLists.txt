cmake_minimum_required(VERSION 3.16)
project(FootballLeagueManager VERSION 1.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 头文件目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# 核心库源文件（不包含main.cpp）
set(LIB_SOURCES
    src/WebServer.cpp
    src/Team.cpp
    src/Match.cpp
    src/TeamManager.cpp
    src/MatchManager.cpp
    src/LeagueTable.cpp
    src/CSVHandler.cpp
    src/ThreadPool.cpp
    src/DataStore.cpp
    src/Auth.cpp
)

# 头文件
set(HEADERS
    include/Config.h
    include/WebServer.h
    include/Team.h
    include/Match.h
    include/TeamManager.h
    include/MatchManager.h
    include/LeagueTable.h
    include/CSVHandler.h
    include/ThreadPool.h
    include/DataStore.h
    include/Auth.h
)

# 创建核心库（用于主程序和测试）
add_library(${PROJECT_NAME}_lib STATIC ${LIB_SOURCES} ${HEADERS})
find_package(Threads REQUIRED)
target_link_libraries(${PROJECT_NAME}_lib PUBLIC Threads::Threads)

# 创建主可执行文件
add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_lib)

# 设置输出目录
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 复制数据目录到构建目录
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/data)
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/data/ DESTINATION ${CMAKE_BINARY_DIR}/bin/data/)

# ==================== 测试配置 ====================
option(BUILD_TESTS "Build unit tests" ON)

if(BUILD_TESTS)
    enable_testing()
    
    # 创建测试可执行文件
    add_executable(${PROJECT_NAME}_tests tests/test_main.cpp)
    target_link_libraries(${PROJECT_NAME}_tests PRIVATE ${PROJECT_NAME}_lib)
    
    set_target_properties(${PROJECT_NAME}_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
    
    # 添加测试
    add_test(NAME UnitTests COMMAND ${PROJECT_NAME}_tests)
    
    message(STATUS "Tests enabled: ON")
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
install(DIRECTORY data/ DESTINATION bin/data)

# 打印配置信息
message(STATUS "=================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "=================================")
