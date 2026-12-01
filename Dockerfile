FROM gcc:14-bookworm AS build
WORKDIR /app
COPY server.c .
RUN gcc -O2 -Wall -Wextra -std=c11 server.c -o server

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/server ./server
COPY index.html ./index.html
ENV PORT=8080
EXPOSE 8080
CMD ["./server"]
