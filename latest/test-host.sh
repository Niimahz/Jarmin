#!/bin/sh
set -eu
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
rm -f coverage-scenario.timeline coverage-scenario-replay.json coverage-scenario.json coverage-scenario-validation.json budget-config-test.json long-cycle.json
cc -std=c11 -Wall -Wextra -Werror -Iusb usb/dual_role.c usb/radio_decode.c radio/snapshot.c test/test_dual_role.c -o "$build/dual"
cc -std=c11 -Wall -Wextra -Werror -Iusb usb/radio_io.c usb/r8_role.c usb/ep0_descriptor.c radio/radio_io_dispatch.c test/radio_io_test.c -o "$build/io"
cc -std=c11 -Wall -Wextra -Werror -Iusb -c usb/radio_receive.c -o "$build/receive.o"
cc -std=c11 -Wall -Wextra -Werror -Iusb -c usb/radio_io_app.c -o "$build/app.o"
"$build/dual"
"$build/io"
cc -std=c11 -Wall -Wextra -Werror -Iusb usb/r8_role.c usb/ep0_descriptor.c usb/radio_io.c radio/radio_io_dispatch.c test/r8.c -o "$build/r8"
"$build/r8"
cc -std=c11 -Wall -Wextra -Werror -Iusb usb/ep0_descriptor.c test/descriptor.c -o "$build/descriptor"
"$build/descriptor"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/snapshot.c usb/radio_decode.c usb/dual_role.c usb/wired_worker.c test/wired_events.c -o "$build/events"
"$build/events"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/early_usb.c -o "$build/early"
"$build/early"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/pnd_profile.c radio/front_bind.c radio/early_usb.c radio/snapshot.c radio/radio_io_dispatch.c usb/radio_decode.c usb/front_probe.c usb/radio_io.c usb/r8_role.c usb/ep0_descriptor.c usb/usb_probe.c usb/usb_session.c test/front_bind.c -o "$build/bind"
"$build/bind"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/dma.c radio/oem_irq.c radio/front_bind.c radio/early_usb.c radio/snapshot.c radio/pnd_profile.c usb/usb_probe.c -o "$build/dma"
"$build/dma"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/pipe_bind.c radio/pipe_bind.c radio/oem_irq.c radio/pnd_profile.c usb/usb_probe.c -o "$build/pipe_bind"
"$build/pipe_bind"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/bulk_faults.c radio/bulk.c -o "$build/bulk"
"$build/bulk"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/assembly.c radio/assembly.c usb/garmin_tx.c usb/garmin_rx.c -o "$build/assembly"
"$build/assembly"
cc -std=c11 -Wall -Wextra -Werror -pthread -Iusb radio/pnd_manager.c radio/pnd_claim.c test/claim_threads.c -o "$build/claim"
"$build/claim"
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c test/ack_pending.c -o "$build/ack_pending"
"$build/ack_pending"
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c radio/early_usb.c radio/snapshot.c test/disconnect_pending.c -o "$build/disconnect_pending"
"$build/disconnect_pending"
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c test/multi_generation.c -o "$build/multi_generation"
"$build/multi_generation"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/rear_camera.c -o "$build/rear_camera"
"$build/rear_camera"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/snapshot.c usb/radio_decode.c test/replay_front.c -o "$build/replay_front"
"$build/replay_front" test/front-session.replay
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/record_front.c -o "$build/record_front"
"$build/record_front" "$build/front-recorded.replay"
"$build/replay_front" "$build/front-recorded.replay"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/front_report.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/report_front.c -o "$build/report_front"
"$build/report_front" front-routes.json
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio test/bridge407.c usb/bridge407.c -o "$build/bridge407"
"$build/bridge407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/r8_board.c usb/r8_board.c usb/r8_role.c usb/ep0_descriptor.c -o "$build/r8_board"
"$build/r8_board"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/r8_usb407.c usb/r8_usb407.c usb/r8_board.c usb/r8_role.c usb/ep0_descriptor.c -o "$build/r8_usb407"
"$build/r8_usb407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/boot407.c usb/boot407.c -o "$build/boot407"
"$build/boot407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/provider407.c usb/provider407.c usb/boot407.c -o "$build/provider407"
"$build/provider407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/net407.c usb/net407.c -o "$build/net407"
"$build/net407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/ncm407.c usb/ncm407.c usb/net407.c -o "$build/ncm407"
"$build/ncm407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/install407.c usb/install407.c -o "$build/install407"
"$build/install407"
python -B test/install_package407.py
python -B test/rhb_e2e_test.py
cc -std=c11 -Wall -Wextra -Werror -Iusb test/identity407.c usb/identity407.c -o "$build/identity407"
"$build/identity407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/apple_auth407.c usb/apple_auth407.c usb/identity407.c -o "$build/apple_auth407"
"$build/apple_auth407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/display407.c usb/display407.c -o "$build/display407"
"$build/display407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/display_backend407.c usb/display_backend407.c usb/display407.c -o "$build/display_backend407"
"$build/display_backend407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/media407.c usb/media407.c -o "$build/media407"
"$build/media407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/audio_backend407.c usb/audio_backend407.c usb/media407.c usb/oem407.c -o "$build/audio_backend407"
"$build/audio_backend407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/oem407.c usb/oem407.c -o "$build/oem407"
"$build/oem407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/assembly407.c usb/assembly407.c usb/boot407.c usb/bridge407.c usb/display407.c usb/media407.c usb/oem407.c usb/net407.c usb/identity407.c usb/apple_auth407.c usb/button407.c usb/settings407.c usb/calibration407.c usb/backup407.c usb/thermal407.c usb/usbguard407.c usb/r8_board.c usb/volkey407.c usb/selftest407.c usb/eventlog407.c usb/eventlogusb407.c usb/eventlogscreen407.c usb/statusscreen407.c usb/idle407.c usb/autobackup407.c usb/backupscreen407.c -o "$build/assembly407"
"$build/assembly407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/button407.c usb/button407.c -o "$build/button407"
"$build/button407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/volkey407.c usb/volkey407.c -o "$build/volkey407"
"$build/volkey407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/settings407.c usb/settings407.c usb/display407.c usb/media407.c -o "$build/settings407"
"$build/settings407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/calibration407.c usb/calibration407.c -o "$build/calibration407"
"$build/calibration407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/selftest407.c usb/selftest407.c -o "$build/selftest407"
"$build/selftest407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/eventlog407.c usb/eventlog407.c -o "$build/eventlog407"
"$build/eventlog407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/eventlogusb407.c usb/eventlogusb407.c usb/eventlog407.c -o "$build/eventlogusb407"
"$build/eventlogusb407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/eventlogscreen407.c usb/eventlogscreen407.c -o "$build/eventlogscreen407"
"$build/eventlogscreen407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/statusscreen407.c usb/statusscreen407.c -o "$build/statusscreen407"
"$build/statusscreen407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/idle407.c usb/idle407.c -o "$build/idle407"
"$build/idle407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/autobackup407.c usb/autobackup407.c -o "$build/autobackup407"
"$build/autobackup407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/backupscreen407.c usb/backupscreen407.c -o "$build/backupscreen407"
"$build/backupscreen407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/backup407.c usb/backup407.c usb/settings407.c usb/display407.c usb/media407.c -o "$build/backup407"
"$build/backup407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/thermal407.c usb/thermal407.c -o "$build/thermal407"
"$build/thermal407"
cc -std=c11 -Wall -Wextra -Werror -Iusb test/usbguard407.c usb/usbguard407.c usb/r8_board.c -o "$build/usbguard407"
"$build/usbguard407"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/front_bind.c radio/pnd_profile.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c usb/usb_probe.c test/front_recovery.c -o "$build/front_recovery"
"$build/front_recovery"
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/front_audio.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/front_audio.c -o "$build/front_audio"
"$build/front_audio" front-audio.json
cc -std=c11 -Wall -Wextra -Werror radio/uart_timing.c test/uart_timing.c -o "$build/uart_timing"
"$build/uart_timing" uart-latency.json
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/front_bluetooth.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/front_bluetooth.c -o "$build/front_bluetooth"
"$build/front_bluetooth"
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/early_usb.c radio/chain_health.c radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/chain_health.c -o "$build/chain_health"
"$build/chain_health" chain-health.json
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/early_usb.c radio/chain_health.c radio/chain_recover.c radio/front_bind.c radio/pnd_profile.c radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c usb/usb_probe.c test/chain_recover.c -o "$build/chain_recover"
"$build/chain_recover" chain-recovery.json
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/early_usb.c radio/front_bind.c radio/pnd_profile.c radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c usb/usb_probe.c usb/usb_session.c test/long_cycle.c -o "$build/long_cycle"
"$build/long_cycle" long-cycle.json
cc -std=c11 -Wall -Wextra -Werror -Iusb radio/early_usb.c radio/front_audio.c radio/front_audio_stream.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c test/front_audio_stream.c -o "$build/front_audio_stream"
"$build/front_audio_stream" audio-stream.json
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c radio/pnd_timing.c test/pnd_timing.c -o "$build/pnd_timing"
"$build/pnd_timing" pnd-timing.json
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/early_usb.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c test/record_chain.c -o "$build/record_chain"
"$build/record_chain" chain-recorded.timeline
python -B test/timeline_validation_test.py
python -B test/budget_config_test.py
python -B test/timeline_validate.py chain-recorded.timeline chain-recorded-validation.json
cc -std=c11 -Wall -Wextra -Werror -Iusb -Iradio radio/early_usb.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c radio/oem_irq.c test/replay_chain.c -o "$build/replay_chain"
"$build/replay_chain" chain-recorded.timeline chain-recorded-replay.json
"$build/replay_chain" test/chain-session.timeline chain-replay.json
python -B test/chain_coverage.py
python -B test/coverage_scenario.py
python -B test/timeline_validate.py coverage-scenario.timeline coverage-scenario-validation.json
"$build/replay_chain" coverage-scenario.timeline coverage-scenario-replay.json --generic
python -B test/chain_coverage.py

