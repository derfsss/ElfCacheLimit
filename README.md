# ElfCacheLimit

ElfCacheLimit is a small background tool for AmigaOS 4.1 Final Edition Update 3.
It prevents programs from failing to start with the error **"file is not
executable"** after many different programs have been run in a short time.

> **Beta.** Tested on AmigaOS 4.1 Final Edition Update 3, on an AmigaOne X5000 and
> under QEMU.

## The problem

When a program ends, AmigaOS keeps its code in memory for about five minutes, so
that it starts faster if you run it again. This cache has no size limit, and it is
not emptied when memory runs low.

Program code needs executable memory. The systems we tested had about 240 MB of
it, however much other memory was free. If many different programs run within a few
minutes, their code can fill it. Nothing new starts until the oldest entries
expire.

You are most likely to see this with large programs, or with work that starts many
different programs, such as build scripts and test runs.

## What ElfCacheLimit does

Once a second, it checks how much memory ended programs are using. If it is more
than the limit (32 MB by default), it marks the programs that were loaded longest
ago as expired, and AmigaOS then frees them.

- Programs that are still running are never affected.
- Programs you ran recently stay in the cache, so they still start quickly.
- No system files are changed and no system functions are patched.

In our test, 20 MB programs with different names were run one after another:

| Programs that ran | AmigaOne X5000 | QEMU |
|---|---|---|
| Without ElfCacheLimit | 8 of 20 | 11 of 20 |
| With ElfCacheLimit | 40 of 40 | 40 of 40 |

It also helps when memory is already full. On the X5000, a program that had just
failed to start ran 4 seconds after ElfCacheLimit was started.

## Requirements

- AmigaOS 4.1 Final Edition Update 3, with `elf.library` 54.5

To check your version, type this in a Shell:

```
Version elf.library
```

With any other version, ElfCacheLimit prints a message and exits without changing
anything.

## Installation

1. Download the `.lha` archive from the
   [Releases](https://github.com/derfsss/ElfCacheLimit/releases) page and extract
   it.
2. Copy `ElfCacheLimit` to `C:`.
3. To start it each time the computer boots, add this line to `S:User-Startup`:

   ```
   Run >NIL: C:ElfCacheLimit
   ```

To uninstall it, remove that line, restart, and delete `C:ElfCacheLimit`.

## Usage

```
ElfCacheLimit [LIMIT <MB>] [VERBOSE]
```

| Option | Meaning |
|---|---|
| `LIMIT` | How much memory ended programs may keep, in MB, from 0 to 1024. The default is 32. With 0, nothing is kept, so programs that are started again and again take longer to start. |
| `VERBOSE` | Print a line each time programs are expired. |

For example, to keep up to 64 MB:

```
Run >NIL: C:ElfCacheLimit 64
```

To stop it, first ask for its process number:

```
Status COMMAND=ElfCacheLimit
```

Then send it a CTRL-C. If the number is 10:

```
Break 10 C
```

## Limitations

- **It uses private data of `elf.library`.** AmigaOS has no official way to limit
  this cache. ElfCacheLimit changes only the load time stored for ended programs,
  using the library's own lock, and only on the one version it knows.
- **Memory is not freed instantly.** It can take a second or two. Several very
  large programs started within that time could still fill the memory.
- **It does not add memory.** Programs that are running at the same time still
  have to fit.

## Building from source

You need a `ppc-amigaos-gcc` cross-compiler with the AmigaOS 4 SDK.

```
make          # build/ElfCacheLimit
make tests    # build/cachetest and build/bigprog
make lha      # the release archive (needs lha)
```

To run the test, copy the three programs to the Amiga and type this soon after a
restart, in a directory with 25 MB free:

```
cachetest ElfCacheLimit bigprog
```

It runs a 20 MB program under 40 different names with ElfCacheLimit, then under 20
names without it. Error messages in the second part are expected.

The details of the cache are described in [`src/elfcache.h`](src/elfcache.h).

## Reporting problems

Please open an [issue](https://github.com/derfsss/ElfCacheLimit/issues) with your
computer model, the output of `Version elf.library`, and what you were doing at the
time.

## License

ElfCacheLimit is released under the [MIT License](LICENSE).

## Gifts

ElfCacheLimit is free. If you would like to send a gift, please use
[paypal.me/derfsss](https://paypal.me/derfsss).

Thank you.
