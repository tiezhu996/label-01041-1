# 足球联赛积分管理系统 - 后端 Dockerfile
# 支持 ARM64 (Apple Silicon) 和 AMD64 (x86_64) 架构
# 验证命令: docker pull --platform linux/arm64 debian:bookworm-slim

# ==================== 构建阶段 ====================
FROM debian:bookworm-slim AS builder

# 安装构建依赖
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    g++ \
    && rm -rf /var/lib/apt/lists/*

# 设置工作目录
WORKDIR /app

# 复制源代码
COPY include/ ./include/
COPY src/ ./src/
COPY data/ ./data/
COPY CMakeLists.txt ./

# 创建构建目录并编译（禁用测试，因为测试文件不需要在生产镜像中）
RUN mkdir -p build && cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF && \
    cmake --build . --parallel $(nproc)

# ==================== 运行阶段 ====================
FROM debian:bookworm-slim AS runtime

# 添加标签
LABEL maintainer="Football League Manager Team"
LABEL description="足球联赛积分管理系统后端服务"
LABEL version="1.6.0"

# 安装运行时依赖（最小化）
RUN apt-get update && apt-get install -y --no-install-recommends \
    libstdc++6 \
    curl \
    && rm -rf /var/lib/apt/lists/* \
    && apt-get clean

# 创建非root用户
RUN groupadd -r flm && useradd -r -g flm flm

# 设置工作目录
WORKDIR /app

# 从构建阶段复制可执行文件
COPY --from=builder /app/build/bin/FootballLeagueManager /app/

# 复制数据目录
COPY --from=builder /app/data /app/data

# 设置目录权限
RUN chown -R flm:flm /app

# 切换到非root用户
USER flm

# 暴露端口
EXPOSE 8080

# 健康检查
HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD curl -f http://localhost:8080/ || exit 1

# 启动命令
CMD ["./FootballLeagueManager", "8080"]
