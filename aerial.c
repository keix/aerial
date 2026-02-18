// aerial.c
// Unlicense

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <libgen.h>
#include <linux/input.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static volatile sig_atomic_t running = 1;

static void handle_sig(int sig) {
    (void)sig;
    running = 0;
}

static void daemonize(void) {
    pid_t pid = fork();
    if (pid < 0)
        exit(EXIT_FAILURE);

    if (pid > 0)
        exit(EXIT_SUCCESS);

    if (setsid() < 0)
        exit(EXIT_FAILURE);

    pid = fork();
    if (pid < 0)
        exit(EXIT_FAILURE);

    if (pid > 0)
        exit(EXIT_SUCCESS);

    umask(0);
    chdir("/");

    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
}

#define SYS_INPUT_PATH "/sys/class/input/"
#define BYID_PATTERN "/dev/input/by-id/*-event-mouse"

static int contains_mouse(const char *event_name) {
    char *sys_path = NULL;

    if (asprintf(&sys_path, SYS_INPUT_PATH "%s/device/name", event_name) < 0)
        return 0;

    FILE *f = fopen(sys_path, "r");
    free(sys_path);
    if (!f)
        return 0;

    char buf[256];
    if (!fgets(buf, sizeof(buf), f)) {
        fclose(f);
        return 0;
    }

    fclose(f);

    buf[strcspn(buf, "\n")] = '\0';

    return strstr(buf, "Mouse") != NULL;
}

static char *find_mouse_device(void) {
    glob_t g = {0};

    if (glob(BYID_PATTERN, 0, NULL, &g) != 0)
        return NULL;

    for (size_t i = 0; i < g.gl_pathc; i++) {
        char *resolved = realpath(g.gl_pathv[i], NULL);
        if (!resolved)
            continue;

        char *copy = strdup(resolved);
        if (!copy) {
            free(resolved);
            continue;
        }

        char *event = basename(copy);

        if (contains_mouse(event)) {
            free(copy);
            globfree(&g);
            return resolved;
        }

        free(copy);
        free(resolved);
    }

    globfree(&g);
    return NULL;
}

static FILE *perl_pipe = NULL;

static void start_perl(void) {
    signal(SIGPIPE, SIG_IGN);

    perl_pipe = popen("perl ./aerial.pl", "w");
    if (!perl_pipe) {
        perror("popen");
        exit(EXIT_FAILURE);
    }
}

static void send_to_perl(int code) {
    if (!perl_pipe)
        return;

    if (dprintf(fileno(perl_pipe), "%d\n", code) < 0) {
        if (errno == EPIPE) {
            pclose(perl_pipe);
            perl_pipe = NULL;
        } else {
            perror("dprintf");
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "-d") == 0)
        daemonize();

    signal(SIGTERM, handle_sig);
    signal(SIGINT, handle_sig);

    char *dev = find_mouse_device();
    if (!dev) {
        fputs("aerial: mouse device not found\n", stderr);
        return EXIT_FAILURE;
    }

    printf("aerial: using %s\n", dev);

    int fd = open(dev, O_RDONLY);
    if (fd < 0) {
        perror("open");
        free(dev);
        return EXIT_FAILURE;
    }

    start_perl();

    struct input_event ev;

    while (running) {
        ssize_t n = read(fd, &ev, sizeof(ev));

        if (n < 0) {
            if (errno == EINTR)
                continue;

            perror("read");
            break;
        }

        if (!running)
            break;

        if (n != sizeof(ev))
            continue;

        if (ev.type == EV_KEY && ev.value == 1) {
            send_to_perl(ev.code);
        }
    }

    if (perl_pipe)
        pclose(perl_pipe);

    close(fd);
    free(dev);

    return EXIT_SUCCESS;
}
