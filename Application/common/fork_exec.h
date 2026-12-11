#ifndef __FORK_EXEC_H
#define __FORK_EXEC_H

#include "hub.h"

#ifdef __cplusplus
extern "C" {
#endif

int ForkAndExec(char *exe_name, bool no_sleep);

#ifdef __cplusplus
}
#endif

#endif