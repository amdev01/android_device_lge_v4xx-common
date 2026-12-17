/*
 * Platform sleep stats for the msm8226 3.4 kernel.
 *
 * rpm_stats (qcom,sleep-stats-version 2) prints one record per RPM mode:
 *   RPM Mode:<4-char tag>
 *     count:<entries>
 *   actual last sleep(msec):<accumulated residency>
 * rpm_master_stats version 2 lists APSS, MPSS, LPSS, and PRONTO. Each
 * master's numshutdowns is a lifetime count, not a per-mode vote, and the
 * node has no accumulated vote time. The same counts are reported on every
 * mode, with time left at 0.
 *
 * If rpm_stats cannot be read, report one idle state with zero residency.
 * num_modes < 1 is a hard error in BatteryStats.
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LOG_TAG "QCOM PowerHAL"
#include <utils/Log.h>
#include <hardware/power.h>

#define RPM_STATS_PATH "/sys/kernel/debug/rpm_stats"
#define RPM_MASTER_STATS_PATH "/sys/kernel/debug/rpm_master_stats"
#define MAX_MODES 8
#define MAX_VOTERS 8
#define FILE_MAX 8192

struct rpm_mode {
    char name[POWER_STATE_NAME_MAX_LENGTH];
    uint64_t count;
    uint64_t residency_msec;
};

struct rpm_voter {
    char name[POWER_STATE_VOTER_NAME_MAX_LENGTH];
    uint64_t shutdowns;
};

static int read_debugfs(const char *path, char *buf, size_t buflen)
{
    int fd;
    ssize_t n;

    fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;
    n = read(fd, buf, buflen - 1);
    close(fd);
    if (n < 0)
        return -1;
    buf[n] = '\0';
    return 0;
}

static void copy_token(char *dst, size_t dstlen, const char *src, size_t n)
{
    size_t i;
    size_t o = 0;

    for (i = 0; i < n && o + 1 < dstlen; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '\0' || c == '\n' || c == '\r')
            break;
        if (!isprint(c))
            continue;
        dst[o++] = (char)c;
    }
    while (o > 0 && dst[o - 1] == ' ')
        o--;
    dst[o] = '\0';
}

static uint64_t value_after(const char *start, const char *end, const char *key)
{
    const char *p = start;
    size_t keylen = strlen(key);

    while (p < end && (p = strstr(p, key)) != NULL && p < end) {
        char *stop = NULL;
        uint64_t v;

        p += keylen;
        v = strtoull(p, &stop, 0);
        if (stop != p)
            return v;
    }
    return 0;
}

static int parse_modes(char *buf, struct rpm_mode *modes, int max)
{
    char *p = buf;
    int n = 0;

    while (n < max && (p = strstr(p, "RPM Mode:")) != NULL) {
        char *nl;
        char *next;
        char saved = 0;

        p += strlen("RPM Mode:");
        while (*p == ' ' || *p == '\t')
            p++;
        nl = strchr(p, '\n');
        if (!nl)
            break;
        copy_token(modes[n].name, sizeof(modes[n].name), p, (size_t)(nl - p));
        if (modes[n].name[0] == '\0')
            strlcpy(modes[n].name, "rpm", sizeof(modes[n].name));

        next = strstr(nl + 1, "RPM Mode:");
        if (next) {
            saved = *next;
            *next = '\0';
        }
        modes[n].count = value_after(nl, next ? next : nl + strlen(nl), "count:");
        modes[n].residency_msec = value_after(nl, next ? next : nl + strlen(nl),
                "actual last sleep(msec):");
        if (next)
            *next = saved;
        n++;
        p = next ? next : nl + 1;
    }
    return n;
}

static int parse_voters(char *buf, struct rpm_voter *voters, int max)
{
    char *line = buf;
    struct rpm_voter *cur = NULL;
    int n = 0;

    while (*line && n <= max) {
        char *nl = strchr(line, '\n');
        char *body;
        size_t len;

        if (!nl)
            nl = line + strlen(line);
        len = (size_t)(nl - line);
        if (len > 0 && line[0] != ' ' && line[0] != '\t') {
            if (n < max) {
                cur = &voters[n++];
                copy_token(cur->name, sizeof(cur->name), line, len);
                cur->shutdowns = 0;
                if (cur->name[0] == '\0')
                    n--;
            } else {
                cur = NULL;
            }
        } else if (cur) {
            body = line;
            while (*body == ' ' || *body == '\t')
                body++;
            if (strncmp(body, "numshutdowns:", 13) == 0)
                cur->shutdowns = strtoull(body + 13, NULL, 0);
        }
        if (*nl == '\0')
            break;
        line = nl + 1;
    }
    return n;
}

static int load_stats(struct rpm_mode *modes, int *nmodes,
        struct rpm_voter *voters, int *nvoters)
{
    char buf[FILE_MAX];

    *nmodes = 0;
    *nvoters = 0;
    if (read_debugfs(RPM_STATS_PATH, buf, sizeof(buf)) == 0)
        *nmodes = parse_modes(buf, modes, MAX_MODES);
    if (read_debugfs(RPM_MASTER_STATS_PATH, buf, sizeof(buf)) == 0)
        *nvoters = parse_voters(buf, voters, MAX_VOTERS);
    return *nmodes;
}

ssize_t v4xx_get_number_of_platform_modes(struct power_module *module __unused)
{
    struct rpm_mode modes[MAX_MODES];
    struct rpm_voter voters[MAX_VOTERS];
    int nmodes, nvoters;

    if (load_stats(modes, &nmodes, voters, &nvoters) < 1)
        return 1;
    return nmodes;
}

int v4xx_get_voter_list(struct power_module *module __unused, size_t *voter)
{
    struct rpm_mode modes[MAX_MODES];
    struct rpm_voter voters[MAX_VOTERS];
    int nmodes, nvoters, i;

    if (!voter)
        return -EINVAL;
    if (load_stats(modes, &nmodes, voters, &nvoters) < 1) {
        voter[0] = 0;
        return 0;
    }
    for (i = 0; i < nmodes; i++)
        voter[i] = (size_t)nvoters;
    return 0;
}

int v4xx_get_platform_low_power_stats(struct power_module *module __unused,
        power_state_platform_sleep_state_t *list)
{
    struct rpm_mode modes[MAX_MODES];
    struct rpm_voter voters[MAX_VOTERS];
    int nmodes, nvoters, i, j;

    if (!list)
        return -EINVAL;

    if (load_stats(modes, &nmodes, voters, &nvoters) < 1) {
        strlcpy(list[0].name, "rpm-sleep", sizeof(list[0].name));
        list[0].residency_in_msec_since_boot = 0;
        list[0].total_transitions = 0;
        list[0].supported_only_in_suspend = false;
        list[0].number_of_voters = 0;
        return 0;
    }

    for (i = 0; i < nmodes; i++) {
        strlcpy(list[i].name, modes[i].name, sizeof(list[i].name));
        list[i].residency_in_msec_since_boot = modes[i].residency_msec;
        list[i].total_transitions = modes[i].count;
        list[i].supported_only_in_suspend = false;
        list[i].number_of_voters = (uint32_t)nvoters;
        if (!list[i].voters)
            continue;
        for (j = 0; j < nvoters; j++) {
            strlcpy(list[i].voters[j].name, voters[j].name,
                    sizeof(list[i].voters[j].name));
            list[i].voters[j].total_time_in_msec_voted_for_since_boot = 0;
            list[i].voters[j].total_number_of_times_voted_since_boot =
                    voters[j].shutdowns;
        }
    }
    return 0;
}
