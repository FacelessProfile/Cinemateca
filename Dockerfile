# --- STAGE 1: Сборка ---
FROM debian:bookworm AS build
ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake pkg-config \
    libsdl2-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev \
    libssl-dev nlohmann-json3-dev ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

# Собираем
RUN mkdir build && cd build && \
    cmake -DCMAKE_BUILD_TYPE=Release .. && \
    make -j$(($(nproc)-1))

# --- STAGE 2: Запуск ---
FROM debian:bookworm-slim
ARG DEBIAN_FRONTEND=noninteractive

# Устанавливаем только рантайм-библиотеки
RUN apt-get update && apt-get install -y --no-install-recommends \
    libsdl2-2.0-0 \
    libgl1-mesa-dri \
    libgles2 \
    libegl1 \
    libssl3 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /runtime

# Копируем бинарник и данные из первого этапа
COPY --from=build /app/build/film_app .
COPY --from=build /app/build/data ./data

# Для работы ImGui может понадобиться .ini файл (создастся сам)
CMD ["./film_app"]
