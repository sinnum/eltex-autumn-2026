#include <stdarg.h>
#include "calc.h"

float sum_n(int n, ...) {
    float result = 0;
    va_list nums;
    va_start(nums, n);
    for (int i = 0; i < n; i++)
        result += (float)va_arg(nums, double); /* float promoted to double */
    va_end(nums);
    return result;
}
