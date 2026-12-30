// SPDX-License-Identifier: MIT
#include "edos_sudo.h"
#include "session.h"

static int authorize(void) {
    if (!getuid()) return 0;
    OsAccount a={0};
    if (request(ACCOUNT_PROFILE,&a)) return -1;
    char prompt[80];
    snprintf(prompt,sizeof prompt,"[sudo] password for %s: ",a.name);
    int masked=request(ACCOUNT_PWFEEDBACK,&a)==0 && isatty(1);
    int rc=input(prompt,a.password,sizeof a.password,masked ? INPUT_MASKED : 1);
    if (!rc) rc=request(ACCOUNT_SUDO,&a);
    volatile char *p=a.password;
    for (size_t i=0;i<sizeof a.password;i++) p[i]=0;
    return rc;
}

int main(int argc,char **argv) {
    int i=1,login=0,check=0;
    char *shell[]={"/bin/sh.exe",NULL};
    for (;i<argc && argv[i][0]=='-';i++) {
        if (!strcmp(argv[i],"--")) { i++; break; }
        if (!strcmp(argv[i],"-u") && i+1<argc && !strcmp(argv[i+1],"root")) { i++; continue; }
        if (i+1!=argc) goto usage;
        if (!strcmp(argv[i],"-v") || !strcmp(argv[i],"-l")) check=1;
        else if (!strcmp(argv[i],"-i")) login=1;
        else if (strcmp(argv[i],"-s")) goto usage;
        argv=shell;
        i=0;
        break;
    }
    if (!argv[i]) goto usage;
    if (authorize()) {
        fputs("sudo: authentication failed or access denied\n",stderr);
        return 1;
    }
    if (check) {
        request(ACCOUNT_CANCEL,NULL);
        puts("Allowed to run all commands as root.");
        return 0;
    }
    if (setgid(0) || setuid(0)) { perror("sudo"); return 1; }
    if (login && efi64dos_syscall(SYS_CHDIR,(uintptr_t)"/home/root",0,0)) return 1;
    struct stat sb;
    char *path=NULL,exe[256];
    const char *search="/usr/bin:/bin";
    int rc=find_path(argv[i],&path,&sb,search,NULL,true,NULL);
    if (rc==NOT_FOUND && snprintf(exe,sizeof exe,"%s.exe",argv[i])<(int)sizeof exe)
        rc=find_path(exe,&path,&sb,search,NULL,true,NULL);
    if (rc!=FOUND) {fprintf(stderr,"sudo: %s: command not found\n",argv[i]);return 127;}
    char *env[]={"PATH=/usr/bin:/bin","USER=root","LOGNAME=root","HOME=/home/root",
                 "SHELL=/bin/sh.exe","TERM=edos-256color","COLORTERM=truecolor",NULL};
    sudo_execve(-1,path,argv+i,env,-1,0);
    perror(path);
    return 126;
usage:
    fputs("usage: sudo [-u root] [--] command [args...] | sudo -i|-s|-v|-l\n",stderr);
    return 2;
}
