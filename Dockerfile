FROM debian:bookworm-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake g++ make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY Employee-Management-ADS/backend ./backend

RUN cmake -S backend -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --target employee_ads_server --parallel 2

FROM debian:bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=build /src/build/employee_ads_server ./employee_ads_server
COPY Employee-Management-ADS/frontend ./frontend

ENV PORT=10000
EXPOSE 10000

CMD ["./employee_ads_server"]
