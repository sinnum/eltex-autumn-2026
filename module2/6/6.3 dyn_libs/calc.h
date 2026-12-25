#ifndef CALC_H
#define CALC_H

typedef float (*calc_f)(float, float);

/* символы, которые должны экспортировать плагины */
#define SYM_NAME  "calc_name"
#define SYM_OP    "calc_op"
#define SYM_FUNC  "calc_func"
#define SYM_SUM_N "sum_n"

#endif
