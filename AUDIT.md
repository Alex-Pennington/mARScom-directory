# Audit of draft spec 0.1 for mARScom

2026-12-29. Subject: "Amateur ALE address directory: draft spec 0.1", revision 24 of the working document, edited by KY4OLB / AAM402.

**Result.** The directory half of the spec (file, signature, validation, lookup, first contact over 2G) can be built now. The two member-59 services cannot be built as written.

## Method and limits

The audit read source at these revisions. It ran no test and keyed no radio.

| Repository | Revision |
|---|---|
| mARScom | `6cbed0f4415d09fee2807dfe3e29f8f81dee0863` |
| mARScom-link | `529a986e8bd8ecb7d2c34b27c4fd65edb8a32a25` |
| mARScom-station | `efaa7cb2707ee4bc221d25d1229fee38a5706255` |
| mARScom-network | `2d47f7498393990a181c9dd21c6b67c1499cc79c` |
| mARScom-contracts | `909ab90fe5d1d85746646ad6487c6c66bd7bac49` |
| mARScom-apps | `74e66006d35a7d9437af6226295f6362cd43d57b` |

Findings 1 and 7 and the "Open question 5" item are checked against MIL-STD-188-141B Notice 1, Appendix C. The text of STANAG 4538 was not at hand. Other findings about what a burst carries rest on mARScom-link's encoder and decoder and on the sections they cite. Confirm each against the standard before changing the spec.

## Blocking findings

1. **A unicast call names its traffic channel in a second burst.** Both member-59 procedures begin with "a unicast call, which names the traffic channel and expects no immediate reply". MIL-STD-188-141B Notice 1 provides this. In an asynchronous unicast call the caller sends the scanning call with the call burst, then at once an `LE_Handshake` burst that carries the channel number of the traffic channel (C.5.2.4.2.4, page 335). The call burst itself has no channel field. In synchronous mode the caller's handshake burst follows in the next response slot (C.5.2.4.1.3, page 330). For net entry the standard uses the asynchronous unicast call, and channel 127 puts the traffic on the calling channel (C.5.2.6.2, page 348). The spec should name these bursts. The mARScom endpoint sends only call type 1 today. This finding no longer blocks by itself: the spec has to name the bursts.

2. **The 3G link endpoint is fixed-channel and asynchronous only.** `tools/ale_rlsu.py` sends call type 1 with `channels=1`. It answers only a scanning call to its own address followed by a call from a caller in its table. To serve `59/0` and `59/1` it needs added listen addresses, callers on temporary addresses (members 60–63, which its table refuses), the random wait and the `HFC1` exchange. The synchronous rules of the spec cannot be tested in mARScom.

3. **The update file has no format.** The spec gives no fields, no base serial and no rule for a station that has missed an update. The Ed25519 public key has no distribution, rotation or revocation rule. mARScom has a model to propose: a station card is a self-signed text of the public key with a fingerprint that can be read aloud, handed out by USB or sent over the air (apps, `appliance/docs/crypto.md`). The registry's key could be published as such a card. `expires` has a warning rule and no hard limit.

4. **The service gate is missing.** mARScom runs a MARS service and an amateur service (ARS) on one station. The spec must state that the directory, calls to member 59 and the `HFA1` and `HFC1` messages are amateur-only. "Linking protection MUST be off" applies to member 59 in the amateur service and changes nothing elsewhere.

5. **A helper transmits with no operator present.** Answering `59/0` keys the radio. In mARScom every answer passes the station controller's ALE answer grant, and the controller keeps radio authority. The spec should say that a helper answers only while its operator has allowed automatic answers, and each country's rules for automatic control apply.

## Other findings

6. **Anycast replies can collide.** Several helpers hear one call to `59/0`. The random wait is open question 2. It also needs a rule for the handshake burst itself, which a standard responder sends in a fixed slot.
7. **Uniqueness is stated once for three address kinds.** "A duplicate address in a pool" should be checked separately for `a3b`, `a3n` and `a4g`, and against the issuer blocks and the reserved members. A separate check does not find a clash between the two 3G forms: on the air a 4538 address is probably a 141B address (an inference from C.4.5.6, see "Open question 5"), so a 4538 address of one station can equal a 141B address of another. C.4.5.4 (page 278) requires each 11-bit node address to be distinct in its network. The clash counts only where a network uses both forms on the air, and a list of addresses alone does not show that, so report it as a warning.
8. **Text forms need a grammar.** `a3b` and `a3n` are strings such as `3/7`. State the allowed digits, ranges and that no leading zero or space is accepted, so two implementations reject the same files.
9. **The hashing bullet uses 960 addresses.** The pool is 943. The conclusion (37 stations) holds for either.
10. **`a4g` is carried data in mARScom.** There is no 4G ALE in the link child.
11. **Weak-signal margin.** The mARScom roadmap records that detection of BW0 calls at −9 dB and −6 dB does not meet MIL-STD-188-141B table C-II (mARScom-link issue 24). That bears on open question 3 from the other side: the call may fail before the BW3 message does.

## What checks out

* **Arithmetic.** 59 × 16 − 1 = 943. 59 × 16 = 944. 1 to 0xFEFF is 65,279. 51 × 16 − 1 = 815 and 8 × 16 = 128, which sum to 943. `3/7` is 103 by × 32 and 55 by × 16. Ten channels give 590 stations. The smallest BW3 burst is 640 + 32 × 64 + 256 = 2944 symbols, 1.23 s at 2400 symbols a second.
* **The existing address table fits.** `ale_rlsu.py --addresses` takes `{"NAME": number}` with names matching `[A-Z0-9]{1,15}` and numbers below 60 × 32, read as member × 32 + group. That is the spec's `a2g` and 141B single number. `59/0` is 1888 and passes.
* **The gap is real.** `tools/rlsu_leg.py` in station notes that neither 141B Appendix C nor the endpoint gives a rule from an operator address to an Appendix C address, and assigns numbers in sorted order. The directory is that rule.
* **Asynchronous calls carry the full address.** The generator sends a scanning call with the 11-bit address before the call, so `59/0` and `59/1` can be told apart off the air in asynchronous mode, as the spec assumes.
* **First contact over 2G.** `src/ale_link.h` carries AMD text in a call and reports it upward. Every character of the `HFA1` example is in the Expanded-64 set.
* **BW3 at 64 bytes.** The encoder and decoder support n = 64. The `HFC1` example is 32 characters.
* **Open question 5.** mARScom's STANAG 4538 form of the scanning PDU has a 4-bit group, which agrees with member × 16 + group. MIL-STD-188-141B Notice 1 C.4.5.6 (pages 278 and 279) maps a 10-bit NATO ARCS station address to the 141B address on the air: the upper six bits are the member, the lower four bits are the four upper bits of the 5-bit group, and the lowest bit, XN, is 1 when the network numbers of caller and called station differ. It does not name STANAG 4538. That a 4538 address is such an ARCS address is an inference. If it holds, 4538 `3/7` is 141B `3/14` or `3/15`. A radio must still confirm it.
* **Signature over exact bytes.** No canonical form is needed, and a relayed copy is as good as a downloaded one.
* **mARScom already signs with Ed25519.** `appliance/src/crypto.cpp` in apps gives `ed25519_sign` and `ed25519_verify` on 32-byte keys and 64-byte signatures (RFC 8032), the same primitive the spec names. Station cards, signed traffic, bundles and handouts use it. The directory needs no second implementation.

## Implementation plan

Each step stays inside one child. [Layer rules](LAYERS.md) say who may call whom.

1. **Spec 0.2.** Settle findings 1, 3, 4 and 5 with the group. Nothing below step 4 waits for this.
2. **Contracts.** Directory JSON schema, valid and invalid vector files, `HFA1` vectors, a module ID in the registry.
3. **This repository.** Parse, validate, look up, both number forms, flat-table export, `HFA1` parsing, command-line tool. Tests use the contracts vectors. No signature code.
4. **Apps and network.** Apps checks the signature with its existing Ed25519 code and gives network the verified bytes. Network installs them and resolves a callsign through this module. Hand station the flat table. Parse received AMD text as unverified addresses that never override the directory and lapse after 30 days.
5. **Apps and web.** Show member/group and the labelled single number. Show an unknown caller as `#3/7`.
6. **Network, after spec 0.2.** List and update exchange by ARQ as an SIS client, with operator decline. Issuer state.
7. **Link and station, after spec 0.2 and a hardware answer to open question 1.** Member 59 behind the ARS gate and the answer grant.

## Decision for the owner

Language of this module. It now needs only a standard library, so either C++ or Python works. Recommended: C++17 with no outside dependency, built with CMake 3.16 or later, tested with CTest and compiled with `-Wall -Wextra`, and a command-line tool. Network is C++ and is the only caller. Every C++ build in the suite sets C++17: link, modem, station and apps set `CMAKE_CXX_STANDARD 17`, and network sets `cxx_std_17`. A Python module would have to be run as a separate program from network.
