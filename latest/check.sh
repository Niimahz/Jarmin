#!/bin/sh
set -eu
test "$#" = 2
export JR_CPU0="${JR_CPU0:-50.00.07}"
export JR_UART_PROFILE=stock
timings=chain-timings.json
rm -f "$timings"
stage_now() { python -B test/stage_timer.py now; }
stage_record() { python -B test/stage_timer.py record "$timings" "$1" "$2" "$3" "${4:-0}"; }
run_stage() {
    name=$1
    shift
    start=$(stage_now)
    status=0
    "$@" || status=$?
    end=$(stage_now)
    stage_record "$name" "$start" "$end" "$status"
    return "$status"
}
run_stage build_radio sh build_radio.sh
run_stage build_pnd407 sh build_pnd407.sh
run_stage build sh build.sh
run_stage entry407 python -B test/verify_entry407.py receiver-407-usb.LAB.elf receiver-407-usb.LAB.map
run_stage build_arm_replay sh build_arm_replay.sh
run_stage test_host sh test-host.sh
run_stage replay_all_arm python -B test/replay_all_arm.py "$1" "$2" chain-arm-aggregate.json
run_stage verify_dispatch python -B test/verify_dispatch.py "$1" "$2"
run_stage capture_events python -B test/capture_events.py "$1" "$2"
run_stage lost_event python -B test/lost_event.py "$1" "$2"
run_stage mail407 python -B test/mail407.py "$1" "$2"
run_stage mail_wait python -B test/mail_wait.py "$1" "$2"
run_stage mail_timer python -B test/mail_timer.py "$1" "$2"
run_stage late_result python -B test/late_result.py "$1" "$2"
run_stage bulk_timeout python -B test/bulk_timeout.py "$1" "$2"
run_stage probe_task python -B test/probe_task.py "$1" "$2"
run_stage pipe_events python -B test/pipe_events.py "$1" "$2"
run_stage oem_irq python -B test/oem_irq.py "$1" "$2"
run_stage ring python -B test/ring.py "$1" "$2"
run_stage pnd_scif python -B test/pnd_scif.py "$1" "$2"
run_stage pnd_link407 python -B test/pnd_link407.py "$1" "$2"
run_stage hub407 python -B test/hub407.py "$1" "$2"
run_stage shared407 python -B test/shared407.py "$1" "$2"
run_stage register407 python -B test/register407.py "$1" "$2"
run_stage retire407 python -B test/retire407.py "$1" "$2"
run_stage producer407 python -B test/producer407.py "$1" "$2"
run_stage heap407 python -B test/heap407.py "$1" "$2"
run_stage event_rx407 python -B test/event_rx407.py "$1" "$2"
run_stage ack407 python -B test/ack407.py "$1" "$2"
run_stage pnd_queue407 python -B test/pnd_queue407.py "$1" "$2"
run_stage verify_scheduler407 python -B test/verify_scheduler407.py
run_stage garmin_rx python -B test/garmin_rx.py "$1" "$2"
run_stage garmin_tx python -B test/garmin_tx.py "$1" "$2"
run_stage state407 python -B test/state407.py "$1" "$2"
run_stage uart407 python -B test/uart407.py "$1" "$2"
run_stage arm_chain_50_00_07 env JR_CPU0=50.00.07 python -B test/arm_chain.py "$1" "$2"
run_stage arm_chain_50_01_01 env JR_CPU0=50.01.01 python -B test/arm_chain.py "$1" "$2"
run_stage start407_real python -B test/start407_real.py "$1" "$2"
run_stage start407_faults python -B test/start407_faults.py "$1" "$2"
run_stage compare_start407 python -B test/compare_start407.py "$1" "$2"
run_stage compare_chain python -B test/compare_chain.py
run_stage line_rate_50_00_07 env JR_CPU0=50.00.07 python -B test/line_rate.py "$1" "$2"
run_stage line_rate_50_01_01 env JR_CPU0=50.01.01 python -B test/line_rate.py "$1" "$2"
run_stage arm_chain_50_00_07_candidate env JR_CPU0=50.00.07 JR_UART_PROFILE=candidate python -B test/arm_chain.py "$1" "$2"
run_stage arm_chain_50_01_01_candidate env JR_CPU0=50.01.01 JR_UART_PROFILE=candidate python -B test/arm_chain.py "$1" "$2"
run_stage link_budget python -B test/link_budget.py
run_stage recovery_media python -B test/recovery_media.py "$1" "$2"
run_stage native_pipes python -B test/native_pipes.py "$1" "$2"
run_stage compare_dispatch python -B test/compare_dispatch.py "$2"
run_stage stock_return python -B test/stock_return.py "$2"
run_stage capture_enum_fallback python -B test/capture_enum_fallback.py "$2"
schema_status=0
run_stage report_schema python -B test/report_schema_validate.py --output report-schema-check.json || schema_status=$?
gate_status=0
python -B test/junit_report.py || gate_status=$?
python -B test/chain_html_report.py
python -B test/chain_package.py
if [ "$schema_status" -ne 0 ] && [ "$gate_status" -eq 0 ]; then
    gate_status=$schema_status
fi
exit "$gate_status"

