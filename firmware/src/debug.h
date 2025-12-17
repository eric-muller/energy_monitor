#ifndef _DEBUG_H
#define _DEBUG_H

#ifndef ENABLE_DEBUG
#define ENABLE_DEBUG
#endif

#ifndef DEBUG_PORT
#define DEBUG_PORT Serial
#endif

#define TEXTIFY(A) #A
#define ESCAPEQUOTE(A) TEXTIFY(A)

#ifdef ENABLE_DEBUG
#define DBUGS               DEBUG_PORT
#define DEBUG_BEGIN(speed)  DEBUG_PORT.begin(speed)
#define DBUGF(format, ...)  DEBUG_PORT.printf(format "\n", ##__VA_ARGS__)
#define DBUG(...)           DEBUG_PORT.print(__VA_ARGS__)
#define DBUGLN(...)         DEBUG_PORT.println(__VA_ARGS__)
#else
#define DBUGS               DEBUG_PORT
#define DEBUG_BEGIN(speed)
#define DBUGF(...)
#define DBUG(...)
#define DBUGLN(...)
#endif // DEBUG

#endif // _DEBUG_H
