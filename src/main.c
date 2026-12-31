// SPDX-License-Identifier: MIT
#include "edos_sudo.h"
#include "sudo_version.h"
#include "session.h"
#include <getopt.h>

#ifndef EDOS_PASSWD_TRIES
#define EDOS_PASSWD_TRIES 1
#endif

static int authorize(void) {
    if (!getuid()) return 0;
    OsAccount a={0};
    if (request(ACCOUNT_PROFILE,&a)) return -1;
    char prompt[80];
    snprintf(prompt,sizeof prompt,"[sudo] password for %s: ",a.name);
    int masked=request(ACCOUNT_PWFEEDBACK,&a)==0 && isatty(1);
    if (!request(ACCOUNT_LECTURE,&a)) {
        fputs("\nYou are about to run a command as root.\n"
              "Respect other users' privacy, check the command carefully,\n"
              "and remember that your changes can affect the entire system.\n\n",stderr);
    }
    for (int attempt=0; attempt<EDOS_PASSWD_TRIES; ++attempt) {
        int cancelled=input(prompt,a.password,sizeof a.password,masked ? INPUT_MASKED : 1);
        int rc=cancelled ? -1 : request(ACCOUNT_SUDO,&a);
        volatile char *p=a.password;
        for (size_t i=0;i<sizeof a.password;i++) p[i]=0;
        if (cancelled || !rc) return rc;
        if (attempt+1<EDOS_PASSWD_TRIES) fputs("Sorry, try again.\n",stderr);
    }
    return -1;
}

static void usage(FILE *out) {
    fputs("usage: sudo [-n] [-u root] [--] command [args...]\n"
          "       sudo [-n] -i|-s|-v|-l\n"
          "       sudo -h|-V\n",out);
}

int main(int argc,char **argv) {
    static const struct option options[]={
        {"help",no_argument,NULL,'h'},
        {"version",no_argument,NULL,'V'},
        {"validate",no_argument,NULL,'v'},
        {"list",no_argument,NULL,'l'},
        {"login",no_argument,NULL,'i'},
        {"shell",no_argument,NULL,'s'},
        {"user",required_argument,NULL,'u'},
        {"non-interactive",no_argument,NULL,'n'},
        {NULL,0,NULL,0}
    };
    int mode=0,noninteractive=0,c;
    // Stop at the command so its flags are passed through unchanged.
    while ((c=getopt_long(argc,argv,"+hVvlisu:n",options,NULL))!=-1) {
        switch (c) {
        case 'u':
            if (strcmp(optarg,"root") && strcmp(optarg,"#0")) {
                fputs("sudo: only the root target is supported\n",stderr);
                return 1;
            }
            break;
        case 'n': noninteractive=1; break;
        case 'h': case 'V': case 'v': case 'l': case 'i': case 's':
            if (mode && mode!=c) goto invalid;
            mode=c;
            break;
        default: goto invalid;
        }
    }
    int i=optind;
    if (mode && i!=argc) goto invalid;
    if (mode=='V') {
        puts("Sudo version " SUDO_VERSION " (EFI64-DOS)");
        return 0;
    }
    if (mode=='h') {
        usage(stdout);
        puts("  -h, --help             display this help\n"
             "  -V, --version          display version information\n"
             "  -v, --validate         verify credentials without running a command\n"
             "  -l, --list             list permitted commands\n"
             "  -n, --non-interactive  fail if a password is required\n"
             "  -u, --user=root        select the root account\n"
             "  -i, --login            start a shell in /home/root\n"
             "  -s, --shell            start a shell in the current directory\n"
             "  --                     end sudo options");
        return 0;
    }
    if (!mode && i==argc) goto invalid;
    if (noninteractive && getuid()) {
        fputs("sudo: a password is required\n",stderr);
        return 1;
    }
    char *shell[]={"/bin/sh.exe",NULL};
    if (mode=='i' || mode=='s') {
        argv=shell;
        i=0;
    }
    if (authorize()) {
        fputs("sudo: authentication failed or access denied\n",stderr);
        return 1;
    }
    if (mode=='v' || mode=='l') {
        request(ACCOUNT_CANCEL,NULL);
        if (mode=='l') puts("Allowed to run all commands as root.");
        return 0;
    }
    if (setgid(0) || setuid(0)) { perror("sudo"); return 1; }
    if (mode=='i' && efi64dos_syscall(SYS_CHDIR,(uintptr_t)"/home/root",0,0)) return 1;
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
invalid:
    usage(stderr);
    return 2;
}
