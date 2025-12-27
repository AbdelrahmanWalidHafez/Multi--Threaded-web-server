#include "webdev.h"

#define sleep(x) Sleep((x)*1000)

bool continuation;


static void zero(void *ptr, size_t size) {
    memset(ptr, 0, size);
}

static char* todotted(unsigned long ip) {
    static char buf[16];
    snprintf(buf, 16, "%d.%d.%d.%d",
        (ip & 0xFF),
        (ip >> 8) & 0xFF,
        (ip >> 16) & 0xFF,
        (ip >> 24) & 0xFF);
    return buf;
}

static unsigned short nstoh(unsigned short net) {
    return ntohs(net);
}


Request *mkrequest(int32 s) {
    Request *req = malloc(sizeof(Request));
    if (!req) return NULL;
    zero(req, sizeof(Request));
    return req;
}

State *mkstate(int32 s, int pid) {
    State *state = malloc(sizeof(State));
    if (!state) return NULL;
    zero(state, sizeof(State));
    state->s = s;
    state->pid = pid;
    return state;
}

void syslogger(int16 priority, const char *msg) {
    printf("[%d] %s\n", priority, msg);
}


int32 setupserver(const char *host, unsigned short port) {
    WSADATA wsa;
    struct sockaddr_in sock;
    int32 s;

    WSAStartup(MAKEWORD(2,2), &wsa);

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET) {
        logerr("socket failed");
        exit(1);
    }

    sock.sin_family = AF_INET;
    sock.sin_port = htons(port);
    sock.sin_addr.s_addr = inet_addr(host);

    bind(s, (struct sockaddr*)&sock, sizeof(sock));
    listen(s, 50);

    return s;
}



static bool handle_login(int client, const char *body) {
    char user[16] = {0};
    char pass[16] = {0};

    sscanf(body, "username=%15[^&]&password=%15s", user, pass);

    if (!strcmp(user, "lazo") && !strcmp(pass, "admin")) {
        const char *ok =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/json\r\n"
            "Connection: close\r\n\r\n"
            "{ \"loggedin\": true }";
        send(client, ok, (int)strlen(ok), 0);
        return true;
    }

    const char *fail =
        "HTTP/1.1 401 Unauthorized\r\n"
        "Connection: close\r\n\r\n";
    send(client, fail, (int)strlen(fail), 0);
    return false;
}


DWORD WINAPI client_thread(LPVOID arg) {
    int32 c = *(int32*)arg;
    free(arg);

    char req[1024];
    int r = recv(c, req, sizeof(req)-1, 0);
    if (r <= 0) {
        closesocket(c);
        return 0;
    }

    req[r] = '\0';

    if (strstr(req, "POST /users/login")) {
        char *body = strstr(req, "\r\n\r\n");
        if (body) body += 4;
        handle_login(c, body ? body : "");
    }
    else if (strstr(req, "GET / ")) {
        const char *res =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/plain\r\n"
            "Connection: close\r\n\r\n"
            "Hello from MULTI-THREADED C server!";
        send(c, res, (int)strlen(res), 0);
    }
    else {
        const char *res =
            "HTTP/1.1 404 Not Found\r\n"
            "Connection: close\r\n\r\n";
        send(c, res, (int)strlen(res), 0);
    }

    closesocket(c);
    return 0;
}


int8 mainloop(int32 s) {
    struct sockaddr_in client;
    int size = sizeof(client);

    int32 c = accept(s, (struct sockaddr*)&client, &size);
    if (c == INVALID_SOCKET)
        return 1;

    char buf[128];
    snprintf(buf, 128, "Client %s:%d connected",
        todotted(client.sin_addr.s_addr),
        nstoh(client.sin_port));
    log(buf);

    int32 *pc = malloc(sizeof(int32));
    *pc = c;

    HANDLE t = CreateThread(NULL, 0, client_thread, pc, 0, NULL);
    if (t) CloseHandle(t);

    return 0;
}



int main(int argc, char *argv[]) {
    const char *host = "0.0.0.0";
    unsigned short port = 8080;

    if (argc >= 2) port = atoi(argv[1]);
    if (argc >= 3) host = argv[2];

    int32 s = setupserver(host, port);

    char buf[128];
    snprintf(buf, 128, "Server listening on %s:%d", host, port);
    log(buf);

    continuation = true;
    while (continuation)
        mainloop(s);

    closesocket(s);
    WSACleanup();
    return 0;
}
