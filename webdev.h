#ifndef WEBDEV_H
#define WEBDEV_H

#include <stdio.h>
#include <stdlib.h>

#include <stdbool.h>
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

typedef unsigned char int8;
typedef unsigned short int int16;
typedef SOCKET int32;
typedef unsigned long long int int64;

enum e_method { GET = 1, POST = 2 };
typedef enum e_method Method;

typedef bool Header;
typedef bool Cookie;

struct s_request {
    Method method;
    int8 *path;
    Header *headers;
    Cookie *cookies;
};
typedef struct s_request Request;

struct s_state {
    int32 s;
    int pid;
    char *ip;
    int16 port;
    Request *req;
};
typedef struct s_state State;

#define log(x)          syslogger(1, x)
#define logwarning(x)   syslogger(2, x)
#define logerr(x)       syslogger(3, x)

Request *mkrequest(int32 s);
State *mkstate(int32 s, int pid);

void syslogger(int16 priority, const char *msg);
int32 setupserver(const char *host, unsigned short port);
int8 mainloop(int32 s);

#endif
