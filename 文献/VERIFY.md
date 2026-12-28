# How to check the proof

These instructions accompany Peixu Yan, *A Formally Verified Proof That Black Wins 15×15 Freestyle Gomoku Within 33 Plies* (2026).

Start in the archive root unless a section specifies another directory. The conventional checks use Bash on Linux or macOS, or Git Bash on Windows. They require `sha256sum` and `cmp`. Where `sha256sum` is missing, `shasum -a 256` does the same job. Windows PowerShell 5.1 re-encodes redirected output as UTF-16, so avoid `>` there when comparing output byte for byte. The Lean instructions use native Windows PowerShell.

## The upper bound in one command

```bash
python3 tools/verify.py
```

The command performs steps 0–3. It builds the Rust checker if necessary, checks `SHA256SUMS` and verifies that the class roots cover every first reply by White. It checks all 35 class certificates, compares each output with the expected one, then builds and checks the empty-board certificate. It prints the verdict from the checker. The script implements no certificate rules and need not be trusted. You can also carry out these steps by hand.

Use Python 3.8 or later. The default Rust checker requires Cargo and a linker. With `--checker c` the script compiles the C checker using `gcc` or `cc`. With `--checker python` it stops after the class certificates because the empty-board step is impractical with CPython. On Windows the command is `python tools\verify.py`.

The option `--jobs 4` allows up to four checker processes at once. Two Windows runs with Rust and four jobs on an Intel Core Ultra 9 285H took 13 and 20 minutes, including the build. In the first run, memory committed by all processes together peaked at about 5.4 GB (see [the run record](records/verify-run.json)). Run the Lean proofs, test corpus (step 4) and lower-bound programs (step 5) separately.

## 0. File integrity

```bash
sha256sum -c SHA256SUMS
```

Every line should end in `OK`. The root `.gitattributes` disables line-ending conversion and marks the certificates as binary. The expected outputs use LF line endings.

## Lean lower bound (Section 6.6)

Use native Windows PowerShell, 64-bit CPython and the Windows toolchain for Lean 4.36.0. See [lean/README.md](lean/README.md) for installation and toolchain checks. Both Lean builds run offline once the toolchain is installed.

Start in `lean/`. Use a short path and a new output directory outside the archive. The lower proof needs no certificate files. Choose one of the two commands in this section. The first builds and audits the proof. The second also runs both kernel replays.

```powershell
python -B tools/reproduce_lower.py --out ../../lower-build
```

The command scans the sources, builds `Lower19.Result19`, `Lower19.BoardResult` and `Lower19.Square15`, then checks the theorem statements and axioms. The scan should find 36 native calls in the combined sources. Only the lower decision runs here. On an Intel Core Ultra 9 285H with 64 GiB RAM and Windows 10 x64, the native evaluation took **436.5 seconds** (437 seconds in the paper). The Lean process compiling `Lower19.Result19` reached a peak working set of **1.73 GB** (1,731,735,552 bytes), with 1 GB = 10⁹ bytes. Allow extra time for compilation and audits. The output ends with `Lower19.BoardResult passed.` and the measured resource use.

The five lower theorems use the three standard axioms and one shared computation axiom, `Lower19.checked._native.native_decide.ax_1`. The equivalence theorem `Lower19.Square15.empty_iff` uses only the three standard axioms. For both kernel replays, include `--replay` in the initial command with a fresh output directory.

```powershell
python -B tools/reproduce_lower.py --out ../../lower-build --replay
```

This runs `leanchecker --fresh -v Lower19.BoardResult` for the board results and `leanchecker --fresh -v Lower19.Square15` for the 15×15 equivalence. Each command must exit with code zero. See the [audit records](lean/LowerAudit/output/README.md).

## Lean upper bound (Section 4)

Keep `lean/` next to `certificates/`. Start in `lean/` with a new upper output directory. Run one line at a time and continue only if the preceding command succeeds.

```powershell
$package = (Resolve-Path ..).Path
python -B tools/reproduce_lower.py --prepare-upper --out ../../upper-build
Set-Location ../../upper-build
python -B tools/reproduce.py --step all --source $package
```

The export isolates the upper sources for the 35-class scan. The build checks certificate hashes, compiles the proofs and runs the audits and byte comparisons. The output of `#print axioms upper33` should list exactly `propext`, `Classical.choice` and `Quot.sound` plus 35 computation axioms, one for each class (Sections 4.3–4.4).

The clean rebuild reported in Section 4.3 took about 1 hour 26 minutes on an Intel Core Ultra 9 285H with 16 logical processors and at most 10 classes building at once. The 35 class builds used 11.9 CPU hours in total.

## Lean joint theorem

Return to `lean/`. With both builds complete, run

```powershell
python -B tools/reproduce_lower.py --out ../../lower-build --joint ../../upper-build --replay
```

This checks `bounds19_33`, audits all 36 distinct computation axioms and runs `leanchecker --fresh` on `Bounds19.Joint`. It reuses the compiled results of both bounds. The theorem gives **19 ≤ N ≤ 33** for ordinary play on the 15×15 board.

## 1. Build a checker

One checker suffices for the class certificates. For the empty-board certificate in step 3 choose C or Rust. Running several checkers helps detect an error in one implementation. Set `CHECK` to the command of your choice for the steps below.

**C** uses one source file. Only older versions of GCC require `-std=gnu11`.

```bash
gcc -std=gnu11 -O2 -o gkpc_check checkers/checker-c/gkpc_check.c
CHECK=./gkpc_check
```

**Rust** builds offline with Cargo.

```bash
(cd checkers/checker-3 && cargo build --release --offline --locked)
CHECK=checkers/checker-3/target/release/gkpc-check3
```

**Python 3** needs no build step. The checker was tested with 3.12 and 3.13.

```bash
CHECK="python3 checkers/checker-py/gkpc_check.py"
```

Each checker prints seven lines on standard output for an accepted certificate, and exits with status 0 (accepted), 1 (rejected) or 2 (cannot read the file). The format of the output is in section 7 of `docs/certificate-format.md`.

## 2. Check the 35 class certificates

```bash
for f in certificates/classes/*.gkpc; do
  c=$(basename "$f" .gkpc)
  $CHECK "$f" > "out-$c.txt"
  cmp "out-$c.txt" "certificates/expected/$c.txt" && echo "$c ok"
done
```

Expect 35 lines ending in `ok`. Each output must match the expected file byte for byte, with `ACCEPT root_bound=b` on the last line and b ≤ 31. On an Intel Core Ultra 9 285H, checking one class takes about 10–40 seconds in Rust, 1–4 minutes in C and 1–3.5 hours in Python. Slower machines need more time.

Next check the roots and coverage of the certificates.

```bash
python3 tools/class_roots.py --all certificates/classes/*.gkpc
```

The command prints one line per file. Every root must contain Black H8 and one white stone, with Black to move. The eight symmetries fix H8. Applying them to the 35 white stones must cover all 224 possible replies to H8, with no reply covered by two files. The last line gives the number of replies per class. The command exits with status 0 only if all these checks pass.

## 3. Build and check the empty-board certificate

```bash
python3 tools/whole_board.py empty-board.gkpc certificates/classes/*.gkpc
sha256sum empty-board.gkpc
```

Expect `69d4bb6a542f51789fbb139bf46636bbea988e53918635c5da15fcbd02836c0a` for a file of 157,296,171 bytes. The script writes a new root with Black's move H8. Its table maps each of White's 224 replies to the appropriate class certificate. The class nodes follow with renumbered references. The script refuses inputs that fail to cover each reply exactly once. The proof does not rely on this script. Run a checker on the assembled file.

```bash
$CHECK empty-board.gkpc > out-empty.txt
cmp out-empty.txt certificates/expected/empty-board.txt && echo ok
```

The Rust checker needs about 10–20 minutes and 5 GB of memory (9 minutes on one performance core of an Intel Core Ultra 9 285H). The C checker needs about 1 hour and 1.1 GB. Checking this file in CPython is impractical.

An accepted certificate proves a win from its own root position. Line 3 of the output must therefore begin

```
root side=black black=0 white=0
```

that is, the root is the empty board with Black to move, and the last line must be `ACCEPT root_bound=33`. Together with the soundness theorem of the rules document this is the theorem N ≤ 33.

## 4. Test corpus (optional)

```bash
python3 tests/compare.py --set all -- $CHECK
```

The comparison covers 1,301 certificates (1,051 generated cases and 250 from real runs). See [tests/README.md](tests/README.md) for the expected outputs.

`python3 tests/broken_checkers.py` runs six deliberately broken copies of the Python checker on the generated cases and checks that each is caught by at least one of them (a few minutes).

## 5. Lower-bound cross-checks (optional)

Run the [lower-bound programs](lower-bound/README.md) separately. `tools/verify.py` does not invoke them.

### N ≥ 13 (Appendix D)

Use a compiler with OpenMP support. Omit `-fopenmp` for a single-core run.

```bash
gcc -std=gnu11 -O2 -fopenmp -o lb13 lower-bound/lb13.c
./lb13 0
```

The last three lines should read

```
positions after ply 8: 388547172
Black wins by ply 11: 0
strategy violations: 0
```

The run takes about 100 seconds on four cores and 8 minutes on one. The control `./lb13 1` reports Black wins when White plays without the strategy.

### N ≥ 19 on the infinite board (Section 6.4)

Follow [lower-bound/plane19/README.md](lower-bound/plane19/README.md) for the full PowerShell sequence. Use `g++ -std=c++17 -O3` to build `plane19.cpp`. In a fresh working directory, run the C++ executable and then `plane19.cjs` under Node.js, both with `--dump`. Run `compare.cjs` and `openings.cjs` under Node.js from that same directory. Compare the counts and hashes with [the stored outputs](lower-bound/plane19/output/). The two dumps together take about 145 MB.

For the independent computation, start in `lower-bound/plane19/` on native Windows and run

```powershell
rustc --edition 2021 -O plane19_verify.rs -o plane19_verify.exe
.\plane19_verify.exe --threads 4
```

Expect `27 checks, 0 failed`, a final `PASS:` line and exit status 0. The 22 informational comparisons are separate from that verdict. The recorded output is in [run.out](records/plane19-verify/run.out).

### N ≥ 19 on the 15×15 board (Section 6.5)

From the archive root, use a recent Node.js and a Rust compiler.

```bash
cd lower-bound/lb19
node lb19_check.js
node lb19_crosscheck.js
rustc -O lb19_verify.rs -o lb19_verify
./lb19_verify
```

The first program ends with `PASS: White can prevent Black from winning with nine stones. N >= 19.` The second ends with a record containing `PASS: the alternate construction and all seven adjacent replies passed.` The third ends with `PASS: N >= 19`. Each takes well under a minute. In the control `./lb19_verify --white-passes-first` White passes on the first move. Expect a line beginning with `FAIL:` and exit status 1.
