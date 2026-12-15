#include "vmar_plantray/plantray.h"

#include <stddef.h>

void vmar_plantray_r_evaluate(
    int *status, int *n,
    double *q0, double *v0, double *a0,
    double *q1, double *v1, double *a1,
    double *duration, double *time,
    double *q, double *dq, double *ddq, double *jerk) {
    if (status == NULL || n == NULL || *n <= 0 || duration == NULL ||
        time == NULL) {
        if (status != NULL) *status = VMAR_PLANTRAY_ERR_ARGUMENT;
        return;
    }
    const vmar_plantray_quintic_boundary boundary = {
        .n = (size_t)*n, .q0 = q0, .v0 = v0, .a0 = a0,
        .q1 = q1, .v1 = v1, .a1 = a1, .duration = *duration
    };
    *status = (int)vmar_plantray_quintic_evaluate(
        &boundary, *time, q, dq, ddq, jerk);
}

void vmar_plantray_r_interval_check(
    int *status, int *n,
    double *q0, double *v0, double *a0,
    double *q1, double *v1, double *a1, double *duration,
    double *q_lower, double *q_upper,
    double *velocity_abs_max, double *acceleration_abs_max,
    int *max_depth, int *max_intervals,
    double *workspace, double *result) {
    if (status == NULL || n == NULL || *n <= 0 || duration == NULL ||
        max_depth == NULL || max_intervals == NULL || result == NULL) {
        if (status != NULL) *status = VMAR_PLANTRAY_ERR_ARGUMENT;
        return;
    }
    const size_t dimension = (size_t)*n;
    const vmar_plantray_quintic_boundary boundary = {
        .n = dimension, .q0 = q0, .v0 = v0, .a0 = a0,
        .q1 = q1, .v1 = v1, .a1 = a1, .duration = *duration
    };
    const vmar_plantray_limits limits = {
        .q_lower = q_lower, .q_upper = q_upper,
        .velocity_abs_max = velocity_abs_max,
        .acceleration_abs_max = acceleration_abs_max
    };
    vmar_plantray_report report = {0};
    size_t workspace_doubles = 0;
    const vmar_plantray_status size_status =
        vmar_plantray_interval_workspace_required(dimension,
                                                 &workspace_doubles);
    if (size_status != VMAR_PLANTRAY_OK) {
        *status = (int)size_status;
        return;
    }
    const vmar_plantray_status call_status =
        vmar_plantray_quintic_check_interval(
            &boundary, &limits, NULL, 0,
            *max_depth > 0 ? (size_t)*max_depth : 0,
            *max_intervals > 0 ? (size_t)*max_intervals : 0,
            workspace, workspace_doubles, &report);
    *status = (int)call_status;
    result[0] = (double)report.first_violation;
    result[1] = (double)report.intervals_checked;
    result[2] = (double)report.subdivisions;
    result[3] = report.violation_time;
    result[4] = report.max_abs_position;
    result[5] = report.max_abs_velocity;
    result[6] = report.max_abs_acceleration;
    result[7] = report.unresolved_time_start;
    result[8] = report.unresolved_time_end;
}
