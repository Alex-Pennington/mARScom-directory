# mARScom directory

[Project index](https://github.com/Alex-Pennington/mARScom) · [Audit of draft spec 0.1](AUDIT.md) · [Layer rules](LAYERS.md)

This module will read, check and query the amateur ALE address directory: one signed file that maps a callsign to its 2G, 3G and 4G ALE addresses on a network. It implements the directory half of "Amateur ALE address directory: draft spec 0.1", edited by KY4OLB / AAM402 for the PC-ALE group.

**Status: seed.** The repository holds the audit, the layer policy and its check. No directory code exists yet. The [audit](AUDIT.md) lists what blocks an implementation and what does not.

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

## Check

Use Python 3.12 or later. From this directory run

```sh
python3 -IB -m unittest discover -s tests
python3 -IB tools/check_layers.py
```

The second command fails if any source or build file reaches another mARScom child, a radio, a socket, a process, a database or a cryptographic or compression library. Run both before every commit. No hosted CI runs them yet.

## License

[GPLv3](LICENSE), as the other mARScom children.
