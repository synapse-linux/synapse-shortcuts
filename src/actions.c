// SPDX-License-Identifier: MIT
#define _POSIX_C_SOURCE 200809L
#include "actions.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

#define ACTION_ID_MAX 63U
#define ACTION_ARG_MAX 12U
#define ACTION_COMMAND_MAX 2U
#define ACTION_WAIT_STEPS 500U
#define ACTION_WAIT_NS 10000000L
#define ACTION_PATH_MAX 4096U
#define ACTION_PID_MAX 31U
#define ACTION_PROC_MAX 32768U
#define QS_PID_TOKEN "@synapse-qs-pid@"

typedef struct {
    bool detached;
    const char *argv[ACTION_ARG_MAX];
} action_command;

typedef struct {
    const char *id;
    action_command commands[ACTION_COMMAND_MAX];
} shortcut_action;

#define CMD_WAIT(...) {false, {__VA_ARGS__, NULL}}
#define CMD_DETACH(...) {true, {__VA_ARGS__, NULL}}
#define NO_CMD {false, {NULL}}
#define HYPR(EXPR) CMD_WAIT("/usr/bin/hyprctl", "dispatch", EXPR)
#define QS0(METHOD) CMD_WAIT("/usr/bin/qs", "ipc", "--pid", QS_PID_TOKEN, "call", "synapse", METHOD)
#define QS1(METHOD, ARG) CMD_WAIT("/usr/bin/qs", "ipc", "--pid", QS_PID_TOKEN, "call", "synapse", METHOD, ARG)

static const shortcut_action actions[] = {
    {"guide.open", {QS0("shortcutGuide"), NO_CMD}},
    {"menu.open", {QS0("menu"), NO_CMD}},
    {"panel.session", {QS1("panel", "session"), NO_CMD}},
    {"window.context-menu", {QS0("windowContextMenu"), NO_CMD}},
    {"app.terminal", {CMD_DETACH("/usr/bin/foot"), NO_CMD}},
    {"app.files", {CMD_DETACH("/usr/bin/foot", "--title=Synapse Files", "/usr/bin/synapse-files", "tui"), NO_CMD}},
    {"window.close", {HYPR("hl.dsp.window.close()"), NO_CMD}},
    {"window.toggle-floating", {HYPR("hl.dsp.window.float({ action = \"toggle\" })"), NO_CMD}},
    {"window.toggle-split", {HYPR("hl.dsp.layout(\"togglesplit\")"), NO_CMD}},
    {"window.drag-move", {HYPR("hl.dsp.window.drag()"), NO_CMD}},
    {"window.drag-resize", {HYPR("hl.dsp.window.resize()"), NO_CMD}},
    {"window.dedicated-fullscreen", {QS0("dedicatedFullscreen"), NO_CMD}},
    {"workspace.base-1", {CMD_WAIT("/usr/bin/synapse-workspaces", "activate", "base:1", "--format", "json"), NO_CMD}},
    {"workspace.base-2", {CMD_WAIT("/usr/bin/synapse-workspaces", "activate", "base:2", "--format", "json"), NO_CMD}},
    {"workspace.base-3", {CMD_WAIT("/usr/bin/synapse-workspaces", "activate", "base:3", "--format", "json"), NO_CMD}},
    {"workspace.base-4", {CMD_WAIT("/usr/bin/synapse-workspaces", "activate", "base:4", "--format", "json"), NO_CMD}},
    {"workspace.parent", {CMD_WAIT("/usr/bin/synapse-workspaces", "navigate", "up", "--format", "json"), NO_CMD}},
    {"workspace.child", {CMD_WAIT("/usr/bin/synapse-workspaces", "navigate", "down", "--format", "json"), NO_CMD}},
    {"window.focus-left", {HYPR("hl.dsp.focus({ direction = \"left\" })"), NO_CMD}},
    {"window.focus-right", {HYPR("hl.dsp.focus({ direction = \"right\" })"), NO_CMD}},
    {"window.focus-up", {HYPR("hl.dsp.focus({ direction = \"up\" })"), NO_CMD}},
    {"window.focus-down", {HYPR("hl.dsp.focus({ direction = \"down\" })"), NO_CMD}},
    {"window.swap-left", {HYPR("hl.dsp.window.swap({ direction = \"left\" })"), NO_CMD}},
    {"window.swap-right", {HYPR("hl.dsp.window.swap({ direction = \"right\" })"), NO_CMD}},
    {"window.swap-up", {HYPR("hl.dsp.window.swap({ direction = \"up\" })"), NO_CMD}},
    {"window.swap-down", {HYPR("hl.dsp.window.swap({ direction = \"down\" })"), NO_CMD}},
    {"theme.choose", {QS0("themePicker"), NO_CMD}},
    {"background.choose", {QS0("backgroundPicker"), NO_CMD}},
    {"panel.audio", {QS1("panel", "audio"), NO_CMD}},
    {"panel.bluetooth", {QS1("panel", "bluetooth"), NO_CMD}},
    {"panel.network", {QS1("panel", "network"), NO_CMD}},
    {"brightness.up", {CMD_WAIT("/usr/bin/brightnessctl", "set", "+5%"), NO_CMD}},
    {"brightness.down", {CMD_WAIT("/usr/bin/brightnessctl", "set", "5%-"), NO_CMD}},
    {"volume.up", {CMD_WAIT("/usr/bin/wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", "5%+"), NO_CMD}},
    {"volume.down", {CMD_WAIT("/usr/bin/wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", "5%-"), NO_CMD}},
    {"volume.mute", {CMD_WAIT("/usr/bin/wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", "toggle"), NO_CMD}},
    {"window.pseudo", {HYPR("hl.dsp.window.pseudo()"), NO_CMD}},
    {"workspace.scratchpad-toggle", {HYPR("hl.dsp.workspace.toggle_special(\"scratchpad\")"), NO_CMD}},
    {"window.scratchpad-move", {HYPR("hl.dsp.window.move({ workspace = \"special:scratchpad\", follow = false })"), NO_CMD}},
    {"window.cycle-next", {
        HYPR("hl.dsp.window.cycle_next()"),
        HYPR("hl.dsp.window.bring_to_top()")
    }},
    {"window.cycle-previous", {
        HYPR("hl.dsp.window.cycle_next({ next = false })"),
        HYPR("hl.dsp.window.bring_to_top()")
    }},
    {"window.resize-left-100", {HYPR("hl.dsp.window.resize({ x = -100, y = 0, relative = true })"), NO_CMD}},
    {"window.resize-right-100", {HYPR("hl.dsp.window.resize({ x = 100, y = 0, relative = true })"), NO_CMD}},
    {"window.resize-up-100", {HYPR("hl.dsp.window.resize({ x = 0, y = -100, relative = true })"), NO_CMD}},
    {"window.resize-down-100", {HYPR("hl.dsp.window.resize({ x = 0, y = 100, relative = true })"), NO_CMD}},
    {"window.resize-left-25", {HYPR("hl.dsp.window.resize({ x = -25, y = 0, relative = true })"), NO_CMD}},
    {"window.resize-right-25", {HYPR("hl.dsp.window.resize({ x = 25, y = 0, relative = true })"), NO_CMD}},
    {"window.resize-up-25", {HYPR("hl.dsp.window.resize({ x = 0, y = -25, relative = true })"), NO_CMD}},
    {"window.resize-down-25", {HYPR("hl.dsp.window.resize({ x = 0, y = 25, relative = true })"), NO_CMD}},
    {"window.resize-left-300", {HYPR("hl.dsp.window.resize({ x = -300, y = 0, relative = true })"), NO_CMD}},
    {"window.resize-right-300", {HYPR("hl.dsp.window.resize({ x = 300, y = 0, relative = true })"), NO_CMD}},
    {"window.resize-up-300", {HYPR("hl.dsp.window.resize({ x = 0, y = -300, relative = true })"), NO_CMD}},
    {"window.resize-down-300", {HYPR("hl.dsp.window.resize({ x = 0, y = 300, relative = true })"), NO_CMD}},
    {"microphone.mute", {CMD_WAIT("/usr/bin/wpctl", "set-mute", "@DEFAULT_AUDIO_SOURCE@", "toggle"), NO_CMD}},
    {"brightness.maximum", {CMD_WAIT("/usr/bin/brightnessctl", "set", "100%"), NO_CMD}},
    {"brightness.minimum", {CMD_WAIT("/usr/bin/brightnessctl", "set", "1%"), NO_CMD}},
    {"volume.up-precise", {CMD_WAIT("/usr/bin/wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", "1%+"), NO_CMD}},
    {"volume.down-precise", {CMD_WAIT("/usr/bin/wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", "1%-"), NO_CMD}},
    {"brightness.up-precise", {CMD_WAIT("/usr/bin/brightnessctl", "set", "+1%"), NO_CMD}},
    {"brightness.down-precise", {CMD_WAIT("/usr/bin/brightnessctl", "set", "1%-"), NO_CMD}},
    {"media.next", {CMD_WAIT("/usr/bin/playerctl", "next"), NO_CMD}},
    {"media.play-pause", {CMD_WAIT("/usr/bin/playerctl", "play-pause"), NO_CMD}},
    {"media.previous", {CMD_WAIT("/usr/bin/playerctl", "previous"), NO_CMD}}
};

static const shortcut_action *find_action(const char *id) {
    if (!id) return NULL;
    for (size_t index = 0U; index < sizeof(actions) / sizeof(actions[0]); index++)
        if (strcmp(id, actions[index].id) == 0) return &actions[index];
    return NULL;
}

bool shortcut_action_id_valid(const char *value) {
    if (!value || !value[0] || strlen(value) > ACTION_ID_MAX) return false;
    for (const unsigned char *cursor = (const unsigned char *)value; *cursor; cursor++)
        if (!( (*cursor >= 'a' && *cursor <= 'z')
               || (*cursor >= '0' && *cursor <= '9')
               || *cursor == '-' || *cursor == '.')) return false;
    return true;
}

bool shortcut_action_exists(const char *id) {
    return shortcut_action_id_valid(id) && find_action(id) != NULL;
}

size_t shortcut_action_count(void) {
    return sizeof(actions) / sizeof(actions[0]);
}

static bool test_root(char output[ACTION_PATH_MAX]) {
    const char *root = getenv("SYNAPSE_SHORTCUTS_TEST_ROOT");
    if (!root || !root[0]) {
        output[0] = '\0';
        return true;
    }
    const char *allow = getenv("SYNAPSE_SHORTCUTS_ALLOW_TEST_ACTIONS");
    if (!allow || strcmp(allow, "1") != 0
        || root[0] != '/' || strlen(root) >= ACTION_PATH_MAX - 32U
        || strstr(root, "/../") || (strlen(root) >= 3U && strcmp(root + strlen(root) - 3U, "/..") == 0))
        return false;
    snprintf(output, ACTION_PATH_MAX, "%s", root);
    size_t length = strlen(output);
    while (length > 1U && output[length - 1U] == '/') output[--length] = '\0';
    return true;
}

static int resolved_path(const char *root, const char *path,
                         char output[ACTION_PATH_MAX]) {
    if (!path || path[0] != '/') return -1;
    int written = root[0] ? snprintf(output, ACTION_PATH_MAX, "%s%s", root, path)
                          : snprintf(output, ACTION_PATH_MAX, "%s", path);
    return written > 0 && (size_t)written < ACTION_PATH_MAX ? 0 : -1;
}

static bool parse_pid_text(const char *value, pid_t *pid) {
    if (!value || !value[0] || !pid) return false;
    unsigned long parsed = 0UL;
    size_t length = 0U;
    for (const unsigned char *cursor = (const unsigned char *)value; *cursor; cursor++) {
        if (*cursor < '0' || *cursor > '9' || ++length > 10U) return false;
        parsed = parsed * 10UL + (unsigned long)(*cursor - '0');
        if (parsed > 2147483647UL) return false;
    }
    if (parsed == 0UL) return false;
    *pid = (pid_t)parsed;
    return true;
}

static int resolve_qs_pid(const char *root, char output[ACTION_PID_MAX + 1U]) {
    if (!output) return -1;
    if (root && root[0]) {
        const char *fixture = getenv("SYNAPSE_SHORTCUTS_TEST_QS_PID");
        pid_t parsed = 0;
        if (!parse_pid_text(fixture, &parsed)) {
            errno = EINVAL;
            return -1;
        }
        int written = snprintf(output, ACTION_PID_MAX + 1U, "%ld", (long)parsed);
        return written > 0 && (size_t)written <= ACTION_PID_MAX ? 0 : -1;
    }

    DIR *proc = opendir("/proc");
    if (!proc) return -1;
    pid_t selected = 0;
    size_t numeric_count = 0U;
    int result = 0;
    struct dirent *entry = NULL;
    while ((entry = readdir(proc)) != NULL) {
        pid_t candidate = 0;
        if (!parse_pid_text(entry->d_name, &candidate)) continue;
        if (++numeric_count > ACTION_PROC_MAX) {
            errno = E2BIG;
            result = -1;
            break;
        }
        char path[ACTION_PATH_MAX];
        int written = snprintf(path, sizeof(path), "/proc/%ld", (long)candidate);
        if (written <= 0 || (size_t)written >= sizeof(path)) continue;
        struct stat state;
        if (stat(path, &state) != 0 || state.st_uid != getuid()) continue;
        written = snprintf(path, sizeof(path), "/proc/%ld/exe", (long)candidate);
        if (written <= 0 || (size_t)written >= sizeof(path)) continue;
        char executable[ACTION_PATH_MAX];
        ssize_t length = readlink(path, executable, sizeof(executable) - 1U);
        if (length <= 0 || (size_t)length >= sizeof(executable)) continue;
        executable[length] = '\0';
        if (strcmp(executable, "/usr/lib/synapse-quickshell/qs") != 0
            && strcmp(executable, "/usr/lib/quickshell/qs") != 0
            && strcmp(executable, "/usr/bin/qs") != 0
            && strcmp(executable, "/usr/bin/quickshell") != 0)
            continue;
        if (selected != 0) {
            errno = EEXIST;
            result = -1;
            break;
        }
        selected = candidate;
    }
    (void)closedir(proc);
    if (result != 0) return -1;
    if (selected == 0) {
        errno = ENOENT;
        return -1;
    }
    int written = snprintf(output, ACTION_PID_MAX + 1U, "%ld", (long)selected);
    return written > 0 && (size_t)written <= ACTION_PID_MAX ? 0 : -1;
}

static int wait_for_child(pid_t child) {
    const struct timespec pause = {.tv_sec = 0, .tv_nsec = ACTION_WAIT_NS};
    for (size_t step = 0U; step < ACTION_WAIT_STEPS; step++) {
        int status = 0;
        pid_t result = waitpid(child, &status, WNOHANG);
        if (result == child)
            return WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 0 : -1;
        if (result < 0) return -1;
        (void)nanosleep(&pause, NULL);
    }
    (void)kill(child, SIGTERM);
    (void)waitpid(child, NULL, 0);
    errno = ETIMEDOUT;
    return -1;
}

static int run_command(const action_command *command, const char *root) {
    if (!command || !command->argv[0]) return 0;
    char executable[ACTION_PATH_MAX];
    if (resolved_path(root, command->argv[0], executable) != 0) return -1;

    char *arguments[ACTION_ARG_MAX];
    char qs_pid[ACTION_PID_MAX + 1U];
    bool qs_pid_resolved = false;
    size_t count = 0U;
    for (; count + 1U < ACTION_ARG_MAX && command->argv[count]; count++) {
        if (count == 0U) {
            arguments[count] = executable;
        } else if (strcmp(command->argv[count], QS_PID_TOKEN) == 0) {
            if (!qs_pid_resolved && resolve_qs_pid(root, qs_pid) != 0) return -1;
            qs_pid_resolved = true;
            arguments[count] = qs_pid;
        } else {
            arguments[count] = (char *)command->argv[count];
        }
    }
    if (command->argv[count] != NULL) {
        errno = E2BIG;
        return -1;
    }
    arguments[count] = NULL;

    posix_spawn_file_actions_t file_actions;
    if (posix_spawn_file_actions_init(&file_actions) != 0) return -1;
    int setup = posix_spawn_file_actions_addopen(&file_actions, STDOUT_FILENO,
                                                  "/dev/null", O_WRONLY, 0)
        || posix_spawn_file_actions_addopen(&file_actions, STDERR_FILENO,
                                            "/dev/null", O_WRONLY, 0);
    if (setup) {
        (void)posix_spawn_file_actions_destroy(&file_actions);
        errno = EIO;
        return -1;
    }
    pid_t child = -1;
    int spawned = posix_spawn(&child, executable, &file_actions, NULL, arguments, environ);
    (void)posix_spawn_file_actions_destroy(&file_actions);
    if (spawned != 0) {
        errno = spawned;
        return -1;
    }
    return command->detached ? 0 : wait_for_child(child);
}

int shortcut_action_invoke(const char *id) {
    const shortcut_action *action = find_action(id);
    if (!action) {
        errno = ENOENT;
        return 3;
    }
    char root[ACTION_PATH_MAX];
    if (!test_root(root)) {
        errno = EPERM;
        return 2;
    }
    for (size_t index = 0U; index < ACTION_COMMAND_MAX; index++) {
        if (!action->commands[index].argv[0]) break;
        if (run_command(&action->commands[index], root) != 0) return 1;
    }
    return 0;
}
