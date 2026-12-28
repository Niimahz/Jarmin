"""Unified command line entry for the chain report package tools.

Runs the report comparison, trend, delta, delta application, package restore
and package build commands behind one interface with shared --output and
key/trust-store options, and reports each command's output and errors in one
consistent format."""
import io
import sys
from contextlib import redirect_stderr, redirect_stdout

USAGE = (
    'usage: report_tool.py <command> [args...] '
    '[--output PATH] [--key KEYFILE] [--trust-store STORE]\n'
    'commands:\n'
    '  compare <first.zip> <second.zip>\n'
    '  trend <comparison.json> <comparison.json> <comparison.json> [...]\n'
    '  delta <comparison.json>\n'
    '  apply-delta <delta.zip> [base.zip]\n'
    '  restore <package.zip> <destination_dir>\n'
    '  package [input files...]'
)


def parse_common(args):
    key_path = None
    trust_path = None
    output_path = None
    remaining = []
    index = 0
    while index < len(args):
        arg = args[index]
        if arg in ('--key', '--key-file', '--sign-key') and \
                index + 1 < len(args):
            key_path = args[index + 1]
            index += 2
        elif arg in ('--trust-store', '--trusted-keys', '--trust') and \
                index + 1 < len(args):
            trust_path = args[index + 1]
            index += 2
        elif arg == '--output' and index + 1 < len(args):
            output_path = args[index + 1]
            index += 2
        else:
            remaining.append(arg)
            index += 1
    return remaining, key_path, trust_path, output_path


def build_arguments(command, args, key_path, trust_path, output_path):
    extras = []
    if key_path is not None:
        extras += ['--key', key_path]
    if trust_path is not None:
        extras += ['--trust-store', trust_path]
    if command == 'compare':
        result = list(args) + extras
        if output_path is not None:
            result.append(output_path)
        return result
    if command == 'restore':
        result = ['--restore'] + list(args) + extras
        if output_path is not None:
            result.append(output_path)
        return result
    if command in ('trend', 'delta', 'apply-delta', 'package'):
        result = list(args)
        if output_path is not None:
            result += ['--output', output_path]
        result += extras
        return result
    return list(args)


def dispatch(command, arguments):
    if command == 'compare':
        import package_compare
        return package_compare.main(['package_compare.py'] + arguments)
    if command == 'trend':
        import package_trend
        return package_trend.main(['package_trend.py'] + arguments)
    if command == 'delta':
        import package_delta
        return package_delta.main(['package_delta.py'] + arguments)
    if command == 'apply-delta':
        import package_apply_delta
        return package_apply_delta.main(
            ['package_apply_delta.py'] + arguments)
    if command == 'restore':
        import chain_package
        return chain_package.main(['chain_package.py'] + arguments)
    if command == 'package':
        import chain_package
        return chain_package.main(['chain_package.py'] + arguments)
    raise ValueError('unknown command: %s' % command)


def run_command(command, arguments, output_path):
    stdout = io.StringIO()
    stderr = io.StringIO()
    code = 1
    try:
        with redirect_stdout(stdout), redirect_stderr(stderr):
            code = dispatch(command, arguments)
    except SystemExit as error:
        code = error.code if isinstance(error.code, int) else 1
    except Exception as error:  # report any tool failure in the same format
        stderr.write('exception: %s\n' % error)
        code = 1
    if not isinstance(code, int):
        code = 1
    lines_out = [line for line in stdout.getvalue().splitlines()
                 if line.strip()]
    lines_err = [line for line in stderr.getvalue().splitlines()
                 if line.strip()]
    for line in lines_out:
        print('tool-output: %s' % line)
    for line in lines_err:
        print('tool-error: %s' % line, file=sys.stderr)
    output_text = output_path if output_path is not None else ''
    if code == 0:
        print('PASS report tool %s: exit=0 output=%s' %
              (command, output_text))
    else:
        print('FAIL report tool %s: exit=%d output=%s' %
              (command, code, output_text), file=sys.stderr)
    return code


def main(argv):
    if len(argv) < 2 or argv[1] in ('-h', '--help', 'help'):
        print(USAGE, file=sys.stderr if len(argv) < 2 else sys.stdout)
        return 2 if len(argv) < 2 else 0
    command = argv[1]
    if command == 'apply_delta':
        command = 'apply-delta'
    if command not in ('compare', 'trend', 'delta', 'apply-delta',
                       'restore', 'package'):
        print('unknown command: %s\n%s' % (argv[1], USAGE),
              file=sys.stderr)
        return 2
    remaining, key_path, trust_path, output_path = parse_common(argv[2:])
    arguments = build_arguments(
        command, remaining, key_path, trust_path, output_path)
    return run_command(command, arguments, output_path)


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
