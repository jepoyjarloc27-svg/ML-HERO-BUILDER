#define _GNU_SOURCE
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET socket_t;
#define close_socket closesocket
#define BAD_SOCKET INVALID_SOCKET
#define SOCKET_FAIL(s) ((s) == INVALID_SOCKET)
#else
#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
typedef int socket_t;
#define close_socket close
#define BAD_SOCKET (-1)
#define SOCKET_FAIL(s) ((s) < 0)
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define REQUEST_SIZE 65536
#define MAX_BODY 8192

/* The exact scoring weights from the supplied decision tree, now evaluated in C. */
static const int level1[3][5] = {
    {3,0,0,1,1}, {0,3,1,1,0}, {0,2,1,0,2}
};
/* level2[root][choice][stat] */
static const int level2[3][3][5] = {
    {{2,0,0,2,1},{1,2,1,0,1},{2,2,0,0,1}},
    {{0,3,2,0,0},{0,3,0,1,1},{0,2,2,1,0}},
    {{0,3,0,0,2},{1,0,0,2,2},{0,3,2,0,0}}
};
/* level3[root][class][specialty][stat] */
static const int level3[3][3][3][5] = {
  {
    {{1,0,0,3,1},{1,1,0,3,0},{1,0,2,2,0}},
    {{1,3,1,0,0},{0,2,3,0,0},{0,1,2,2,0}},
    {{1,2,0,1,1},{1,3,0,1,0},{1,2,1,1,0}}
  },
  {
    {{0,2,3,0,0},{0,3,2,0,0},{0,3,1,1,0}},
    {{0,3,0,2,0},{0,2,2,1,0},{1,2,0,1,1}},
    {{0,2,3,0,0},{0,3,2,0,0},{0,3,1,1,0}}
  },
  {
    {{0,3,0,1,1},{0,3,1,0,1},{0,3,0,1,1}},
    {{1,0,1,1,2},{1,0,0,1,3},{1,0,2,1,1}},
    {{0,3,1,0,1},{0,3,1,1,0},{0,2,2,1,0}}
  }
};

static void send_all(socket_t fd, const char *data, size_t len) {
    while (len) {
#ifdef _WIN32
        int n = send(fd, data, (int)(len > 0x7fffffff ? 0x7fffffff : len), 0);
#else
        ssize_t n = send(fd, data, len, 0);
#endif
        if (n <= 0) return;
        data += n; len -= (size_t)n;
    }
}

static void reply(socket_t fd, const char *status, const char *type, const char *body) {
    char header[512];
    size_t len = strlen(body);
    int n = snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
        "Connection: close\r\nX-Content-Type-Options: nosniff\r\n\r\n",
        status, type, len);
    send_all(fd, header, (size_t)n);
    send_all(fd, body, len);
}

static int parse_path(const char *body, int path[3]) {
    const char *p = strstr(body, "\"path\"");
    if (!p || !(p = strchr(p, '['))) return 0;
    ++p;
    for (int i = 0; i < 3; ++i) {
        while (*p && (*p == ' ' || *p == ',')) ++p;
        if (*p < '0' || *p > '9') return 0;
        path[i] = (int)strtol(p, (char **)&p, 10);
        if (path[i] < 0 || path[i] > 2) return 0;
    }
    return 1;
}

static void recommend(socket_t fd, const char *body) {
    int path[3];
    if (!parse_path(body, path)) {
        reply(fd, "400 Bad Request", "application/json; charset=utf-8",
              "{\"error\":\"path must contain three choices from 0 to 2\"}");
        return;
    }
    int stats[5] = {3,3,3,3,3};
    for (int i=0;i<5;i++) stats[i] += level1[path[0]][i];
    for (int i=0;i<5;i++) stats[i] += level2[path[0]][path[1]][i];
    for (int i=0;i<5;i++) stats[i] += level3[path[0]][path[1]][path[2]][i];
    for (int i=0;i<5;i++) if (stats[i] > 10) stats[i] = 10;
    int total=0, top=0;
    for (int i=0;i<5;i++) { total += stats[i]; if (stats[i] > stats[top]) top=i; }
    int stars = total >= 31 ? 5 : 4;
    const char *tier = total >= 34 ? "SS" : total >= 31 ? "S" : total >= 28 ? "A" : "B";
    char out[512];
    snprintf(out,sizeof(out),
      "{\"stats\":[%d,%d,%d,%d,%d],\"top\":%d,\"stars\":%d,\"tier\":\"%s\"}",
      stats[0],stats[1],stats[2],stats[3],stats[4],top,stars,tier);
    reply(fd,"200 OK","application/json; charset=utf-8",out);
}

static void serve_index(socket_t fd) {
    FILE *f=fopen("index.html","rb");
    if(!f){reply(fd,"500 Internal Server Error","text/plain; charset=utf-8","index.html not found");return;}
    fseek(f,0,SEEK_END); long size=ftell(f); rewind(f);
    char *data=(char*)malloc((size_t)size+1);
    if(!data){fclose(f);reply(fd,"500 Internal Server Error","text/plain","out of memory");return;}
    size_t got=fread(data,1,(size_t)size,f);fclose(f);data[got]='\0';
    char header[256];int n=snprintf(header,sizeof(header),
      "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %zu\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\n\r\n",got);
    send_all(fd,header,(size_t)n);send_all(fd,data,got);free(data);
}

static char *find_header_case(const char *haystack, const char *needle) {
    size_t n = strlen(needle);
    for (const char *p = haystack; *p; ++p) if (strncasecmp(p, needle, n) == 0) return (char *)p;
    return NULL;
}

static void handle_client(socket_t fd) {
    char req[REQUEST_SIZE+1]; size_t used=0;
    while(used<REQUEST_SIZE){int n=(int)recv(fd,req+used,(int)(REQUEST_SIZE-used),0);if(n<=0)break;used+=(size_t)n;req[used]='\0';if(strstr(req,"\r\n\r\n"))break;}
    if(!used){close_socket(fd);return;} req[used]='\0';
    char *head_end=strstr(req,"\r\n\r\n");
    if(!head_end){reply(fd,"400 Bad Request","text/plain","Bad request");close_socket(fd);return;}
    size_t header_len=(size_t)(head_end+4-req); size_t content_len=0;
    char *cl=find_header_case(req,"Content-Length:"); if(cl) content_len=(size_t)strtoul(cl+15,NULL,10);
    if(content_len>MAX_BODY){reply(fd,"413 Payload Too Large","text/plain","Payload too large");close_socket(fd);return;}
    while(used<header_len+content_len && used<REQUEST_SIZE){int n=(int)recv(fd,req+used,(int)(REQUEST_SIZE-used),0);if(n<=0)break;used+=(size_t)n;req[used]='\0';}
    char method[8]={0},path[256]={0};sscanf(req,"%7s %255s",method,path);
    if(!strcmp(method,"GET") && (!strcmp(path,"/")||!strcmp(path,"/index.html"))) serve_index(fd);
    else if(!strcmp(method,"POST") && !strcmp(path,"/api/recommend")){
        char *body=head_end+4; body[content_len]='\0'; recommend(fd,body);
    } else if(!strcmp(method,"GET") && !strcmp(path,"/health")) reply(fd,"200 OK","application/json","{\"status\":\"ok\",\"backend\":\"C\"}");
    else reply(fd,"404 Not Found","text/plain; charset=utf-8","Not found");
    close_socket(fd);
}

int main(void){
    const char *env=getenv("PORT"); int port=env?atoi(env):8080; if(port<1||port>65535)port=8080;
#ifdef _WIN32
    WSADATA wsa; if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) { fprintf(stderr,"WSAStartup failed\n"); return 1; }
#endif
    socket_t server=socket(AF_INET,SOCK_STREAM,0);if(SOCKET_FAIL(server)){perror("socket");return 1;}
    int yes=1;setsockopt(server,SOL_SOCKET,SO_REUSEADDR,(const char*)&yes,sizeof(yes));
    struct sockaddr_in addr;memset(&addr,0,sizeof(addr));addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_ANY);addr.sin_port=htons((unsigned short)port);
    if(bind(server,(struct sockaddr*)&addr,sizeof(addr))<0){perror("bind");close_socket(server);return 1;}
    if(listen(server,32)<0){perror("listen");close_socket(server);return 1;}
    printf("ML Hero Builder C backend listening on 0.0.0.0:%d\n",port);fflush(stdout);
    for(;;){socket_t client=accept(server,NULL,NULL);if(SOCKET_FAIL(client)){
#ifdef _WIN32
        continue;
#else
        if(errno==EINTR)continue;
#endif
        perror("accept");continue;}handle_client(client);}
    close_socket(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
