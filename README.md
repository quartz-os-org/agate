# agate

agate is the single package of native core utilities for quartz. Its
commands are implemented from scratch. The package includes 70 commands.

| Area | Commands | Count |
| --- | --- | ---: |
| Inspect files and storage | `pwd`, `ls`, `stat`, `find`, `readlink`, `tree`, `df`, `du`, `file` | 9 |
| Manage files and directories | `mkdir`, `rmdir`, `cp`, `mv`, `rm`, `ln`, `touch`, `chmod`, `chown`, `chgrp`, `unlink`, `truncate` | 12 |
| Work with paths and staging | `basename`, `dirname`, `realpath`, `mktemp`, `install` | 5 |
| Read and process text | `cat`, `head`, `tail`, `wc`, `grep`, `cut`, `sort`, `uniq`, `tr`, `printf`, `tee`, `paste`, `join`, `split`, `sed`, `awk`, `comm`, `fold`, `fmt`, `nl` | 20 |
| Compare, verify, and encode files | `cmp`, `diff`, `sha256sum`, `base64` | 4 |
| Run commands and inspect the system | `env`, `timeout`, `xargs`, `date`, `sleep`, `seq`, `yes`, `id`, `whoami`, `uname`, `which` | 11 |
| Linux storage administration | `findmnt`, `lsblk`, `blkid`, `mount`, `umount`, `losetup`, `swapon`, `swapoff`, `fdisk` | 9 |
| **Total** | | **70** |

## Native Linux system tools

agate implements the Linux tools quartz needs for storage inspection,
installation, and recovery. It builds a private `libagate-storage.a`
for typed mount records and filesystem probes. This is an internal C17
interface.

Upstream libmount covers mount and unmount contexts, mount table parsing,
locking, monitoring, option maps, and path and tag caching. Linux already
exposes each process's mount table in `/proc/self/mountinfo`, so agate can
read that table and make explicit kernel calls for basic mount operations.
Upstream libblkid covers device search, caching, filesystem and RAID
signatures, partition tables, and block topology. Agate starts with
bounded read-only probes on a specified file descriptor. Device
enumeration comes from sysfs. Both choices keep the API small and avoid
global caches. The upstream library ABIs and general compatibility
options are outside this implementation.

The installer and recovery tools can use agate for storage operations.
The intended desktop interface is through libquartz and an authorized
system service for privileged actions. The GNOME Files integration
requires a separate patch once that interface is implemented.

| Command | Supported form and behavior |
| --- | --- |
| `findmnt` | `findmnt [ABSOLUTE-MOUNTPOINT]` lists the caller's mounts or filters by an exact mount point. Output retains kernel escaping. |
| `lsblk` | `lsblk` lists block devices from sysfs with major and minor number, size, and type. |
| `blkid` | `blkid DEVICE...` recognizes ext2/3/4, Btrfs, XFS, FAT, and Linux swap signatures. It prints UUIDs for ext, Btrfs, and XFS. |
| `mount` | `mount -t TYPE [-o OPTIONS] SOURCE TARGET` uses an explicit filesystem type and passes filesystem options to Linux. |
| `umount` | `umount [-l] TARGET` detaches the mount, lazily with `-l`. |
| `losetup` | `losetup -f [-r] [FILE]` finds a free loop device or attaches a backing file. `losetup -d DEVICE` detaches it. |
| `swapon`, `swapoff` | Each accepts one device or swap file. |
| `fdisk` | `fdisk -l DEVICE-OR-IMAGE` reads primary MBR entries or the primary GPT. `fdisk --create-mbr IMAGE SIZE-MIB` creates a new image with one Linux partition. Existing images and disks can be inspected. |

## Build and install

agate uses C17, the language standard for quartz-owned C code. The Linux build
uses POSIX.1-2008 interfaces, XSI interfaces, and 64-bit file offsets. Build
with make and run the individual executables under build/. Use make install
to install the package. Set DESTDIR for staging and PREFIX to select the
installation prefix. Run make check for the command smoke tests.

## Supported command line

The table defines the initial quartz interfaces. Text processing is byte-oriented
and uses the C locale. A file operand of "-" denotes standard input for text
filters and checksum and encoding commands. Their input defaults to standard
input where the file operand is optional.

| Command | Supported form and behavior |
| --- | --- |
| pwd | pwd [-P]. Prints the physical working directory. |
| ls | ls [-ad] [path ...]. Byte-sorted names, one per line. Explicit symlinks are listed as entries. |
| stat | stat [-L] path .... Shows type, size, mode, ownership, inode, and link count. |
| find | find [path] [-name glob] [-print]. Traverses one root and includes hidden files. |
| readlink | readlink link. Prints the immediate link target. |
| tree | tree [-a] [path]. Prints indented names. Option -a includes hidden entries. |
| df | df [path ...]. Shows capacity, used space, and available space in KiB for each path. With no path, reports the current filesystem. |
| du | du [-s] [path ...]. Shows allocated KiB per operand, counting each encountered hard link. |
| file | file path .... Recognizes filesystem entry types and a small set of signatures including ELF, PNG, PDF, and gzip. |
| mkdir | mkdir path .... Creates directories under existing parents. |
| rmdir | rmdir path .... Removes empty directories. |
| cp | cp source destination. Copies one regular file. |
| mv | mv source destination. Moves one entry via rename within a filesystem. |
| rm | rm [-f] [--] path .... Unlinks entries, with optional suppression of missing-file errors. |
| ln | ln [-s] source destination. Creates one hard or symbolic link. |
| touch | touch path .... Sets access and modification timestamps to the current time, creating missing files. |
| chmod | chmod octal-mode path .... Sets a numeric mode. |
| chown | chown owner[:group] path .... Accepts names and numeric IDs. |
| chgrp | chgrp group path .... Accepts a name or numeric group ID. |
| unlink | unlink file. Removes one directory entry. |
| truncate | truncate -s bytes file .... Sets absolute size in bytes. |
| basename | basename path [suffix]. Prints the final component with optional suffix removal. |
| dirname | dirname path. Prints the parent path. |
| realpath | realpath path. Resolves an existing path. |
| mktemp | mktemp [-d] [template]. Creates a private file or directory. The template ends in at least six X characters. |
| install | install [-m octal-mode] source destination. Copies one regular file and sets its mode, defaulting to 0755. |
| cat | cat [file ...]. Copies bytes to standard output. |
| head | head [-n lines] [file ...]. Defaults to ten lines. |
| tail | tail [-n lines] [file ...]. Defaults to ten lines. |
| wc | wc [-lwc] [file ...]. Counts newlines, words, and bytes. |
| grep | grep [-Einvq] pattern [file ...]. Supports basic or extended regular expressions on text. |
| cut | cut -b list, cut -c list, or cut -f list [-d delimiter], followed by optional files. Lists include comma-separated indices and ranges. Character selection counts bytes. |
| sort | sort [-ru] [file ...]. Sorts whole lines in memory by bytes, with reverse and unique options. |
| uniq | uniq [-cd] [input]. Collapses adjacent duplicate lines, optionally counting or showing only duplicates. |
| tr | tr set1 set2, tr -d set, or tr -s set. Supports byte ranges and escaped newline, tab, and carriage return. |
| printf | printf format [arg ...]. Supports unmodified conversions s, b, c, d, i, u, o, x, X, and percent. |
| tee | tee [-a] [file ...]. Copies stdin to stdout and the named files. |
| paste | paste [-d delimiter] [file ...]. Combines corresponding rows, filling exhausted inputs with empty fields. |
| join | join sorted-file sorted-file. Joins byte-sorted inputs on their first whitespace-separated field. |
| split | split [-l lines or -b bytes] [file [prefix]]. Writes up to 676 pieces with two-letter suffixes and refuses to overwrite existing pieces. |
| sed | sed [-nE] script [file ...]. Supports a single p, d, or s command. See below. |
| awk | awk [-F separator] program [file ...]. Supports one pattern and one print action. See below. |
| comm | comm [-123] sorted-file sorted-file. Compares byte-sorted lines and can suppress each output column. |
| fold | fold [-b] [-w width] [file ...]. Wraps by byte width, defaulting to 80. |
| fmt | fmt [-w width] [file ...]. Reflows whitespace-separated words in paragraphs. |
| nl | nl [-b a or t] [file]. Numbers all lines or nonempty lines. |
| cmp | cmp [-s] file file. Compares bytes and optionally suppresses output. |
| diff | diff [-q] file file. Prints one normal-format edit hunk spanning the changes or a brief result. |
| sha256sum | sha256sum [file ...]. Emits SHA-256 digests for file contents. |
| base64 | base64 [-d] [file]. Encodes with 76-column wrapping or decodes padded Base64. |
| env | env [-i] [name=value ...] [command [arg ...]]. Prints or modifies the environment and can run a command. |
| timeout | timeout seconds command [arg ...]. Uses a process group, sends SIGTERM at expiry, and allows one second before SIGKILL. Zero disables the deadline. |
| xargs | xargs [-0r] [-n count] [command [arg ...]]. Batches quoted input words or NUL-delimited items. The default command is echo. |
| date | date [-u] [+format]. Formats the current time. |
| sleep | sleep seconds .... Waits for the sum of decimal durations. |
| seq | seq [first [increment]] last. Emits a decimal sequence with an inclusive last bound. |
| yes | yes [word ...]. Repeats the given words, or y, until output closes. |
| id | id [-u or -g]. Prints numeric effective identity and supplementary groups. |
| whoami | whoami. Prints the name of the effective user. |
| uname | uname [-asnrvm]. Prints selected kernel and machine identifiers. |
| which | which command .... Searches PATH for the first executable match. |

File traversal uses physical paths and does not descend through symbolic links.
The compatibility scope covers the forms above. GNU and BSD extensions, full
POSIX awk and sed languages, and script compatibility with existing GNU tools
remain outside this versioned surface. The Bash subsystem provides its own
versioned environment for existing shell scripts.

sed addresses p or d by a single line number, a numeric range, or a
regular-expression address. Substitution supports a numeric address or range,
a custom delimiter, "&" for the whole match, numbered backreferences, and the
g flag. Examples include sed -n '2,4p' and sed 's/old/new/g'.

awk takes a standalone /pattern/ or an optional /pattern/ followed by
'{ print [item, ...] }'. Items can be fields such as $1, the full record $0,
NR, NF, and double-quoted strings. The default field separator is whitespace.
Option -F accepts one byte. For example, awk -F: '/local/ { print NR, $1 }'.

Commands report operation failures on stderr. grep, cmp, and diff use status
1 for a negative result and 2 for errors. timeout returns 124 after a deadline.

The quartz CLI owns system management commands and the Scheme shell.
The [Bash subsystem](https://github.com/quartz-os-org/bash-subsystem)
provides its own versioned environment for existing shell scripts.

[quartz project index](https://github.com/quartz-os-org/quartz)
