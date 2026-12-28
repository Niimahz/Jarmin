"""Generate a synchronized replay timeline for cells left uncovered by
chain-coverage.json. The scenario closes PND sessions or disconnects them via
the timeline commands understood by the coordinated replay."""
import json
import sys
from pathlib import Path


class Scenario:
    def __init__(self):
        self.lines = []
        self.now = 100
        self.commands = 0
        self.checks = 0

    def note(self, text):
        self.lines.append(text)

    def add(self, command):
        self.lines.append('at %d %s' % (self.now, command))
        self.now += 10
        self.commands += 1

    def expect_pnd(self, state, seq, consumed, pending, capacity):
        self.add('pnd-expect %d %d %d %d %d' %
                 (state, seq, consumed, pending, capacity))
        self.checks += 1


def emit_pairs(scenario, gen, count):
    for sequence in range(1, count + 1):
        scenario.add('pnd-forward %d 36' % gen)
        scenario.add('pnd-done %d %d 36 1' % (gen, sequence))


def supported(state, capacity):
    if state == 'WAITING':
        return capacity == 6
    if state == 'READY':
        return 0 <= capacity <= 6
    if state in ('PND_OUT', 'PND_ACKED'):
        return 0 <= capacity <= 5
    if state in ('PHONE_OUT', 'CLOSED'):
        return 0 <= capacity <= 6
    return False


def emit_cell(scenario, gen, epoch, state, capacity):
    scenario.add('pnd-begin %d %d' % (gen, epoch))
    if state == 'WAITING':
        scenario.expect_pnd(1, 0, 0, 0, 6)
        return
    scenario.add('pnd-confirm %d' % gen)
    if state == 'READY':
        count = 6 - capacity
        emit_pairs(scenario, gen, count)
        scenario.expect_pnd(2, count, 0, 0, capacity)
    elif state == 'PND_OUT':
        count = 5 - capacity
        emit_pairs(scenario, gen, count)
        seq = count + 1
        scenario.add('pnd-forward %d 36' % gen)
        scenario.expect_pnd(5, seq, 0, 36, capacity)
    elif state == 'PND_ACKED':
        count = 5 - capacity
        emit_pairs(scenario, gen, count)
        seq = count + 1
        scenario.add('pnd-forward %d 36' % gen)
        scenario.add('pnd-ack %d %d 1' % (gen, seq))
        scenario.expect_pnd(7, seq, 0, 36, capacity)
    elif state == 'PHONE_OUT':
        count = 6 - capacity
        emit_pairs(scenario, gen, count)
        scenario.add('pnd-take-write %d 4' % gen)
        scenario.expect_pnd(4, count, 0, 4, capacity)
    elif state == 'CLOSED':
        count = 6 - capacity
        emit_pairs(scenario, gen, count)
        scenario.add('pnd-stop')
        scenario.expect_pnd(3, count, 0, 0, capacity)


def main(argv):
    matrix_path = Path(argv[1]) if len(argv) > 1 else Path('chain-coverage.json')
    timeline_path = (Path(argv[2]) if len(argv) > 2
                     else Path('coverage-scenario.timeline'))
    report_path = (Path(argv[3]) if len(argv) > 3
                   else Path('coverage-scenario.json'))
    matrix = json.loads(matrix_path.read_text())
    uncovered = matrix.get('uncovered', [])
    scenario = Scenario()
    selected = []
    unhandled = []
    for entry in uncovered:
        dimension = entry.get('dimension')
        cell = entry.get('cell')
        if (dimension != 'pnd_state_capacity' or
                not isinstance(cell, list) or len(cell) != 2):
            unhandled.append(entry)
            continue
        state = cell[0]
        try:
            capacity = int(cell[1])
        except (TypeError, ValueError):
            unhandled.append(entry)
            continue
        if not supported(state, capacity):
            unhandled.append(entry)
            continue
        gen = 20 + len(selected)
        epoch = 40 + len(selected)
        scenario.note('# cover pnd_state_capacity %s/%d' %
                      (state, capacity))
        emit_cell(scenario, gen, epoch, state, capacity)
        selected.append(dict(dimension=dimension, state=state,
                             capacity=capacity))

    lines = ['# Coverage-driven synchronized PND session scenario (timeline v1).']
    lines.extend(scenario.lines)
    timeline_path.write_text('\n'.join(lines) + '\n')
    report = dict(
        matrix=str(matrix_path),
        selected_cells=selected,
        unhandled_cells=unhandled,
        timeline=str(timeline_path),
        commands=scenario.commands,
        checks=scenario.checks,
        physical=False)
    report_path.write_text(json.dumps(report, indent=2))
    print('PASS generated coverage scenario: cells=%d commands=%d '
          'checks=%d to %s' %
          (len(selected), scenario.commands, scenario.checks, timeline_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
