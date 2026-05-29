FROM nvidia/cuda:12.0.0-devel-ubuntu22.04

ENV DEBIAN_FRONTEND=noninteractive

# Build tools
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    wget \
    python3 \
    python3-dev \
    python3-pip \
    python3-venv \
    libgmp-dev \
    vim \
    && rm -rf /var/lib/apt/lists/*

# Boost 1.91 from source — Boost.JSON only
RUN wget https://archives.boost.io/release/1.91.0/source/boost_1_91_0.tar.gz && \
    tar -xzf boost_1_91_0.tar.gz && \
    cd boost_1_91_0 && \
    ./bootstrap.sh --prefix=/usr/local --with-libraries=json && \
    ./b2 install -j$(nproc) && \
    cd .. && \
    rm -rf boost_1_91_0 boost_1_91_0.tar.gz


# Copy source
WORKDIR /app
COPY . .

# Build
RUN mkdir -p build && cd build && \
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CUDA_ARCHITECTURES="75;86" \
        -DBOOST_ROOT=/usr/local && \
    cmake --build . --config Release -j$(nproc)

# Python benchmarking setup
RUN cd /app/ParallelNotary_Bench && \
    python3 -m venv .venv && \
    .venv/bin/pip install -r requirements.txt

# ulimit for large file runs
RUN echo "root soft nofile 65536" >> /etc/security/limits.conf && \
    echo "root hard nofile 65536" >> /etc/security/limits.conf

# Entry point
ENTRYPOINT ["/app/x64/Release/ParallelNotary"]
CMD []