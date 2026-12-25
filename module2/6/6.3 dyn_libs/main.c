#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dirent.h>
#include <dlfcn.h>
#include "calc.h"

#define LIBS_DIR   "libs"
#define MAX_CALCS  32

typedef struct {
    void*        handle;
    const char* (*name_fn)(void);
    char       (*op_fn)(void);
    calc_f       func;
    const char*  name;
    char         op;
} calc_entry;

static calc_entry calcs[MAX_CALCS];
static int  calcs_cnt    = 0;
static float (*sum_n_ptr)(int, ...) = NULL;
static void* sum_n_handle = NULL;

static int ends_with(const char* s, const char* suf) {
    size_t sl = strlen(s), xl = strlen(suf);
    return xl <= sl && strcmp(s + sl - xl, suf) == 0;
}

static int load_one(const char* path) {
    void* h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!h) {
        fprintf(stderr, "dlopen %s: %s\n", path, dlerror());
        return -1;
    }

    /* пробуем как бинарную операцию */
    const char* (*name_fn)(void) = (const char*(*)(void))dlsym(h, SYM_NAME);
    char        (*op_fn)(void)   = (char(*)(void))dlsym(h, SYM_OP);
    calc_f        func           = (calc_f)dlsym(h, SYM_FUNC);

    if (name_fn && op_fn && func) {
        if (calcs_cnt >= MAX_CALCS) { dlclose(h); return -1; }
        calc_entry* e = &calcs[calcs_cnt++];
        e->handle  = h;
        e->name_fn = name_fn;
        e->op_fn   = op_fn;
        e->func    = func;
        e->name    = name_fn();
        e->op      = op_fn();
        printf("loaded: %-8s (%c)\n", e->name, e->op);
        return 0;
    }

    /* пробуем как sum_n (varargs) */
    float (*sn)(int, ...) = (float(*)(int, ...))dlsym(h, SYM_SUM_N);
    if (sn) {
        if (sum_n_ptr) { dlclose(h); return -1; } /* дубликат */
        sum_n_ptr    = sn;
        sum_n_handle = h;
        printf("loaded: sum_n    (varargs)\n");
        return 0;
    }

    dlclose(h);
    return -1;
}

static void load_all_from_dir(const char* dir) {
    DIR* d = opendir(dir);
    if (!d) { perror("opendir"); return; }
    struct dirent* ent;
    while ((ent = readdir(d)) != NULL) {
        if (!ends_with(ent->d_name, ".so")) continue;
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);
        load_one(path);
    }
    closedir(d);
}

static void cleanup(void) {
    for (int i = 0; i < calcs_cnt; i++)
        if (calcs[i].handle) dlclose(calcs[i].handle);
    if (sum_n_handle) dlclose(sum_n_handle);
}

static void print_res(float a, float b, float res, char znak) {
    printf("-----------------\n");
    printf("%g %c %g = %g\n", a, znak, b, res);
    printf("-----------------\n");
}

static void menu(void) {
    printf("\n=== CALCULATOR ===\n");
    for (int i = 0; i < calcs_cnt; i++)
        printf("%d. %s (%c)\n", i + 1, calcs[i].name, calcs[i].op);
    if (sum_n_ptr)
        printf("%d. sum_n (varargs)\n", calcs_cnt + 1);
    printf("0. exit\nchoice: ");
}

int main(void) {
    load_all_from_dir(LIBS_DIR);
    if (calcs_cnt == 0 && !sum_n_ptr) {
        fprintf(stderr, "no plugins loaded from %s/\n", LIBS_DIR);
        return 1;
    }

    int choice;
    float a, b, res;

    while (1) {
        menu();
        if (scanf("%d", &choice) != 1) {
            printf("err input.\n");
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n');

        if (choice == 0) { cleanup(); return 0; }

        if (choice >= 1 && choice <= calcs_cnt) {
            int idx = choice - 1;
            printf("input two nums: ");
            if (scanf("%f %f", &a, &b) != 2) {
                printf("err input.\n");
                while (getchar() != '\n');
                continue;
            }
            while (getchar() != '\n');

            res = calcs[idx].func(a, b);
            if (isnan(res)) printf("err: division by zero\n");
            else            print_res(a, b, res, calcs[idx].op);
        }
        else if (sum_n_ptr && choice == calcs_cnt + 1) {
            int n;
            printf("input count of numbers (2..16): ");
            if (scanf("%d", &n) != 1) {
                printf("err input.\n");
                while (getchar() != '\n');
                continue;
            }
            while (getchar() != '\n');

            if (n < 2 || n > 16) { printf("err: n must be 2..16\n"); continue; }

            float v[16];
            printf("enter %d floats: ", n);
            for (int i = 0; i < n; i++)
                if (scanf("%f", &v[i]) != 1) { printf("err input.\n"); break; }
            while (getchar() != '\n');

            switch (n) {
                case 2:  res = sum_n_ptr(2,  (double)v[0], (double)v[1]); break;
                case 3:  res = sum_n_ptr(3,  (double)v[0], (double)v[1], (double)v[2]); break;
                case 4:  res = sum_n_ptr(4,  (double)v[0], (double)v[1], (double)v[2], (double)v[3]); break;
                case 5:  res = sum_n_ptr(5,  (double)v[0], (double)v[1], (double)v[2], (double)v[3], (double)v[4]); break;
                case 6:  res = sum_n_ptr(6,  (double)v[0], (double)v[1], (double)v[2], (double)v[3], (double)v[4], (double)v[5]); break;
                default: { res = 0; for (int i = 0; i < n; i++) res += v[i]; } break;
            }
            printf("summ of numbers = %g\n", res);
        }
        else {
            printf("invalid choice\n");
        }
    }
    return 0;
}
