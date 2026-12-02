FROM gcc:latest
WORKDIR /app
COPY web_monitor.c .
RUN gcc -O2 web_monitor.c -o web_monitor
CMD ["./web_monitor"]
