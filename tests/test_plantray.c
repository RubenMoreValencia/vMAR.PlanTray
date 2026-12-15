#include "vmar_plantray/plantray.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static int close_to(double actual, double expected, double tolerance) {
    return fabs(actual - expected) <= tolerance;
}

static vmar_plantray_quintic_boundary make_plan(void) {
    static const double q0[2] = {0.0, 0.0};
    static const double v0[2] = {0.0, 0.0};
    static const double a0[2] = {0.0, 0.0};
    static const double q1[2] = {1.0, -0.5};
    static const double v1[2] = {0.0, 0.0};
    static const double a1[2] = {0.0, 0.0};
    return (vmar_plantray_quintic_boundary){
        .n = 2, .q0 = q0, .v0 = v0, .a0 = a0,
        .q1 = q1, .v1 = v1, .a1 = a1, .duration = 2.0
    };
}

static void test_quintic_endpoints_and_midpoint(void) {
    const vmar_plantray_quintic_boundary plan = make_plan();
    double q[2], dq[2], ddq[2], jerk[2];
    CHECK(vmar_plantray_quintic_evaluate(&plan, 0.0, q, dq, ddq, jerk) ==
          VMAR_PLANTRAY_OK);
    CHECK(close_to(q[0], 0.0, 1e-14));
    CHECK(close_to(dq[0], 0.0, 1e-14));
    CHECK(close_to(ddq[0], 0.0, 1e-14));
    CHECK(vmar_plantray_quintic_evaluate(&plan, 1.0, q, dq, ddq, jerk) ==
          VMAR_PLANTRAY_OK);
    CHECK(close_to(q[0], 0.5, 1e-14));
    CHECK(close_to(q[1], -0.25, 1e-14));
    CHECK(close_to(dq[0], 0.9375, 1e-14));
    CHECK(close_to(ddq[0], 0.0, 1e-13));
    CHECK(close_to(jerk[0], -3.75, 1e-12));
    CHECK(vmar_plantray_quintic_evaluate(&plan, 2.0, q, dq, ddq, jerk) ==
          VMAR_PLANTRAY_OK);
    CHECK(close_to(q[0], 1.0, 1e-13));
    CHECK(close_to(dq[0], 0.0, 1e-13));
    CHECK(close_to(ddq[0], 0.0, 1e-12));
}

static void test_interval_certifies_declared_limits(void) {
    const vmar_plantray_quintic_boundary plan = make_plan();
    const double qlo[2] = {-0.1, -0.6};
    const double qhi[2] = {1.1, 0.1};
    const double vmax[2] = {1.0, 1.0};
    const double amax[2] = {2.0, 2.0};
    const vmar_plantray_limits limits = {
        .q_lower = qlo, .q_upper = qhi,
        .velocity_abs_max = vmax, .acceleration_abs_max = amax
    };
    double workspace[12];
    vmar_plantray_report report;
    CHECK(vmar_plantray_quintic_check_interval(
               &plan, &limits, NULL, 0, 16, 1000,
               workspace, 12, &report) == VMAR_PLANTRAY_OK);
    CHECK(report.first_violation == VMAR_PLANTRAY_VIOLATION_NONE);
    CHECK(report.intervals_checked > 0);
    CHECK(report.subdivisions > 0);
    CHECK(report.max_abs_velocity <= 1.0);
    CHECK(report.max_abs_acceleration <= 2.0);
}

static void test_interval_reports_infeasible_and_uncertain(void) {
    const vmar_plantray_quintic_boundary plan = make_plan();
    double workspace[12];
    vmar_plantray_report report;
    const double qlo[2] = {0.6, -1.0};
    const double qhi[2] = {1.1, 0.1};
    const vmar_plantray_limits impossible = {
        .q_lower = qlo, .q_upper = qhi,
        .velocity_abs_max = NULL, .acceleration_abs_max = NULL
    };
    CHECK(vmar_plantray_quintic_check_interval(
               &plan, &impossible, NULL, 0, 8, 100,
               workspace, 12, &report) == VMAR_PLANTRAY_ERR_INFEASIBLE);
    CHECK(report.first_violation == VMAR_PLANTRAY_VIOLATION_POSITION);
    CHECK(report.violation_time >= 0.0 && report.violation_time <= 2.0);

    const double tight_lo[2] = {0.0, -0.5};
    const double tight_hi[2] = {1.0, 0.0};
    const vmar_plantray_limits tight = {
        .q_lower = tight_lo, .q_upper = tight_hi,
        .velocity_abs_max = NULL, .acceleration_abs_max = NULL
    };
    CHECK(vmar_plantray_quintic_check_interval(
               &plan, &tight, NULL, 0, 1, 100,
               workspace, 12, &report) == VMAR_PLANTRAY_ERR_UNCERTAIN);
    CHECK(report.first_violation == VMAR_PLANTRAY_VIOLATION_UNCERTAIN);
    CHECK(report.unresolved_time_end > report.unresolved_time_start);
}

static void test_interval_finds_coordinate_box(void) {
    const vmar_plantray_quintic_boundary plan = make_plan();
    const double boxlo[2] = {0.45, -0.3};
    const double boxhi[2] = {0.55, -0.2};
    const vmar_plantray_box obstacle = {.lower = boxlo, .upper = boxhi};
    double workspace[12];
    vmar_plantray_report report;
    CHECK(vmar_plantray_quintic_check_interval(
               &plan, NULL, &obstacle, 1, 16, 1000,
               workspace, 12, &report) == VMAR_PLANTRAY_ERR_INFEASIBLE);
    CHECK(report.first_violation == VMAR_PLANTRAY_VIOLATION_OBSTACLE);
    CHECK(report.obstacle_index == 0);
}

int main(void) {
    test_quintic_endpoints_and_midpoint();
    test_interval_certifies_declared_limits();
    test_interval_reports_infeasible_and_uncertain();
    test_interval_finds_coordinate_box();
    puts("vMAR.PlanTray native contract checks PASS");
    return 0;
}
