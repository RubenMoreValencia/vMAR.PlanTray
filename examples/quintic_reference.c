#include "vmar_plantray/plantray.h"

#include <stdio.h>

int main(void) {
    const double q0[2] = {0.0, 0.0};
    const double v0[2] = {0.0, 0.0};
    const double a0[2] = {0.0, 0.0};
    const double q1[2] = {1.0, -0.5};
    const double v1[2] = {0.0, 0.0};
    const double a1[2] = {0.0, 0.0};
    const vmar_plantray_quintic_boundary plan = {
        .n = 2, .q0 = q0, .v0 = v0, .a0 = a0,
        .q1 = q1, .v1 = v1, .a1 = a1, .duration = 2.0
    };
    const double q_lower[2] = {-0.1, -0.6};
    const double q_upper[2] = {1.1, 0.1};
    const double vmax[2] = {1.0, 1.0};
    const double amax[2] = {2.0, 2.0};
    const vmar_plantray_limits limits = {
        .q_lower = q_lower, .q_upper = q_upper,
        .velocity_abs_max = vmax, .acceleration_abs_max = amax
    };
    double workspace[8];
    vmar_plantray_report report;
    double interval_workspace[12];
    const vmar_plantray_status interval_status =
        vmar_plantray_quintic_check_interval(
            &plan, &limits, NULL, 0, 16, 1000,
            interval_workspace, 12, &report);
    if (interval_status != VMAR_PLANTRAY_OK) {
        fprintf(stderr, "PlanTray interval check: %s; t=[%.9g, %.9g]\n",
                vmar_plantray_status_string(interval_status),
                report.unresolved_time_start, report.unresolved_time_end);
        return 1;
    }
    printf("continuous interval check certified; intervals=%zu, "
           "subdivisions=%zu\n", report.intervals_checked,
           report.subdivisions);

    const vmar_plantray_status status = vmar_plantray_quintic_check_sampled(
        &plan, &limits, NULL, 0, 101, workspace, 8, &report);
    if (status != VMAR_PLANTRAY_OK) {
        fprintf(stderr, "PlanTray: %s at sample %zu, coordinate %zu\n",
                vmar_plantray_status_string(status), report.sample_index,
                report.coordinate_index);
        return 1;
    }

    double q[2], dq[2], ddq[2], jerk[2];
    if (vmar_plantray_quintic_evaluate(&plan, 1.0, q, dq, ddq, jerk) !=
        VMAR_PLANTRAY_OK) return 2;
    printf("sampled reference feasible; t=1 q=[%.6f, %.6f], "
           "dq=[%.6f, %.6f], samples=%zu\n",
           q[0], q[1], dq[0], dq[1], report.samples_checked);
    return 0;
}
