# Operating Systems: CPU Scheduling

This repository contains the code, documentation, and logic for the CPEOPS 303 Endterm Project on CPU Scheduling Algorithms.

## Members

* Aquino, Marianne
* Baritos, Ashley Kate
* De La Cruz, Earl Justine
* Encabo, Justin Jacob
* Lapinozo, Ashley Marie
* Nombres, Yezeah Angel

## Quickstart

### Build and Run on Kali Linux

Ensure `gcc` and `make` are installed, then use the `Makefile` targets from the repository root:

```bash
# Compile the C11 scheduler binary (bin/scheduler) with -std=c11 -Wall -Wextra -Werror
make build

# Build (if needed) and launch the interactive 10-process CLI scheduler
make run

# Compile and run the C11 unit test suite and CLI input-validation tests
make test

# Package the submission source archive at bin/process-scheduling-demo.zip
make zip

# Run a clean build, full test suite, and archive packaging inside kalilinux/kali-rolling
make test-kali

# Remove compiled binaries and generated archives
make clean
```

### Auditing with GitHub Actions

The environment was primarily tested on VirtualBox Kali Linux. However, the same workflow and auditing of code can be ran on GitHub Actions runners with the official Docker `kalilinux/kali-rolling` setup.
