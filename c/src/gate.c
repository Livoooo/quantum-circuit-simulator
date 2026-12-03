#include "../include/statevector.h"
#include <math.h>

static const gate1 GATE_X = {0, 1,
                             1, 0};

static const gate1 GATE_Z = {1, 0,
                             0, -1};


sv_status sv_x(statevector *sv, int target)
{
    return sv_apply_1q(sv, GATE_X, target);
}

sv_status sv_z(statevector *sv, int target)
{
    return sv_apply_1q(sv, GATE_Z, target);
}

sv_status sv_h(statevector *sv, int target)
{
    const double s = 1.0 / sqrt(2.0);
    const gate1 h = {s, s,
                     s, -s};
    return sv_apply_1q(sv, h, target);
}