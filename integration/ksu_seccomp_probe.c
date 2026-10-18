/* Verify the narrowly scoped KSU fd-install exception under an active filter.
 * Does not request root or change persistent state. --deny drops to nobody.
 */
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <linux/filter.h>
#include <linux/seccomp.h>

int main(int argc, char **argv)
{
    int deny = argc > 1 && !strcmp(argv[1], "--deny");
    int fd = -1, saved_errno;
    long result;
    char path[64], name[128] = {0};
    struct sock_filter insns[] = {
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, SYS_reboot, 0, 1),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ERRNO | EPERM),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
    };
    struct sock_fprog prog = { .len = sizeof(insns) / sizeof(insns[0]), .filter = insns };
    if (deny && (setgid(65534) || setuid(65534))) { perror("drop uid"); return 2; }
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) ||
        prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog)) { perror("filter"); return 2; }
    errno = 0;
    result = syscall(SYS_reboot, 0, 0, 0, NULL);
    saved_errno = errno;
    printf("uid=%u ordinary_reboot=%ld errno=%d\n", getuid(), result, saved_errno);
    if (result != -1 || saved_errno != EPERM) return 3;
    errno = 0;
    result = syscall(SYS_reboot, 0xDEADBEEFUL, 0xCAFEBABEUL, 0, &fd);
    saved_errno = errno;
    if (fd >= 0) {
        snprintf(path, sizeof(path), "/proc/self/fd/%d", fd);
        if (readlink(path, name, sizeof(name) - 1) < 0) { perror("fd name"); return 4; }
        close(fd);
    }
    printf("driver_install=%ld errno=%d fd=%d name=%s\n", result, saved_errno, fd, name);
    if (deny) return fd == -1 && result == -1 && saved_errno == EPERM ? 0 : 5;
    return fd >= 0 && !strcmp(name, "anon_inode:[ksu_driver]") ? 0 : 6;
}
