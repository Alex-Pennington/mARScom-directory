# mARScom directory

[Project index](https://github.com/Alex-Pennington/mARScom) · [Audit of draft spec 0.1](AUDIT.md) · [Layer rules](LAYERS.md)

This module will read, check and query the amateur ALE address directory: one signed file that maps a callsign to its 2G, 3G and 4G ALE addresses on a network. It implements the directory half of "Amateur ALE address directory: draft spec 0.1", edited by KY4OLB / AAM402 for the PC-ALE group.

**Status: early.** The repository holds the audit, the layer policy and its check, and a C++17 library with a command-line tool for 3G ALE addresses. No code reads the directory file yet. The [audit](AUDIT.md) lists what blocks an implementation and what does not.

## Scope

In this repository:

* the directory file: parsing, validation and lookup;
* update files, once the spec gives them a format;
* both 3G number forms (member × 32 + group for MIL-STD-188-141B, member × 16 + group for STANAG 4538) and the member/group text form;
* the flat name-to-number table that the 3G link endpoint already reads;
* parsing of the `HFA1` first-contact text;
* issuer block arithmetic;
* a command-line tool over the same functions, which the public registry can run on each entry.

Not in this repository: any radio, modem, link endpoint, socket, database, queue or screen, and no signature or compression code. mARScom-apps already signs and verifies with Ed25519. It checks the directory's signature and passes the verified bytes down through network. The on-air procedures of the spec (calls to member 59, the `HFC1` burst, list exchange by ARQ) belong to the child that owns that layer. See [layer rules](LAYERS.md).

The module serves the amateur service (ARS) only. It never holds a MARS call sign or address.

## Address tool

`ale-address` checks 3G addresses typed by hand and writes the flat table that the 3G link endpoint reads. The library behind it is `src/address.h`. It reads stdin only, one entry per line, with `#` comments and empty lines allowed:

```
# name  kind  member  group
ALFA1   141b  3       7
ALFA1   4538  3       7
BRAVO2  141b  4       0
```

This input form is provisional. The directory file format belongs to the contracts repository. In this input, identical repeated lines pass and leading zeros are accepted: `007` is 7.

```sh
ale-address check < entries.txt
ale-address table --self ALFA1 < entries.txt
```

`check` reports these findings, each with its line number:

* error: a member or group out of range, member 59 (kept for services) or members 60 to 63 (never assigned);
* error: one address given to two names, within one kind;
* error: one name with two addresses of one kind;
* warning: a 4538 address and a 141B address of two different names that are the same on the air (MIL-STD-188-141B Notice 1, C.4.5.6). The message tells which of two cases it is. With the 141B group at 2 × the 4538 group (XN 0), the two are the same inside one network, which C.4.5.4 does not allow. With it at 2 × the 4538 group + 1 (XN 1), they are the same only in calls between networks.

The clash is a warning and not an error because it counts only where a network uses both forms on the air, and the input does not say that. Also, C.4.5.6 maps a NATO ARCS address and does not name STANAG 4538. That a 4538 address is such an address is an inference that no radio has confirmed.

`table` writes `{"NAME": number}` with the 141B numbers only, for example `{"ALFA1": 103, "BRAVO2": 128}`. It writes nothing if there is an error, if a name in the table is not 1 to 15 characters of A–Z and 0–9, or if the station named by `--self` has no 141B entry.

Errors and warnings go to stderr. The exit code is 0 without errors, also with warnings, 1 with an error and 2 for wrong usage. An input that cannot be read and a table that cannot be written are errors.

### Limits

* The draft specification gives a pool of 943 addresses, one fewer than the 59 × 16 = 944 that members 0 to 58 give in the 4538 form. Its text is not at hand, so the tool does not know which address is left out and does not refuse it.
* The tool does not read the text form `3/7`; member and group are separate fields. It prints that form in messages.
* `check` does not test the form of a name. `table` does, for the names it writes.
* The tool reads no directory file and checks no signature.

## Build and test

Use CMake 3.16 or later and a C++17 compiler. From this directory run

```sh
cmake -S . -B build
cmake --build build
(cd build && ctest --output-on-failure)
```

The tool is `build/ale-address`. If CMake finds Python 3.12 or later, CTest also runs the layer check and its tests. To run those two alone:

```sh
python3 -IB -m unittest discover -s tests
python3 -IB tools/check_layers.py
```

The second command fails if any source or build file reaches another mARScom child, a radio, a socket, a process, a database or a cryptographic or compression library. Run the tests before every commit. No hosted CI runs them yet.

## License

[GPLv3](LICENSE), as the other mARScom children.
