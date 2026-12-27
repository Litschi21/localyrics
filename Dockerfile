FROM ubuntu:26.04
RUN apt-get update && apt-get install -y --no-install-recommends build-essential git ca-certificates cmake qt6-base-dev qt6-declarative-dev qt6-svg-dev libxcb-cursor0 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B build
RUN cmake --build build
CMD ["./build/localyrics"]
