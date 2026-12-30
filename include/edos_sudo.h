// SPDX-License-Identifier: MIT
#pragma once
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define debug_decl(...)
#define sudo_debug_printf(...)
#define sudo_debug_execve(...)
#define debug_return_bool(v) return (v)
#define debug_return_str(v) return (v)
#define debug_return_const_ptr(v) return (v)
#define debug_return_ptr(v) return (v)
#define debug_return_int(v) return (v)
#define ISSET(v,m) ((v)&(m))
#define ssizeof(x) ((ssize_t)sizeof(x))
#define _PATH_SUDO_BSHELL "/bin/sh.exe"
#define sudo_basename sudo_basename_v1
#define sudo_strsplit sudo_strsplit_v1
enum { FOUND, NOT_FOUND, NOT_FOUND_DOT, NOT_FOUND_ERROR };
char *sudo_basename(const char *);
const char *sudo_strsplit(const char *,const char *,const char *,const char **);
char *rationalize_path(char *,bool);
bool sudo_goodpath(const char *,const char *,struct stat *);
int find_path(const char *,char **,struct stat *,const char *,const char *,bool,char *const *);
int sudo_execve(int,const char *,char *const *,char **,int,unsigned);
