FROM ubuntu:24.04 AS cpp-builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ cmake make \
    libeigen3-dev \
    libhdf5-dev \
    libboost-program-options-dev \
    libgtest-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt .
COPY src/ ./src/
COPY tests/ ./tests/

RUN mkdir build && cd build \
    && cmake .. -DCMAKE_BUILD_TYPE=Release \
    && make -j$(nproc)

FROM ubuntu:24.04 AS runtime

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    libhdf5-cpp-103-1t64 \
    libhdf5-103-1t64 \
    libboost-program-options1.83.0 \
    ca-certificates \
    curl \
    && curl -fsSL https://deb.nodesource.com/setup_20.x | bash - \
    && apt-get install -y nodejs \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY --from=cpp-builder /app/build/fem_solver ./fem_solver
RUN chmod +x ./fem_solver

WORKDIR /app/api
COPY api/package*.json ./
RUN npm ci

COPY api/src/ ./src/
COPY api/tsconfig.json ./
RUN npm run build

ENV SOLVER_PATH=/app/fem_solver
ENV PORT=3001

EXPOSE 3001
CMD ["node", "dist/index.js"]