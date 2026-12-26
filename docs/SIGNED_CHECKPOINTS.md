# Ombre signed checkpoints: specification

26 December 2026

Every five blocks, five signers agree on one and sign it. With three signatures, no `ombred` undoes it or anything below it: payments are final 6 to 10 minutes after mining. An Algorand contract counts the votes ([315 ALGO a year](https://dev.algorand.co/concepts/transactions/fees/)); Ombre's network carries signatures. Later blocks can be undone; a majority miner can delay checkpoints. Frozen for commit 3.22.

## Voting and signing

- **Round:** it settles H, the highest multiple of 5 with at least five blocks on top of it.
- **Contract:** holds `latest` (height, hash, decision before) and one vote per signer. It starts at height 0 with genesis, a later one at a final checkpoint. No owner, no updates.
- **Vote:** `vote(prev_hash, height, hash)` needs a signer, the hash of `latest` and a greater height. It replaces the signer's earlier vote, so a 2–2 tie ends at H + 5.
- **Decision:** three equal votes become `latest`, for good, and all votes are cleared.
- **Turns:** signer i (0–4) votes 10 s × ((i + H/5) mod 5) after its `ombred` got block H + 5, unless `latest` has reached H, and only if that `ombred` has `latest` on its main chain.
- **Signer:** one key for both chains, never rekeyed; believes two of three API operators.
- **Node:** runs `--keep-alt-blocks` and stays connected to the other signers' nodes.
- **Follow:** the signer hands each decision to its own `ombred` by `submit_checkpoint`, an RPC that needs `--checkpoint-signer` and an unrestricted port. There it is final or pending (below) at once, but no complete checkpoint: its signatures are still collected.
- **Check:** it signs a decision once that `ombred` has its block and `prev_hash` on the main chain, and never two blocks for one height. The same RPC takes the signature.
- **Body**, 90 bytes, little-endian: `"OMBRNOT1"`, `list` u8, `network` u8 (0 main, 1 test, 2 stage), `height` u64, `hash`, `prev_height` u64, `prev_hash` (the decision before).
- **Record:** the body, a count u8, then signer number u8 and Ed25519 signature for each, ascending. With three valid signatures it is a complete checkpoint.

## Between the nodes

`NOTIFY_CHECKPOINT` (2011, up to 1 kB) carries one record. A node checks it in this order:

1. Wrong format, or the peer's 61st record within a minute: close the connection.
2. `list` not in force at this height, or not above the last complete checkpoint: ignore it.
3. One or two signatures: ignore each that is above the node's tip, below its signer's last height, stored or alarmed before, or its signer's seventh new one within a minute.
4. Invalid signature: block the peer for a day.
5. Above its signer's last height: keep it, and pass on all signatures for this body.
6. At its signer's last height: ignore it, but raise one alarm if the body is another one.

Handshake and 60-second sync state the height of the last complete checkpoint. Whoever has a newer one sends it at once, so new nodes get it right away. A complete one is:

- **final** if its block is on the main chain. No branch without it counts, even after a restart.
- **pending** if the block is not there yet. The node keeps its chain, and switches once the 60-second sync has brought the whole branch and it is valid, even with less work.
- **refused** if its branch lacks the last final one or `prev_hash` at `prev_height` (alarm).
- **none** yet, or `--no-notary`: plain proof of work. `ombred` never contacts Algorand.

## RPC and Ombre Exchange

`get_info` gets `checkpoint_height` and `checkpoint_hash` of the last final checkpoint, and `checkpoint_pending`, the height of a newer, pending one. `get_checkpoint` adds the `record` and the `app_id`. For the exchange, a lock is final when:

1. its block is at or under `checkpoint_height`; with somebody else's node, the block hashes from there to the checkpoint must link up;
2. three signatures in `record` are valid under the exchange's own copy of the signer list;
3. the contract's `latest`, or the decision before it, is this checkpoint. If not, the node is cut off. This check uses the exchange's proxy and can be switched off.

## Failures and keys

- **Three signers or Algorand down:** the chain runs on, and swaps wait.
- **A false branch wins** with two stolen keys and one signer cut off on it: all nodes switch to it, since refusing could end all checkpoints. About ten blocks are undone, but nobody who waited for a checkpoint loses.
- **Decided block held back:** honest signers wait, and nodes stay put until it comes.
- **3 of 5, not 4 of 5:** three stolen keys decide alone, but two dead signers stop no swap.
- **At launch** one person runs all five, at different providers, and `README.md` says so.
- **New keys:** a release adds the next list (number, first height, app ID, threshold, keys) two weeks ahead, or after a theft right behind the last good checkpoint. The old list ends there, and `ombred` drops a stored checkpoint of the old list from that height on.
- **Outside signers** can publish a reserve proof for OMB in a separate wallet: anyone sees at any time whether those coins have moved. This stays outside `ombred` and the contract. A time lock is not possible, because nodes refuse any `unlock_time`.
