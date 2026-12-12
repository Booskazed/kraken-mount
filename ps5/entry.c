/* Payload entry, linked in front of Rust's main with -Wl,--wrap=main. elfldr starts a payload
 * with no arguments and no terminal; this names the process and hands over to the Rust main. */
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>

#define PROC_NAME "kraken-mount.elf"
/* Seconds before the one rename: a startup bundle sends kstuff in the same second as this payload. */
#define NAME_DELAY_S 20

extern int __real_main(int argc, char **argv);

/* On the PS5 the process list shows the name of whichever thread named itself last (measured by
 * PS5Upload, its issue #593), so a std thread name ("files", via the shim's pthread_setname_np)
 * would take the process name instead (linker.sh): thread names are dropped, the process is
 * renamed once, by name_later. */
void __wrap_pthread_set_name_np(pthread_t thread, const char *name) {
    (void)thread;
    (void)name;
}

/* elfldr names raw-byte payloads "payload.elf"; thr_set_name(-1) renames the process, as elfldr's
 * own elfldr_set_procname does. ponytail: once, NAME_DELAY_S after start, from this thread alone:
 * renaming at entry and from every new std thread at startup went with a kernel panic on the
 * first boot of a Y2JB bundle that loads kstuff right after this payload (2 of 2 boots; the same
 * bundle with 0.4.4, which never renames, boots fine). The first NAME_DELAY_S show "payload.elf". */
static void *name_later(void *arg) {
    (void)arg;
    sleep(NAME_DELAY_S);
    syscall(SYS_thr_set_name, -1L, PROC_NAME);
    return NULL;
}

int __wrap_main(int argc, char **argv) {
    pthread_t t;
    if (pthread_create(&t, NULL, name_later, NULL) == 0)
        pthread_detach(t);
    return __real_main(argc, argv);
}
