"""Validate the synchronized front/PND timeline format before replay.

The validator checks the version header, monotonic millisecond timestamps,
known commands and each command's argument count/values. Errors carry the
1-based source line number and a reason, and can be written as JSON.
"""
import json
import re
import sys
from pathlib import Path

SUPPORTED_VERSION = 1
ROUTES = ('WAIT', 'STOCK', 'NEGOTIATE', 'AUTH', 'CARPLAY')
FAULT_KINDS = ('probe-error', 'auth-reject', 'disconnect', 'ack-late',
               'ack-none')
HEADER_RE = re.compile(r'\b(?:replay|timeline)\s+v(\d+)\b')
UINT_RE = re.compile(r'0[xX][0-9a-fA-F]+|0[0-7]*|[1-9][0-9]*')
HEX_RE = re.compile(r'(?:[0-9a-fA-F]{2})+')


def parse_uint(token):
    if not UINT_RE.fullmatch(token):
        return None
    try:
        if token.lower().startswith('0x'):
            value = int(token, 16)
        elif len(token) > 1 and token[0] == '0':
            value = int(token, 8)
        else:
            value = int(token, 10)
    except ValueError:
        return None
    return value if 0 <= value <= 0xffffffff else None


def parse_int(token):
    if not token:
        return None
    sign = 1
    if token[0] in '+-':
        if token[0] == '-':
            sign = -1
        token = token[1:]
    value = parse_uint(token)
    if value is None:
        return None
    value *= sign
    return value if -0x80000000 <= value <= 0x7fffffff else None


def _arg_count(args, expected, name):
    if len(args) != expected:
        return f'{name} expects {expected} argument(s), got {len(args)}'
    return None


def _uint_arg(token, name):
    value = parse_uint(token)
    if value is None:
        return None, f'invalid unsigned argument for {name}: {token}'
    return value, None


def _int_arg(token, name):
    value = parse_int(token)
    if value is None:
        return None, f'invalid integer argument for {name}: {token}'
    return value, None


def _validate_command(cmd, args):
    """Return an error reason for the command or None when valid."""
    if cmd in ('button', 'return'):
        return _arg_count(args, 0, cmd)
    if cmd == 'packet':
        if len(args) != 2:
            return f'packet expects 2 arguments, got {len(args)}'
        kind, payload = args
        if kind not in ('probe', 'desc'):
            return f'unknown packet kind: {kind}'
        if not HEX_RE.fullmatch(payload):
            return f'invalid hex payload for packet {kind}'
        length = len(payload) // 2
        if kind == 'desc' and length != 18:
            return 'desc packet must be 18 bytes'
        if kind == 'probe' and length > 64:
            return 'probe packet exceeds 64 bytes'
        return None
    if cmd == 'key':
        error = _arg_count(args, 1, cmd)
        if error:
            return error
        _, error = _uint_arg(args[0], 'key')
        return error
    if cmd in ('service', 'auth'):
        error = _arg_count(args, 1, cmd)
        if error:
            return error
        if args[0] not in ('ok', 'fail'):
            return f'invalid {cmd} result: {args[0]}'
        return None
    if cmd == 'expect':
        error = _arg_count(args, 1, cmd)
        if error:
            return error
        if args[0] not in ROUTES:
            return f'invalid expected route: {args[0]}'
        return None
    if cmd == 'pnd-begin':
        error = _arg_count(args, 2, cmd)
        if error:
            return error
        gen, error = _uint_arg(args[0], 'generation')
        if error:
            return error
        epoch, error = _uint_arg(args[1], 'epoch')
        if error:
            return error
        if not gen or not epoch:
            return 'pnd-begin generation and epoch must be nonzero'
        return None
    if cmd == 'pnd-confirm':
        error = _arg_count(args, 1, cmd)
        if error:
            return error
        gen, error = _uint_arg(args[0], 'generation')
        if error:
            return error
        if not gen:
            return 'pnd-confirm generation must be nonzero'
        return None
    if cmd == 'pnd-forward':
        error = _arg_count(args, 2, cmd)
        if error:
            return error
        gen, error = _uint_arg(args[0], 'generation')
        if error:
            return error
        if not gen:
            return 'pnd-forward generation must be nonzero'
        _, error = _int_arg(args[1], 'expected result')
        return error
    if cmd == 'pnd-done':
        error = _arg_count(args, 4, cmd)
        if error:
            return error
        for token, name in zip(args, ('generation', 'sequence', 'bytes',
                                      'drained')):
            if name == 'drained':
                _, error = _int_arg(token, name)
            else:
                _, error = _uint_arg(token, name)
            if error:
                return error
        return None
    if cmd == 'pnd-ack':
        error = _arg_count(args, 3, cmd)
        if error:
            return error
        _, error = _uint_arg(args[0], 'generation')
        if error:
            return error
        _, error = _uint_arg(args[1], 'done')
        if error:
            return error
        _, error = _int_arg(args[2], 'expected result')
        return error
    if cmd == 'pnd-take-write':
        error = _arg_count(args, 2, cmd)
        if error:
            return error
        gen, error = _uint_arg(args[0], 'generation')
        if error:
            return error
        if not gen:
            return 'pnd-take-write generation must be nonzero'
        size, error = _uint_arg(args[1], 'bytes')
        if error:
            return error
        if not size or size > 512:
            return 'pnd-take-write bytes must be between 1 and 512'
        return None
    if cmd == 'pnd-stop':
        return _arg_count(args, 0, cmd)
    if cmd == 'pnd-expect':
        error = _arg_count(args, 5, cmd)
        if error:
            return error
        for token, name in zip(args, ('state', 'sequence', 'consumed',
                                      'pending', 'capacity')):
            _, error = _uint_arg(token, name)
            if error:
                return error
        return None
    if cmd == 'fault':
        if not args:
            return 'fault expects a kind'
        kind = args[0]
        if kind not in FAULT_KINDS:
            return f'unknown fault kind: {kind}'
        rest = args[1:]
        if kind in ('probe-error', 'auth-reject', 'disconnect'):
            return _arg_count(rest, 0, f'fault {kind}')
        error = _arg_count(rest, 2, f'fault {kind}')
        if error:
            return error
        gen, error = _uint_arg(rest[0], 'generation')
        if error:
            return error
        if not gen:
            return f'fault {kind} generation must be nonzero'
        _, error = _uint_arg(rest[1], 'done')
        return error
    return f'unknown command: {cmd}'


def validate_text(text, name=None):
    errors = []
    lines = text.splitlines()
    version = None
    header_line = None
    first_nonempty = None
    for number, line in enumerate(lines, 1):
        if line.strip():
            first_nonempty = (number, line)
            break
    if first_nonempty is None:
        errors.append(dict(line=1, reason='missing timeline version header'))
    else:
        number, line = first_nonempty
        if not line.lstrip().startswith('#'):
            errors.append(dict(line=number,
                               reason='missing timeline version header'))
        else:
            match = HEADER_RE.search(line)
            if not match:
                errors.append(dict(line=number,
                                   reason='missing timeline version header'))
            else:
                header_line = number
                version = int(match.group(1))
                if version != SUPPORTED_VERSION:
                    errors.append(dict(
                        line=number,
                        reason=f'unsupported timeline version v{version}'))

    last_time = None
    commands = 0
    for number, line in enumerate(lines, 1):
        stripped = line.strip()
        if not stripped or line.lstrip().startswith('#'):
            continue
        commands += 1
        token = stripped.split()
        if token[0] != 'at':
            errors.append(dict(line=number,
                               reason="expected 'at <ms> <command>'"))
            continue
        if len(token) < 3:
            errors.append(dict(line=number,
                               reason='missing timestamp or command'))
            continue
        time_ms = parse_uint(token[1])
        if time_ms is None:
            errors.append(dict(
                line=number, reason=f'invalid timestamp: {token[1]}'))
            continue
        if last_time is not None and time_ms < last_time:
            errors.append(dict(
                line=number,
                reason=f'time decreases from {last_time} to {time_ms}'))
            last_time = time_ms
            continue
        last_time = time_ms
        reason = _validate_command(token[2], token[3:])
        if reason:
            errors.append(dict(line=number, reason=reason))

    return dict(
        file=str(name) if name is not None else None,
        valid=not errors,
        version=version,
        header_line=header_line,
        lines=len(lines),
        commands=commands,
        error_count=len(errors),
        errors=errors,
        physical=False,
    )


def validate_file(path):
    path = Path(path)
    try:
        text = path.read_text(encoding='utf-8')
    except OSError as error:
        return dict(
            file=str(path),
            valid=False,
            version=None,
            header_line=None,
            lines=0,
            commands=0,
            error_count=1,
            errors=[dict(line=0, reason=f'cannot read timeline: {error}')],
            physical=False,
        )
    except UnicodeDecodeError as error:
        return dict(
            file=str(path),
            valid=False,
            version=None,
            header_line=None,
            lines=0,
            commands=0,
            error_count=1,
            errors=[dict(line=0,
                         reason=f'invalid timeline encoding: {error}')],
            physical=False,
        )
    return validate_text(text, path)


def main(argv):
    if len(argv) not in (2, 3):
        print('usage: timeline_validate.py <input.timeline> [output.json]',
              file=sys.stderr)
        return 2
    report = validate_file(argv[1])
    output = json.dumps(report, indent=2)
    if len(argv) == 3:
        try:
            Path(argv[2]).write_text(output)
        except OSError as error:
            print(f'cannot write {argv[2]}: {error}', file=sys.stderr)
            return 2
    else:
        print(output)
    if not report['valid']:
        for error in report['errors']:
            print(f"line {error['line']}: {error['reason']}", file=sys.stderr)
    return 0 if report['valid'] else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
