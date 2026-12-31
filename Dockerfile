# Stage 1 — Build and test
FROM debian:bookworm-slim AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ \
    cmake \
    make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY CMakeLists.txt .
COPY include/ include/
COPY src/ src/
COPY tests/ tests/

# Run automated tests with assertions enabled
RUN cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
RUN cmake --build build-debug --target scheduler_tests
RUN ctest --test-dir build-debug --output-on-failure

# Compile optimized application
RUN cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
RUN cmake --build build-release --target scheduler


# Stage 2 — Runtime
FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

RUN groupadd --system scheduler && \
    useradd --system --gid scheduler --no-create-home scheduler

WORKDIR /app

COPY --from=builder /app/build-release/scheduler ./scheduler

USER scheduler

ENTRYPOINT ["./scheduler"]
