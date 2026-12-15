#include <vmar_plantray/plantray.h>

#include <math.h>
#include <stdio.h>

int main(void) {
    const double q0[2] = {0.0, 0.0};
    const double v0[2] = {0.0, 0.0};
    const double a0[2] = {0.0, 0.0};
    const double q1[2] = {1.0, -0.5};
    const double v1[2] = {0.0, 0.0};
    const double a1[2] = {0.0, 0.0};
    const vmar_plantray_quintic_boundary boundary = {
        .n = 2, .q0 = q0, .v0 = v0, .a0 = a0,
        .q1 = q1, .v1 = v1, .a1 = a1, .duration = 2.0
    };
    double q[2], dq[2], ddq[2], jerk[2];
    const vmar_plantray_status status = vmar_plantray_quintic_evaluate(
        &boundary, 1.0, q, dq, ddq, jerk);
    if (status != VMAR_PLANTRAY_OK || fabs(q[0] - 0.5) > 1e-12 ||
        fabs(dq[0] - 0.9375) > 1e-12) {
        fprintf(stderr, "installed PlanTray API consumer failed: %s\n",
                vmar_plantray_status_string(status));
        return 1;
    }
    printf("installed PlanTray consumer PASS; q=[%.6f, %.6f], "
           "dq=[%.6f, %.6f]\n", q[0], q[1], dq[0], dq[1]);
    return 0;
}
