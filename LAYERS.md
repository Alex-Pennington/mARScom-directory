# Layer rules

mARScom keeps [one child per layer](https://github.com/Alex-Pennington/mARScom#child-repositories). The directory is address policy data, which the [repository plan](https://github.com/Alex-Pennington/mARScom/blob/main/REPOSITORIES.md) gives to the network layer (L3). This repository holds only the part of that work that is pure data, so that it can be published, tested and reused without a station.

## This repository is a leaf

1. It imports and includes nothing from another mARScom child or from a legacy source tree.
2. It opens no radio, audio device, serial port, socket, child process or database. It reads bytes it is given and returns values.
3. It holds no station state. A caller supplies the file's bytes, the time and the serial it already holds.
4. It holds no signature and no compression code. mARScom-apps owns Ed25519 (module SEC, L6, `appliance/src/crypto.cpp`). Apps checks the detached signature over the exact bytes before those bytes reach this module. Network unpacks a compressed transfer.
5. The only outside dependency is the language's standard library. Add another only with a review, in `layers.json`.

`tools/check_layers.py` enforces rules 1, 2, 4 and 5 on literal includes, static imports and build files. Dynamic loading and link-time edges need a reviewer.

## Who may call it

| Child | Layer | May it use this module? | How |
|---|---|---|---|
| mARScom-contracts | Shared | No import. | Owns the directory JSON schema, the `HFA1` and `HFC1` vectors and the registry entry for this module. This repository tests against those vectors. |
| mARScom-modem | L1A–L1B | No. | Knows no addresses. |
| mARScom-link | L1B, L2B–L2C | No. | Keeps reading the flat name-to-number table. Owns calls to member 59, temporary addresses and the `HFC1` burst exchange. Hands AMD text upward unparsed, as today. |
| mARScom-station | L0, L2A | No. | Writes the flat table that network gives it beside the controller configuration, as today. Owns the ARS-only gate and the answer grant. Keeps radio authority. |
| mARScom-network | L3–L4 | Yes. The only caller. | Installs only bytes that apps has verified. Resolves a callsign, produces the flat table, parses `HFA1` text, exchanges lists and updates as an SIS client, unpacks them, hands a received file up to apps for the signature check, and holds issuer state. |
| mARScom-apps | L5–L7 | No. | Checks the signature of every directory and update file with its existing Ed25519 code, against the registry's public key, then gives the verified bytes to network. Holds the registry's key. Stores what network asks it to store. Asks network for both 3G forms and for the label of an unknown caller. |
| mARScom-web | UI | No. | Shows what the API returns. Lets the operator decline an offered list. |
| mARScom-audit | Cross-layer | May run the command-line tool as a test subject. | |

## Signature path

A file arrives by download or by ARQ. Network receives and unpacks it and hands the bytes and the detached signature up to apps. Apps verifies them and calls network's install operation with the same bytes. Network passes them to this module, which validates and loads them. No unverified file reaches this module in a station. An over-the-air `HFA1` address is not signed, and this module marks it unverified.

The command-line tool validates a file's structure. It cannot check a signature. The registry signs at release with its own tool.

## What goes down

A lower layer never learns the directory format. The only thing that goes down is the table the link endpoint already accepts: a JSON object of `{"NAME": number}` with names of 1–15 characters from A–Z and 0–9, and 141B numbers below 1920.

## Before adding an edge

Follow the [contracts rule](https://github.com/Alex-Pennington/mARScom-contracts#ownership-and-compatibility): check the dependency direction, prefer a narrow adapter in the caller, and add a test before accepting the edge. An edge from this repository to any child is refused. A new caller of this repository other than network needs a change to the table above first.

## Changes owed in other children

None is made yet. Each is its own change in the owning child.

* contracts: a module ID in `v1/registry.json`, the directory schema and the `HFA1`/`HFC1` vectors.
* apps: the signature check, storage of the registry's key, and the call to network's install operation.
* network: the install operation, which accepts bytes only from apps.
* index: a row for this child and a pin once it has a tested revision.
* link, station, network, apps, web: the work in the table above, after the [blocking findings](AUDIT.md#blocking-findings) are settled.
