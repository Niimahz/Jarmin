#!/bin/sh
set -eu
test "$#" = 2
export JR_CPU0=50.01.01
export JR_UART_PROFILE=stock
sh build_radio.sh
sh build_pnd407.sh
sh build.sh
sh test-host.sh
python -B test/verify_dispatch.py "$1" "$2"
python -B test/capture_events.py "$1" "$2"
python -B test/lost_event.py "$1" "$2"
python -B test/mail407.py "$1" "$2"
python -B test/mail_wait.py "$1" "$2"
python -B test/mail_timer.py "$1" "$2"
python -B test/late_result.py "$1" "$2"
python -B test/bulk_timeout.py "$1" "$2"
python -B test/probe_task.py "$1" "$2"
python -B test/pipe_events.py "$1" "$2"
python -B test/oem_irq.py "$1" "$2"
python -B test/ring.py "$1" "$2"
python -B test/pnd_scif.py "$1" "$2"
python -B test/pnd_link407.py "$1" "$2"
python -B test/hub407.py "$1" "$2"
python -B test/shared407.py "$1" "$2"
python -B test/register407.py "$1" "$2"
python -B test/retire407.py "$1" "$2"
python -B test/producer407.py "$1" "$2"
python -B test/heap407.py "$1" "$2"
python -B test/event_rx407.py "$1" "$2"
python -B test/ack407.py "$1" "$2"
python -B test/pnd_queue407.py "$1" "$2"
python -B test/verify_scheduler407.py
python -B test/garmin_rx.py "$1" "$2"
python -B test/garmin_tx.py "$1" "$2"
python -B test/state407.py "$1" "$2"
python -B test/uart407.py "$1" "$2"
JR_CPU0=50.00.07 python -B test/arm_chain.py "$1" "$2"
python -B test/arm_chain.py "$1" "$2"
python -B test/compare_chain.py
JR_CPU0=50.00.07 python -B test/line_rate.py "$1" "$2"
python -B test/line_rate.py "$1" "$2"
JR_CPU0=50.00.07 JR_UART_PROFILE=candidate python -B test/arm_chain.py "$1" "$2"
JR_UART_PROFILE=candidate python -B test/arm_chain.py "$1" "$2"
python -B test/link_budget.py
python -B test/recovery_media.py "$1" "$2"
python -B test/native_pipes.py "$1" "$2"
python -B test/compare_dispatch.py "$2"
python -B test/stock_return.py "$2"
python -B test/capture_enum_fallback.py "$2"

