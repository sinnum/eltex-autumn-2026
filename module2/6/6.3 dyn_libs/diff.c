#include "calc.h"

const char* calc_name(void) { return "diff"; }
char        calc_op(void)   { return '-'; }
float       calc_func(float a, float b) { return a - b; }
