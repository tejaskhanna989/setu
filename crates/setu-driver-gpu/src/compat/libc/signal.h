/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_LIBC_SIGNAL_H
#define SETU_LIBC_SIGNAL_H
#include <sys/cdefs.h>
#include <sys/types.h>
__BEGIN_DECLS
typedef int sig_atomic_t;
/* What a signal handler's second argument points at (POSIX). The fields
   are the ones every architecture begins with; handlers here read none of
   the union. */
typedef struct {
	int si_signo;
	int si_errno;
	int si_code;
} siginfo_t;
typedef struct {
	unsigned long bits;
} sigset_t;
#define SIGABRT 6
#define SIGTRAP 5
#define SIGSEGV 11
#define SIGSYS 31
/* The number of signals: one past Linux's highest (64). */
#define NSIG 65
#define SA_SIGINFO 4
/* What sigaction() installs; the handler is either form, in one union as
   glibc declares it. */
struct sigaction {
	union {
		void (*sa_handler)(int);
		void (*sa_sigaction)(int, siginfo_t *, void *);
	};
	sigset_t sa_mask;
	int sa_flags;
	void (*sa_restorer)(void);
};
int sigaction(int signal, const struct sigaction *action, struct sigaction *old);
#define SIG_BLOCK 0
#define SIG_SETMASK 2
int sigfillset(sigset_t *set);
int sigdelset(sigset_t *set, int signal);
int pthread_sigmask(int how, const sigset_t *set, sigset_t *saved);
int sigprocmask(int how, const sigset_t *set, sigset_t *saved);
int raise(int signal);
__END_DECLS
#endif
