/* Simulated sensor monitor. Host-side C99, no hardware needed.
 * The limits below are ASSUMPTIONS for this exercise (see README). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VALUE_MIN 0.0
#define VALUE_MAX 100.0
#define PERIOD_S 3600LL
#define HEADER "sample_id,timestamp,sensor,value,threshold,status"

typedef enum { NORMAL, ALARM, OUT_OF_RANGE, MISSING, INVALID } Result;
static const char *NAMES[] = {"NORMAL","ALARM","OUT_OF_RANGE","MISSING","INVALID"};

static int number(const char *s, double *out) {
    char *end;
    *out = strtod(s, &end);
    return end != s && *end == '\0' && isfinite(*out);
}

/* Strict YYYY-MM-DDTHH:MM:SSZ to seconds since 1970-01-01. */
static int parse_time(const char *s, long long *out) {
    int y, mo, d, h, mi, se, n = 0;
    static const int len[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (strlen(s) != 20 ||
        sscanf(s, "%4d-%2d-%2dT%2d:%2d:%2dZ%n", &y,&mo,&d,&h,&mi,&se,&n) != 6 || n != 20)
        return 0;
    int leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    if (mo < 1 || mo > 12 || d < 1 || d > len[mo-1] + (mo == 2 && leap) ||
        h < 0 || h > 23 || mi < 0 || mi > 59 || se < 0 || se > 59) return 0;
    long long yy = y - (mo <= 2);
    long long doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long long days = yy*365 + yy/4 - yy/100 + yy/400 + doy - 719468;
    *out = days*86400 + h*3600 + mi*60 + se;
    return 1;
}

/* f: sample_id,timestamp,sensor,value,threshold,status */
static Result classify(char *f[6], const char **why) {
    double v, t;
    long long ts;
    for (int i = 0; i < 6; i++)
        if (f[i][0] == '\0') { *why = "empty field"; return MISSING; }
    if (!parse_time(f[1], &ts)) { *why = "bad timestamp"; return INVALID; }
    if (strcmp(f[2],"voltage") && strcmp(f[2],"current") && strcmp(f[2],"temperature")) {
        *why = "unknown sensor"; return INVALID;
    }
    if (!number(f[3], &v) || !number(f[4], &t)) { *why = "non-numeric"; return INVALID; }
    if (strcmp(f[5],"open") && strcmp(f[5],"pending") && strcmp(f[5],"closed")) {
        *why = "unknown status"; return INVALID;
    }
    if (t < VALUE_MIN || t > VALUE_MAX) { *why = "threshold outside 0..100"; return INVALID; }
    if (v < VALUE_MIN || v > VALUE_MAX) { *why = "value outside 0..100"; return OUT_OF_RANGE; }
    if (v > t) { *why = "value above threshold"; return ALARM; }
    *why = "within limits";
    return NORMAL;
}

static void chomp(char *s) { s[strcspn(s, "\r\n")] = '\0'; }

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "usage: %s input.csv output.csv\n", argv[0]); return 2; }
    FILE *in = fopen(argv[1], "r");
    if (!in) { puts("error=cannot_open"); return 1; }
    char line[512];
    if (!fgets(line, sizeof line, in)) { puts("error=empty_file"); fclose(in); return 1; }
    chomp(line);
    if (strcmp(line, HEADER)) { puts("error=bad_header"); fclose(in); return 1; }
    FILE *out = fopen(argv[2], "w");
    if (!out) { puts("error=cannot_write"); fclose(in); return 1; }
    fputs("line,sample_id,result,reason,missing_before\n", out);

    int rows = 0, count[5] = {0}, lineno = 1, have_prev = 0;
    long long prev = 0, gaps = 0, timing = 0;
    while (fgets(line, sizeof line, in)) {
        lineno++;
        int too_long = !strchr(line, '\n') && !feof(in);
        if (too_long) { int c; while ((c = fgetc(in)) != '\n' && c != EOF) {} }
        chomp(line);
        rows++;
        char *f[6], *p = line;
        int n = 0;
        while (n < 6) {              /* keeps empty fields, unlike strtok */
            f[n++] = p;
            p = strchr(p, ',');
            if (!p) break;
            *p++ = '\0';
        }
        const char *why;
        Result r;
        long long missing = 0, ts;
        if (too_long)              { r = INVALID; why = "line too long"; }
        else if (n != 6 || p)      { r = INVALID; why = "wrong field count"; }
        else {
            r = classify(f, &why);
            if (parse_time(f[1], &ts)) {
                if (have_prev && ts <= prev) {
                    timing++; r = INVALID; why = "duplicate or out-of-order time";
                } else {
                    if (have_prev) {
                        if ((ts - prev) % PERIOD_S) { timing++; r = INVALID; why = "irregular interval"; }
                        else missing = (ts - prev) / PERIOD_S - 1;
                    }
                    prev = ts; have_prev = 1;
                }
            }
        }
        gaps += missing;
        count[r]++;
        fprintf(out, "%d,%s,%s,%s,%lld\n", lineno, n ? f[0] : "", NAMES[r], why, missing);
    }
    int failed = ferror(in) | ferror(out);
    fclose(in);
    failed |= fclose(out) != 0;
    if (failed) { puts("error=io"); return 1; }
    if (!rows) { puts("error=no_samples"); return 1; }
    printf("rows=%d normal=%d alarm=%d range=%d missing=%d invalid=%d gaps=%lld timing=%lld\n",
           rows, count[0], count[1], count[2], count[3], count[4], gaps, timing);
    return 0;
}
