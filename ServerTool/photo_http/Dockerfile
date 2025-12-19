# syntax=docker/dockerfile:1
FROM python:3.11-slim

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1
ENV TZ=Asia/Shanghai
ENV DEBIAN_FRONTEND=noninteractive
ENV PIP_INDEX_URL=https://pypi.tuna.tsinghua.edu.cn/simple

WORKDIR /app

# 安装运行时必要工具（pngquant 可选，用于某些压缩流程）与时区数据
## 使用中国镜像加速 apt（适配 Debian bookworm/bullseye 的 sources.list 和 debian.sources）
RUN set -eux; \
    if [ -f /etc/apt/sources.list ]; then \
      sed -i 's|deb.debian.org|mirrors.aliyun.com|g' /etc/apt/sources.list; \
      sed -i 's|security.debian.org|mirrors.aliyun.com|g' /etc/apt/sources.list; \
    fi; \
    if [ -f /etc/apt/sources.list.d/debian.sources ]; then \
      sed -i 's|deb.debian.org|mirrors.aliyun.com|g' /etc/apt/sources.list.d/debian.sources; \
      sed -i 's|security.debian.org|mirrors.aliyun.com|g' /etc/apt/sources.list.d/debian.sources; \
    fi
RUN apt-get update && apt-get install -y --no-install-recommends \
    tzdata \
    pngquant \
    && rm -rf /var/lib/apt/lists/*

# 配置容器时区为上海
RUN ln -snf /usr/share/zoneinfo/$TZ /etc/localtime && echo $TZ > /etc/timezone

# 复制项目文件
COPY requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt

# 仅复制必须的源码与配置
COPY modules ./modules
COPY photo_ser.py LVGLImage.py ./
RUN mkdir -p config default-config
COPY config/config.yaml ./config
COPY config/config.yaml /app/default-config/config.yaml
RUN ln -sf /app/config/config.yaml /app/config.yaml

# 为配置目录声明挂载点，并创建兼容旧路径的符号链接
VOLUME [ "/app/config" ]

# 暴露端口（实际端口由 config.yaml 决定，这里为常用默认）
EXPOSE 8000

# 健康检查：调用应用内 /health 接口（无需鉴权）
HEALTHCHECK --interval=30s --timeout=5s --start-period=10s --retries=3 \
  CMD python -c "import sys, requests; sys.exit(0 if requests.get('http://127.0.0.1:8000/health').status_code==200 else 1)"

# 入口脚本：在启动时自填充默认配置
COPY entrypoint.sh /app/entrypoint.sh
RUN chmod +x /app/entrypoint.sh
ENTRYPOINT ["/app/entrypoint.sh"]

# 单进程以避免创建多个 MQTT 客户端连接；提高并发与超时阈值，减少 Worker 超时
CMD ["gunicorn", "-w", "1", "--threads", "5", "--timeout", "120", "--graceful-timeout", "30", "-b", "0.0.0.0:8000", "photo_ser:app"]