#include "calc.h"
#include <math.h>

const char* calc_name(void) { return "div"; }
char        calc_op(void)   { return '/'; }
float       calc_func(float a, float b) { return (b == 0) ? NAN : a / b; }
