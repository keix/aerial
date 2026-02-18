# Aerial

Currently: event-driven skeleton only. It captures mouse button events and forwards them to Perl. Behavior mapping is intentionally minimal.

## Design

- **C** handles input boundary (reads `/dev/input/eventX`)
- **Perl** handles behavior (executes actions via D-Bus)

No fork per event. Perl runs persistently via pipe.

## Requirements

- Linux with `/dev/input`
- Perl
- Root access (for input device)

## Build

```sh
gcc -Wall -Wextra -o aerial aerial.c
```

## Usage

```sh
# Foreground
sudo ./aerial

# Daemon
sudo ./aerial -d

# Stop
sudo pkill aerial
```

## Configuration

Edit `aerial.pl` to customize button mappings:

```perl
if ($code == 278) {
    # Mouse button 278 -> previous desktop
    system("gdbus call --session ...");
}
```

Find button codes with:

```sh
sudo evtest /dev/input/eventX
```

## License
This software is released into the public domain under The Unlicense.

You may copy, modify, publish, use, compile, sell, or distribute this software, either in source code form or as a compiled binary, for any purpose, commercial or non-commercial, and by any means.