"""Exercise the installed command names and the supported baseline behavior."""

import base64
import hashlib
import os
from pathlib import Path
import pwd
import stat
import struct
import subprocess
import sys
import tempfile
import zlib

binaries = Path(sys.argv[1]).resolve()
exercised = set()


def run(name, *args, data=None, code=0):
    exercised.add(name)
    result = subprocess.run(
        [str(binaries / name), *map(str, args)],
        input=data,
        stdin=subprocess.DEVNULL if data is None else None,
        capture_output=True,
        timeout=10,
        check=False,
    )
    assert result.returncode == code, (name, args, result)
    return result.stdout


with tempfile.TemporaryDirectory() as directory:
    os.chdir(directory)
    assert run("pwd") == os.fsencode(directory) + b"\n"
    run("mkdir", "sub")
    Path("sub/.hidden").touch()
    sample = b"alpha beta\nbeta gamma\n"
    Path("text").write_bytes(sample)
    run("touch", "empty")
    run("ln", "-s", "../text", "sub/link")
    assert run("readlink", "sub/link") == b"../text\n"
    assert run("realpath", "sub/link") == os.fsencode(directory + "/text\n")
    assert run("ls", "sub") == b"link\n"
    assert b".hidden" in run("ls", "-a", "sub")
    assert b"link" in run("stat", "sub/link").lower()
    assert b"regular" in run("stat", "-L", "sub/link").lower()
    assert run("tree", "sub") == b"sub\n    link\n"
    assert b".hidden" in run("tree", "-a", "sub")
    assert run("find", "sub", "-name", "link", "-print") == b"sub/link\n"
    assert b"1K-blocks" in run("df", ".")
    assert run("du", "-s", "sub").endswith(b"\tsub\n")
    assert run("file", "text") == b"text: ASCII text\n"
    run("cp", "text", "copy")
    run("ln", "text", "same")
    run("cp", "text", "same", code=1)
    assert Path("text").read_bytes() == sample
    run("mv", "copy", "moved")
    assert Path("moved").read_bytes() == sample
    run("chmod", "600", "moved")
    assert stat.S_IMODE(Path("moved").stat().st_mode) == 0o600
    run("chown", os.getuid(), "moved")
    run("chgrp", os.getgid(), "moved")
    run("truncate", "-s", 3, "moved")
    assert Path("moved").read_bytes() == b"alp"
    Path("-r").touch()
    run("rm", "moved", "-r", code=2)
    assert Path("moved").exists() and Path("-r").exists()
    run("rm", "--", "-r")
    run("unlink", "same")
    run("rm", "-f", "moved", "missing")
    assert not Path("moved").exists()
    run("mkdir", "vacant")
    run("rmdir", "vacant")
    assert not Path("vacant").exists()
    assert run("basename", "sub/link.txt", ".txt") == b"link\n"
    assert run("dirname", "sub/link") == b"sub\n"
    assert Path(os.fsdecode(run("mktemp", "temporary.XXXXXX").strip())).is_file()
    assert Path(os.fsdecode(run("mktemp", "-d", "temporary.XXXXXX").strip())).is_dir()
    run("install", "-m", "700", "text", "installed")
    assert stat.S_IMODE(Path("installed").stat().st_mode) == 0o700
    assert Path("installed").read_bytes() == sample

    binary = bytes(range(256)) * 3
    assert run("cat", data=binary) == binary
    assert run("head", "-n", 1, "text") == b"alpha beta\n"
    assert run("tail", "-n", 1, data=b"a\nb") == b"b"
    assert run("wc", data=sample).split() == [b"2", b"4", b"22"]
    assert run("grep", "-n", "^beta", "text") == b"2:beta gamma\n"
    run("grep", "absent", "text", code=1)
    run("grep", "absent", "missing", code=2)
    assert run("cut", "-d", " ", "-f", "2", "text") == b"beta\ngamma\n"
    assert run("cut", "-b", "2-4", data=b"abcde\n") == b"bcd\n"
    assert run("sort", "-ru", data=b"b\na\nb\n") == b"b\na\n"
    assert run("uniq", "-cd", data=b"a\na\nb\n").split() == [b"2", b"a"]
    assert run("tr", "a-z", "A-Z", data=b"hi\n") == b"HI\n"
    assert run("tr", "-s", "a", data=b"aaabaa") == b"aba"
    assert run("printf", r"%s:%d\n", "x", 3, "y", 4) == b"x:3\ny:4\n"
    assert run("tee", "teed", data=binary) == binary
    assert Path("teed").read_bytes() == binary
    Path("more").write_bytes(b"one\ntwo\nthree\n")
    Path("less").write_bytes(b"red\n")
    assert run("paste", "more", "less", "more") == b"one\tred\tone\ntwo\t\ttwo\nthree\t\tthree\n"
    assert run("paste", "more", "less") == b"one\tred\ntwo\t\nthree\t\n"
    Path("left").write_bytes(b"a 1\nc 2\n")
    Path("right").write_bytes(b"a x\na y\nb z\n")
    assert run("join", "left", "right") == b"a 1 x\na 1 y\n"
    run("split", "-l", 1, "text", "part")
    assert Path("partaa").read_bytes() + Path("partab").read_bytes() == sample
    run("split", "-l", 1, "text", "part", code=1)
    assert run("sed", "-n", "/^beta/p", "text") == b"beta gamma\n"
    assert run("sed", "s/a/X/g", "text") == b"XlphX betX\nbetX gXmmX\n"
    assert run("sed", "s/a*/X/g", data=b"aaa\n") == b"X\n"
    assert run("awk", "/^beta/ { print NR, NF, $2 }", "text") == b"2 2 gamma\n"
    assert run("awk", "-F:", '{ print $2, NF }', data=b"a::\n") == b" 3\n"
    run("awk", "{ sum += $1 }", "text", code=2)
    assert run("comm", "-23", "left", "right") == b"a 1\nc 2\n"
    assert run("fold", "-w", 3, data=b"abcde\n") == b"abc\nde\n"
    assert run("fmt", "-w", 6, data=b"ab cd ef\n") == b"ab cd\nef\n"
    assert run("nl", "-b", "a", data=b"z\n\n") == b"     1\tz\n     2\t\n"

    run("cmp", "text", "installed")
    run("cmp", "-s", "text", "left", code=1)
    assert run("diff", "left", "right", code=1).startswith(b"1,2c1,3\n")
    Path("no-newline").write_bytes(b"red")
    assert b"No newline" in run("diff", "less", "no-newline", code=1)
    for size in (0, 1, 3, 55, 56, 57, 63, 64, 65, len(binary)):
        data = binary[:size]
        assert run("sha256sum", data=data).split()[0] == hashlib.sha256(data).hexdigest().encode()
        encoded = run("base64", data=data)
        assert b"".join(encoded.splitlines()) == base64.b64encode(data)
        assert run("base64", "-d", data=encoded) == data
    run("base64", "-d", data=b"Zg=A", code=1)

    assert run("env", "-i", "AGATE=ok") == b"AGATE=ok\n"
    assert run("env", "-i", "AGATE=ok", "/bin/sh", "-c", 'printf %s "$AGATE"') == b"ok"
    run("timeout", 1, "/bin/sh", "-c", "exit 7", code=7)
    run("timeout", 0, "/bin/true")
    run("timeout", 0.02, "/bin/sleep", 5, code=124)
    run("timeout", 0.02, "/bin/sh", "-c", "trap '' TERM; /bin/sleep 5", code=124)
    assert run("xargs", "-n", 1, "/bin/echo", data=b"'one word' two\n") == b"one word\ntwo\n"
    assert run("xargs", "-0", "-n", 1, "/bin/echo", data=b"a b\x00c\x00") == b"a b\nc\n"
    assert run("date", "-u", "+%Z") == b"GMT\n"
    run("sleep", 0.001)
    assert run("seq", 3, -1, 1) == b"3\n2\n1\n"
    yes = subprocess.Popen([str(binaries / "yes"), "agate"], stdout=subprocess.PIPE)
    try:
        assert yes.stdout.readline() == b"agate\n"
    finally:
        yes.stdout.close()
        yes.wait(timeout=5)
    exercised.add("yes")
    assert run("id", "-u") == f"{os.geteuid()}\n".encode()
    assert run("whoami") == pwd.getpwuid(os.geteuid()).pw_name.encode() + b"\n"
    assert run("uname", "-s") == b"Linux\n"
    assert run("which", "sh").endswith(b"/sh\n")

    assert run("findmnt", "/").splitlines()[1].startswith(b"/\t")
    run("findmnt", "/agate-nonexistent-mountpoint", code=1)
    assert run("lsblk").startswith(b"NAME\tMAJ:MIN\tSIZE-BYTES\tTYPE\n")
    image = bytearray(4096)
    image[1080:1082] = b"\x53\xef"
    image[1120] = 0x40
    image[1128:1144] = bytes(range(16))
    Path("ext.img").write_bytes(image)
    assert run("blkid", "ext.img") == b"ext.img: TYPE=ext4 UUID=00010203-0405-0607-0809-0a0b0c0d0e0f\n"
    run("blkid", "empty", code=1)

    run("fdisk", "--create-mbr", "disk.img", 8)
    assert Path("disk.img").stat().st_size == 8 * 1024 * 1024
    assert b"1\t2048\t16383\t14336\t83\n" in run("fdisk", "-l", "disk.img")
    run("fdisk", "--create-mbr", "disk.img", 16, code=1)
    assert Path("disk.img").stat().st_size == 8 * 1024 * 1024

    # A protective MBR and a primary GPT header with one partition.
    gpt = bytearray(64 * 512)
    gpt[450] = 0xee
    gpt[510:512] = b"\x55\xaa"
    table = bytearray(512)
    table[0] = 1
    struct.pack_into("<QQ", table, 32, 4, 30)
    header = bytearray(512)
    header[:8] = b"EFI PART"
    struct.pack_into("<IIIIQQQQ", header, 8, 0x10000, 92, 0, 0, 1, 63, 3, 61)
    struct.pack_into("<QIII", header, 72, 2, 4, 128, zlib.crc32(table))
    struct.pack_into("<I", header, 16, zlib.crc32(header[:92]))
    gpt[512:1024] = header
    gpt[1024:1536] = table
    Path("gpt.img").write_bytes(gpt)
    assert b"1\t4\t30\t27\n" in run("fdisk", "-l", "gpt.img")
    gpt[1024] ^= 1
    Path("corrupt.img").write_bytes(gpt)
    run("fdisk", "-l", "corrupt.img", code=1)

    # Invalid invocations exercise command parsing without changing the host.
    for command in ("mount", "umount", "losetup", "swapon", "swapoff"):
        run(command, code=2)

assert len(exercised) == 70, len(exercised)
print(f"checked {len(exercised)} agate commands")
