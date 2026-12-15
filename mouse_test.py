"""Exercise real terminal input with xterm SGR mouse reports."""
import os, pty, select, subprocess, termios, time


def play(menu, actions):
    master, slave = pty.openpty()
    import fcntl, struct
    fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", 24, 80, 0, 0))
    before = termios.tcgetattr(slave)
    proc = subprocess.Popen(['./chess'], stdin=slave, stdout=slave, stderr=slave,
                            env=dict(os.environ, TERM='xterm-256color'))
    def expect(text):
        data = b''
        deadline = time.monotonic() + 3
        while text.encode() not in data:
            if not select.select([master], [], [], max(0, deadline-time.monotonic()))[0]:
                raise AssertionError((text, data[-120:]))
            data += os.read(master, 8192)
    try:
        os.write(master, menu.encode())
        expect('\x1b[?1006h')
        for event, result in actions:
            os.write(master, event.encode())
            expect(result)
        os.write(master, b'quit\n')
        proc.wait(timeout=3)
        after = termios.tcgetattr(slave)
        # macOS sets transient PENDIN when canonical input resumes.
        for attrs in (before, after):
            attrs[3] &= ~getattr(termios, 'PENDIN', 0)
        assert proc.returncode == 0 and after == before
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        os.close(master)
        os.close(slave)


def click(x, y):
    return f'\x1b[<0;{x};{y}M\x1b[<0;{x};{y}m'


play('2\n', [(click(22, 10), 'Selected: e2'), (click(22, 7), 'Illegal move'),
             (click(22, 8), 'Last move: e2e4'), ('e7e5\n', 'Last move: e7e5')])
play('1\nb\n', [(click(18, 10), 'Selected: e7'), (click(18, 8), 'Last move: e7e5'),
                ('undo\n', 'Black >')])
print('Mouse: two players, flipped bot board and terminal restoration OK')