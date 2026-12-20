# The weave: queue 0's draws translated on worker threads, woven back in order (KYTY_WEAVE, on by default)

With the weave the GPU thread's main work, turning queue 0's table draws into Vulkan calls, is shared with worker
threads. Workers make runs of draws ahead of the GPU thread; the GPU thread keeps the stream's order, checks what each
run relied on, and splices the runs that pass into its own command buffer between the draws it makes itself. It runs by
default wherever its start gates let it (section 6); `KYTY_WEAVE=0`, a PC the gates turn away, and the Steam Deck
build run mode 0, upstream's path with the small additions section 9 lists. The weave and mode 4 (`KYTY_SPECULATE=4`,
docs/PARALLEL-TRANSLATION.md) take turns: one parallel path at a time (section 5). It changes nothing the shader
recompiler emits.

## 1. How it works

The parts, in the order a draw meets them (`src/local/weave.h` has the same overview; the code is in
`src/local/weave*.inc`, `weave.cpp` and the table path's `table-xpr.inc`):

1. **The reader** (thread `Kyty.WeaveRead`). `GuestGpu::Enqueue` hands it each queue-0 graphics submission as it feeds
   the scout. It copies the commands, walks the copy ahead of the GPU thread with the real register handlers and cuts
   the stream into **parcels** of up to `KYTY_WEAVE_CALLS` table calls. A parcel ends early at a packet only the GPU
   thread can run. At each parcel's first draw the reader keeps the registers. It reads on past frame resets, past
   draws a handler makes and past waits. When it loses step (a submission it never got, a packet it cannot follow), the
   GPU thread posts its own registers at its next draw and the reader starts again from them. This is a second walk of
   the packets, on a copy, ahead of the GPU thread's own.
2. **The workers** (threads `Kyty.Weave1` to `Kyty.Weave8`). A worker takes a parcel and makes its draws with the table
   path's own functions, compiled a second time under a worker policy (`Weave::Worker`; the GPU thread's instantiation,
   `Weave::Ordered`, is today's code). A worker reads the GPU thread's caches and writes only its own state. Where the
   GPU thread's code would change something shared, a worker keeps a private answer, notes a **need** (an upload, a
   layout, a stamp) for the GPU thread, or gives the draw up: a **hole**. It reads a pipeline's handle once, at the
   bind; a handle that reads null (the pipeline was evicted while idle) makes the draw a hole, so no bind of a null
   handle is recorded. It records its Vulkan calls **apart**, into a buffer of its own, through a marker command buffer
   that no driver hands out, and writes its blocks and small copies into a 1 MiB **slab** of its own 16 MiB upload
   ring. The calls between two holes form a **strand**; strands also
   break every 1,024 draw packets (a **stretch**, by which needs are grouped). At the parcel's end the worker condenses
   its notes into lists for each strand and a register log.
3. **The GPU thread's turn.** The GPU thread walks the stream in order as today. At a parcel's first draw it **opens**
   the parcel: the worker is done (or will be within 20 µs by its pace), its start registers equal the GPU thread's
   (`operator==` on the `HW::` register structs), no pipeline was evicted since its worker began, and nothing it read
   has moved since then: the mapping, shader registrations at its programs, an image start inside a range it bound,
   the device-address table, the linear copies it read through, and the scout's write ring over its pages. Then at
   each strand's first draw:
   1. it does the stretch's needs with today's functions;
   2. it tests the strand once from its lists: the free log, the pipeline handles its binds recorded, and the
      registration, mapping and resolution gates, where each range or item is asked about from the epoch of the first
      draw that holds it; with frame generation on, the frame's first G-buffer draw while the frame has no camera, which
      the GPU thread makes itself so its hook reads the camera. When a test fails it finds the first draw that failed
      and keeps the strand's prefix before it; the rest of the strand is made by the GPU thread;
   3. at a strand that follows a hole, or one spliced late (the GPU thread's own draws took its start, so it is spliced
      from a later draw that binds its own pipeline), it compares its registers whole with the worker's there (the
      strand's start image, brought to a late part's draw by the register log) and cuts the strand on a difference;
   4. it does the strand's **actions**: constants the guest wrote copied again, CPU-written index ranges uploaded,
      CPU-written sampled images refreshed, the depth clear the strand's first pass makes, the layouts;
   5. it begins the render pass and **splices** a **part** of the strand into its own stream, stamps what the part used
      and forgets what it had bound;
   6. it skips the part's packets: the last write of each register block from the register log, the opcode counts and
      `CompleteDraws`, the scout's draw numbering, and the draw-state observer invalidated. While the write guard is
      armed (`KYTY_WRITE_GUARD=1`) no register log is made and each spliced packet is passed as the loop passes a table
      draw.
4. **Holes.** A hole, the rest of a cut strand and any draw a worker never reached go through the packet's handler and
   today's table path, into the same command buffer, between the spliced parts. A handler's draw inside an open parcel
   is watched: if it changes the registers, the parcel closes.
5. **The replay.** `Kyty.Record`, the recording worker, replays each spliced part as soon as it is published, writing
   the real command buffer over each call's marker, and carries on from where the last part of the same strand stopped.

**Why the workers' reads are safe.** Every unlocked read a worker makes of a shared container carries a comment
naming what makes it safe. The GPU thread changes what workers read (pairs, variants, sets, draw states and their maps)
only inside a `Weave::Hold`, a **safepoint**: it waits until no worker is inside a draw and keeps them out until it
ends. A worker never waits for the GPU thread inside a draw without limit, so the GPU thread's wait is one draw at
most: it spins briefly, then sleeps until the worker leaves the draw, which wakes it (the GPU thread runs above the
normal priority, and with the core placement off a worker may share its CPU). The reader and a worker wait for the
texture cache's lock at most 5 µs (`AskWait`): still held then, the question
gets the answer that declines (for a worker a hole or a need; for the reader, which asks the texture cache as it reads
a linear copy's source, the copy left undecoded). The GPU thread notes each pair, set and draw state it frees or rebuilds in place in a **free log**; an
object freed since a parcel began cuts its strand at the object's first draw. A retired buffer or image slot is
erased (`EraseRetired`) only once no worker that may have found it is still inside that draw. A retired image keeps
its id alive until then, and a set or a draw state still names it, so each retired image slot `EraseRetired` asks
about is published as retiring, by its full id (index and generation), before the slot's stamp; a worker's draw begun
after that leaves the image to the GPU thread. While all 64 retiring entries are taken, a slot asked about is kept,
with no stamp, until an ask finds an entry free. A pipeline evicted while idle is counted after its handle is
cleared, with release order, and a parcel whose count moved is not opened.

## 2. Running it

It runs by default (`run.cmd`, or the launcher with its Experimental "Parallel translation (weave)" on, as it is by
default); `-Set KYTY_WEAVE=0` turns it off. Check the log before trusting a number:
- the `Performance switches:` line names, unless placement is off, `KYTY_RENDER_CORE=<cpu>` (the first CPU of the GPU
  thread's core: 2 on an 8-core CPU with SMT);
- at the first draw: `Weave: on (KYTY_WEAVE=1): 8 workers, 128 calls a parcel, the GPU thread's core
  KYTY_RENDER_CORE=auto`, then lines for its own switches (section 3), each with its value;
- right after it, `Weave: pocos hilos: <n> CPUs logicas de rendimiento, tabla ..., workers con prioridad baja|normal ...,
  arbitro encendido|apagado ...` (the few-threads table, the workers' priority and the arbiter, section 4b);
- no `Weave:` stand-down line (section 6).

The counters (section 8) are read with the live command `measure <s>`. They are counted once a parcel or a strand,
never per draw.

## 3. Switches

The first table's are read once at start-up. The three `KYTY_WEAVE*` rows are switch rows of
`src/local/performance-switches.h`: an out-of-range value ends start-up, as for every row there. `KYTY_RENDER_CORE` is
read by `KeepRenderCoreAlone` (`src/local/local-platform.cpp`): a value it cannot use (a number outside 1-63, other
text, or `auto` with no core to keep) keeps no core and does not end start-up. The two CPU lists are read as upstream
reads them.

| switch | values, default | what it does |
|---|---|---|
| `KYTY_WEAVE` | 0 or 1, 1 (the Steam Deck build 0) | The weave on (1) where its start gates let it (section 6), or off |
| `KYTY_WEAVE_WORKERS` | 0 (auto) or 1-8, 0 | The workers. Auto: the logical CPUs of the performance cores less 8, at most 8 (8 on 16 logical CPUs, 4 on 12). With the few-threads table (`KYTY_WEAVE_POCOS`, Windows): 10-11 logical CPUs 3, 8-9 2, under 8 the weave stands down (on 6 the model gives +0.4 to -1.0 ms and the kept core leaves the game 4 CPUs of 6: not shown to gain); without it (Linux, or `KYTY_WEAVE_POCOS=0`) auto under 2 stands it down, as before. A number set here lifts that check. Where the core classes are not known every core counts |
| `KYTY_WEAVE_POCOS` | 0 or 1, 1 on Windows (Linux: 0) | The few-threads table above (`src/local/weave-pocos-hilos.h`). Under 12 logical CPUs of the performance class it also sets the next two switches' defaults; 0 is the table and the defaults of before. 12 or more: nothing changes |
| `KYTY_WEAVE_PRIORIDAD` | 0 or 1, 1 with the few-threads table under 12 logical CPUs, else 0 | The workers at `THREAD_PRIORITY_BELOW_NORMAL`: they give way to the game's threads. A safepoint or a pause that has to sleep for a worker inside a draw raises it to `HIGHEST` until it leaves (a count and a lock a worker, so two waits never undo each other) |
| `KYTY_WEAVE_ARBITRO` | 0 or 1, 1 with the few-threads table under 12 logical CPUs, else 0 | The arbiter: section 4b |
| `KYTY_WEAVE_CALLS` | 16-1024, 128 | The table calls in one parcel |
| `KYTY_WEAVE_ADAPT` | 0, 1 or 16-1024, 0 (to be decided by the `[weave] ritmo` line's cost to decide a parcel) | With the GPU thread near the reader (under workers x `KYTY_WEAVE_CALLS` calls of published parcels ahead of it), parcels of `KYTY_WEAVE_CALLS` / 2 calls (1) or of the number given, so a worker ends one before the GPU thread gets there; 0 cuts at `KYTY_WEAVE_CALLS` only. Only where the reader cuts changes |
| `KYTY_WEAVE_WAIT` | 0, 1 or 21-200, 1 | The GPU thread's wait at an open for a worker still on the parcel, by the worker's pace: up to min(cap, 0.3 us a draw of the parcel), never under 20 us; 1 is a 50 us cap, 0 the 20 us of before |
| `KYTY_WEAVE_WAKE_ONE` | 0 or 1, 1 | A parcel published wakes only the worker blocked for it (its own wake and ticket), not every sleeper; 0 wakes them all |
| `KYTY_WEAVE_INFORME` | 0 or 1, 1 | The two `[weave]` lines every 5 s (section 8): counts only, nothing done differently; 0 counts nothing |
| `KYTY_RENDER_CORE` | `<cpu>` (1-63), `auto`, `off` or 0 | The GPU thread's core kept for it alone (section 4). Unset: `auto` while the weave runs, else not kept (the Steam Deck build keeps its 2) |
| `KYTY_RENDER_CPUS` | a CPU list | Upstream's, unchanged. When it is set, an unset `KYTY_RENDER_CORE` stays unset under the weave (the GPU thread was placed by hand) |
| `KYTY_RECORDING_CPUS` | a CPU list | Upstream's, unchanged. With the core kept, it must leave that core out: a thread's own mask wins over the process's default CPU set |

The weave also needs, at their defaults: `KYTY_SCOUT=1` (its write ring), `KYTY_VULKAN_RECORDING`,
`KYTY_TABLE_XPR` and `KYTY_NATIVE_XPR`.

**The weave's own switches.** Each is a live switch (`src/local/live-switch.h`: the variable at start-up, `set <name>
<value>` later). Unset, each takes the value below while the weave runs and 0 without it
(`LiveSwitch::BaseValues`): a run the gates turn away, or one with `KYTY_WEAVE=0`, is mode 0 with every one of them 0.
Set, the value set holds either way. 0 turns a piece off, and each was measured on and off. Secondaries, off by
default, are not shown to be exact: they rely on the dynamic state recorded again after each executed secondary, for a
driver that skipped a set after one (`weave_secondaries_resync`, 1).

| switch (live name) | with the weave | what it does |
|---|---|---|
| `KYTY_WEAVE_LOG_BLOCKS` (`weave_log_blocks`) | 1 | A worker's register log compares whole blocks at fixed sizes |
| `KYTY_WEAVE_TURN_NOTES` (`weave_turn_notes`) | 1 | The turn keeps notes of the targets and transits in place and skips placing them again |
| `KYTY_WEAVE_PAGE_CHAINS` (`weave_page_chains`) | 1 | A worker keeps its reads by page and sorts only the pages |
| `KYTY_WEAVE_KEEP_DIRTY` (`weave_keep_dirty`) | 3 | Bits: 1 a worker takes a buffer over CPU-written pages and the turn uploads it; 2 a buffer judged by its own pages |
| `KYTY_WEAVE_TOUCH_ONCE` (`weave_touch_once`) | 1 | At a parcel's open, each buffer it took touched once |
| `KYTY_WEAVE_REGION_EPOCHS` (`weave_region_epochs`) | 1 | The strand test reads a tracker region's CPU epoch once |
| `KYTY_WEAVE_TURN_CUTS` (`weave_turn_cuts`) | 15 | Bits: 1 slabs reclaimed less often; 2 a worker's list of CPU-index draws; 4 a strand's firsts marked for the layouts; 8 a spliced part's counts added once an opcode |
| `KYTY_WEAVE_TURN_LISTS` (`weave_turn_lists`) | 2 | 2: a marked part's layouts walk the worker's events (with turn cuts' bit 4); 4: the events checked against the marks |
| `KYTY_WEAVE_DRAW_INDIRECT` (`weave_draw_indirect`) | 1 | The GPU thread's `DRAW_INDIRECT` of GPU-written arguments made a table draw; 2 checks its record |
| `KYTY_WEAVE_CONTRACT` (`weave_contract`) | 1 | A strand's layouts placed at its first draw from the image ranges its draws bring; 2 verifies them, 3 with planted moves |
| `KYTY_WEAVE_SECONDARIES` (`weave_secondaries`) | 0 | 1: whole strands recorded by their workers as secondary command buffers, executed in place of their replay. Needs `VK_KHR_maintenance7`, enabled at the device's creation only where the weave will run and this reads 1 |
| `KYTY_WEAVE_LEAN_MAKE` (`weave_lean_make`) | 5 | Bits: 1 the parcel end's lists deduplicated by hash; 4 a worker's draw-state key from the observer's changes; 8 with 4 both keys compared |
| `KYTY_HOT_CONSTANTS` (`hot_constants`) | 1 | Pages the pointer-read syncs upload frame after frame left CPU-dirty for a lease (`src/local/hot-constants.h`) |
| `KYTY_RESULT_SNAPSHOTS` (`result_snapshots`) | 2 | Small GPU results the game reads back copied behind its barriers and served at its read fault (`src/local/result-snapshots.h`) |
| `KYTY_ARGS_UPLOAD` (`args_upload`) | 1 | Small CPU-written indirect draw arguments uploaded before the GPU thread reads them |
| `KYTY_SELF_SERVE` (`self_serve`) | 1 | A game thread's read of GPU results served on its own thread from a completed copy-feedback slot; 2 checks it, 3 with planted differences |

**On Linux** more settings follow the weave, outside the table:
- `KYTY_WEAVE_TABLE_READS` (`weave_table_reads`) and `KYTY_WEAVE_WORKER_READS` (`weave_worker_reads`), 1 when unset
  and read only by the workers (`src/local/weave-reader.inc`): a register table read once through the backing view,
  and backing reads without the reader slot;
- the userfaultfd write watch, `KYTY_UFFD_WP=1` and `KYTY_UFFD_MINOR=2` when unset, where the weave is foreseen to
  run (section 6);
- `KYTY_LINUX_UPLOAD_CPU`: the upload worker alone on a CPU beside the GPU thread's core, where the weave runs on 12 or
  more logical CPUs of the performance class, unless `KYTY_RECORDING_CPUS` placed it.

## 4. Placement

While the weave runs, the GPU thread gets one physical core to itself, as `KYTY_RENDER_CORE` already did on Linux:
- **Which core** (`auto`): the lowest-numbered core of the performance class that isn't CPU 0's, which takes most
  interrupts on Windows. CPUs 2 and 3 on an 8-core CPU with SMT. On a hybrid Intel part `run.cmd` places the GPU
  thread on the P-cores (`KYTY_RENDER_CPUS`), so no core is kept (section 3's table); asked for with
  `KYTY_RENDER_CORE=auto`, it is a P-core.
- **Windows** (`src/local/local-platform.cpp`, `KeepRenderCoreAlone`): the topology from
  `GetLogicalProcessorInformationEx`. The GPU thread is pinned to both CPUs of its core, and the process's default CPU
  set becomes every other CPU of the process. Every thread without a CPU set or mask of its own takes it: the game's,
  the driver's, the recording and upload workers, the reader and the workers, those made later too. Helpers that call
  `AvoidCpuList` keep off the core as well.
- **Linux**: upstream's body (the GPU thread on its CPU, `Kyty.CoreKeeper` moving other threads off the core every
  250 ms), with `auto` read from the sysfs topology and the performance class from `/sys/devices/cpu_core/cpus` where
  there is one. Each weave thread leaves the GPU thread's CPUs it was born on (`AvoidCpuList`).
- **No worker or the reader is pinned.** The GPU thread's core stays whole under the few-threads table too: in the model
  (`tools/weave-sim-pocos-hilos.py`) a weave thread on its SMT sibling slows the GPU thread more than it saves it at any
  SMT cost from 10 to 30 %, since a worker spends ~1.7 us a draw where the GPU thread's own draw is ~0.58 us.

## 4b. Few threads: the arbiter (`KYTY_WEAVE_ARBITRO`)

Under 12 logical CPUs the weave only gains where the game leaves CPU free, which depends on the CPU and the scene. The
arbiter measures it in the session, on the GPU thread at each queue-0 submission (`weave-order.inc`,
`WeaveArbiterWantsOn`; the logic in `weave-pocos-hilos.h`, tested by `tools/weave-pocos-hilos-test.cpp` and
`tools/weave-pocos-hilos-mutantes.sh`):
- 1,800 frames after the weave starts, and only while the scene has load (6,000 table draws a frame or more, no frame
  over 50 ms in a 60-frame look), it runs pairs of 90-frame windows without and with the weave, in ABBA order, the
  first 20 frames of each not counted. A window without the weave is the live mode-4 pause (`WeavePause`), and the one
  with it its resume, between submissions.
- Each window: the render thread's busy time a frame (the frame less its wait for the game's work,
  `LiveControl::g_render_idle_ns`), the frame time, the table draws a frame and the longest frame. A pair counts when
  both windows have the load, no frame over 50 ms and draws within 15 % of each other.
- With 4 pairs: the weave stays on if the median render-thread gain is 3 % or more and the frame time is not worse by
  more than 1 %; otherwise it stays paused for the session and the GPU thread's core goes back to every thread
  (`ReleaseRenderCore`, as with `KYTY_WEAVE=0`). After 24 pairs that don't count it gives up and leaves the weave on.
- Lines: `[weave] arbitro: par medido | sin weave: ... | con weave: ...` for each pair, then `[weave] arbitro: SE QUEDA
  ENCENDIDO ...` or `[weave] arbitro: SE APAGA el resto de la sesion ...`.
- `KYTY_RENDER_CORE=off` turns placement off under the weave. `KYTY_RENDER_CORE=auto` asks for it in any mode.

**A changed meaning on Windows.** Before this change `KeepRenderCoreAlone` did nothing on Windows, so
`KYTY_RENDER_CORE=<cpu>` had no effect there. Now it keeps that CPU's core in any mode, as on Linux.

The comment at `KeepRenderCoreAlone`'s call in `performance-switches.h` records that a dedicated core made the whole
process slower on Windows. Placement is therefore the weave's default only, never mode 0's. If the
weave stands down after start-up (its checks at the first draw, section 6), the core is given back, as if the weave
had never been asked: the default CPU set and the threads kept off the core get it again. A core `KYTY_RENDER_CORE`
names stays.

## 5. With mode 4

The weave runs only while `KYTY_SPECULATE` is 0. It reads mode 4's switch and nothing else of mode 4.
- `KYTY_SPECULATE=4` in effect after mode 4's own start-up gates: the weave stands down for the whole run. No weave
  thread starts, and a later live `mode 0` doesn't bring it up. When mode 4 stands itself down at start-up (its RAM
  or CPU gate sets `KYTY_SPECULATE` to 0), the weave runs as in a run started in mode 0.
- A run started in mode 0 and switched live to `mode 4`: the change is applied at the top of the GPU thread's loop,
  between queue 0's submissions, and mode 4's threads start there, at the change. In the same pass of the loop, before
  the GPU thread runs any other packet or guest command, it pauses the weave (`Weave: paused while
  KYTY_SPECULATE=4.`, once): every parcel is dropped, the reader stops cutting, every worker is held outside a draw and
  idle, and every slot and slab is released. While the pause waits for the workers, mode 4's threads only read and the
  GPU thread writes nothing. The change sets the table path's switches for mode 4 before the pause; a worker inside a
  draw may read one as it flips, and its parcel is dropped with the rest, nothing of it spliced. Back in `mode 0`, the
  weave resumes at queue 0's next graphics submission and the reader starts out of step.
- The scout keeps running under the weave, which reads its write ring.

## 6. Stand-downs

Each prints one line and the run stays in mode 0.

| when | line |
|---|---|
| `KYTY_SPECULATE=4` in effect after its start-up gates | `Weave: stands down: KYTY_SPECULATE=4 is on (one parallel path at a time). This run stays in mode 0.` |
| no auto workers (under 8 logical CPUs on the performance cores with the few-threads table, under 10 without it) | `Weave: stands down: <n> logical CPUs on the performance cores, under the 8 it needs (KYTY_WEAVE_WORKERS lifts the check). This run stays in mode 0.` (10 without the table) |
| `KYTY_SCOUT=0` (the Steam Deck build's default) | `Weave: needs the scout (KYTY_SCOUT=0). This run stays in mode 0.` |
| the recording or the table path off | `Weave: needs KYTY_VULKAN_RECORDING, KYTY_TABLE_XPR and KYTY_NATIVE_XPR. This run stays in mode 0.` |
| a build without the Vulkan recording (non-x86-64 builds) | `Weave: needs the Vulkan recording (this build has none). This run stays in mode 0.` |
| the scout not running at queue 0's first draw | `Weave: needs the scout (not running at queue 0's first draw); the weave stays off.` |
| its threads could not start | `Weave: its threads could not start (<error>); the weave stays off.` |
| a worker's upload ring not host-coherent | `Weave: worker <n>'s upload ring is not host-coherent; the weave stays off.` |

The last three also free what the start made (the workers' upload rings and views, the reader's and the workers'
processors, the linear-copy records) and give back the GPU thread's core if only the weave kept it (section 4), so
the run goes on in mode 0 as if the weave had never been asked, its own switches 0 again (section 3). The Steam Deck
build leaves it off by default, and would stand it down by both its scout default and its four cores. There is no
memory gate (section 7).

What is decided before the switches are read follows the gates as foreseen from the environment and the CPUs
(`Weave::Predicted`): on Linux, the userfaultfd write watch the weave turns on by default (`KYTY_UFFD_WP`,
`KYTY_UFFD_MINOR`), and, where `KYTY_WEAVE_SECONDARIES=1` asks for them, the device's `VK_KHR_maintenance7` for its
secondaries. A start that fails at queue 0's first draw (the last three lines) keeps them.

Two more lines are reports, not stand-downs: `Weave: the GPU thread has waited <ms> ms at a safepoint (worker <n> in
a draw)`, once a wait passes 1 s and again at each doubling (a freeze would sit there), and the same while pausing.

## 7. Memory

From the sizes in the code:
- the workers' upload rings: 16 MiB each in host-visible upload memory, 128 MiB with 8 workers;
- the apart recording buffers: blocks of 64 KiB, of which up to 512 (32 MiB) are kept free for reuse;
- 512 parcel slots, each with the vectors of its result, kept from parcel to parcel; each parcel holds a copy of its
  submission's commands until it is released;
- the free log (65,536 entries, 512 KiB), the feed ring (1,024 entries) and the linear-copy records (16,384);
- the result snapshots' ring, 8 MiB (2,048 slots of 4 KiB).

Measured, private memory with the weave against mode 0 over twelve stops in six worlds: about 550 MB more on average
(523 MiB), from 167 to 935 MiB by stop, on a build before the pieces of section 3 were added. Mode 0 allocates none
of it. Mode 0 does carry a few fixed static logs beside the caches, which the weave reads (a 24 KiB registration log,
2 KiB of published readbacks, two 6 KiB map logs and a 64 KiB shader log), written only while the weave is enabled,
and the buffer cache's own new state (section 9).

## 8. Counters

Ids `Weave*` in `src/local/live-counters.h`; names as `measure` prints them:

| counter | counts |
|---|---|
| `weave_parcels` | parcels the reader cut and published |
| `weave_parcels_opened` | parcels the GPU thread opened |
| `weave_parcels_refused_registers` | ... refused at the open: the start registers not the GPU thread's |
| `weave_parcels_refused_mapping` | ... the mapping moved over its pages |
| `weave_parcels_refused_shaders` | ... a shader registered at one of its programs |
| `weave_parcels_refused_image_start` | ... an image began inside a range it bound |
| `weave_parcels_refused_bda` | ... the device-address table moved |
| `weave_parcels_refused_copies` | ... a linear copy it read through didn't run as the reader recorded it |
| `weave_parcels_refused_ring` | ... the scout's write ring holds a write over its pages |
| `weave_parcels_refused_freed` | ... the free log turned over since it began (not every free since is known); an object freed since cuts its strand instead |
| `weave_parcels_refused_late` | ... its worker not done within the wait |
| `weave_parcels_refused_capture` | ... at the draw packet: a capture or dump, predicated skipping, the table path off |
| `weave_parcels_gate_skipped` | parcels a worker took while the spin gate was shut (made as when it is open) |
| `weave_strands_spliced` | strands spliced (whole or a prefix) |
| `weave_strands_cut` | strands whose test failed at a draw (the rest made by the GPU thread) |
| `weave_draws_spliced` | draw packets spliced |
| `weave_draws_own` | draw packets the GPU thread made itself inside open parcels |
| `weave_holes` | draws a worker left as holes |
| `weave_holes_buffers` | ... for a buffer it could not take as it is |
| `weave_holes_ring` | ... for its slab or a copy into it |
| `weave_slab_refused` | parcels whose worker found no slab in its ring |
| `weave_safepoints` | holds the GPU thread took while workers ran |

**The `[weave]` lines** (`KYTY_WEAVE_INFORME`, on with the weave), every 5 s from the GPU thread at a queue-0
submission, from the counts since the last ones:
- `[weave] <s> s (<n> fotogramas): ...`: the table draws and the share the workers made (spliced); the GPU thread's draw
  calls inside open parcels and outside any; the parcels published, opened and refused by reason, and passed unopened
  (the GPU thread already past them, or from a reader it no longer trusts); strands spliced and cut, holes, slabs
  refused; per frame, the GPU thread's time inside `WeaveAt` (TSC, timed at 1 call in 8), its spin waiting for a
  worker at an open, and the safepoints (those that waited for a worker inside a draw, their time, the longest).
- `[weave] lector <s> s: ...`: the draw packets the reader read: in published parcels (full at `KYTY_WEAVE_CALLS`, cut
  by a packet, at the submission's end) and in parcels under 16 draws it leaves to the GPU thread; how often it lost
  step; the packets that close parcels, as `NAME short draws/short parcels/published parcels`, the six that leave
  most draws to the GPU thread; the holes by reason; the workers' parcels made, dropped half made, and their busy time.
- `[weave] ritmo <s> s: ...`: the reader's busy time; the parcels refused late, with no worker yet or half made, and
  how much the half-made ones had left by their pace (<50 us, 50-200 us, more); the waits at an open that ended with the
  parcel done (won) or not (lost); the small parcels `KYTY_WEAVE_ADAPT` cut; the GPU thread's cost to decide a parcel.

**The spin gate.** The reader and the workers spin for work only while the spin gate is open (`spin-gate.h`,
`KYTY_SPIN_GATE`), and block otherwise. The gate stops only the spinning: a worker takes and makes its parcel while
the gate is shut too (`weave_parcels_gate_skipped` counts those), since a parcel left is made by the GPU thread, on
the frame's path.

While the weave runs beside the shader prefetch, from the prefetch's start line to its "all" line, the gate stays
shut for every thread that asks it: the weave's reader and workers, the scout, `Kyty.Record` and `Kyty.Upload`. The
prefetch translates on the processors those spins would take. The log says so (`Spin gate: the hand-off workers stop
spinning while the shader prefetch runs beside the weave`, then `... spin as the gate says again`). A prefetch that
never reaches its "all" line keeps the spinning off for the session. `KYTY_SPIN_GATE=0` or `2` is kept as set.

## 9. Mode 0

With `KYTY_WEAVE=0`, or where the gates stand the weave down, mode 0 runs upstream's code with the weave's own switches
0 (section 3), and these additions on the paths it takes:
- Each hook of the weave's is one relaxed load of a plain global (`Weave::Enabled()` or `Weave::Active()`), read
  before any thread-local, or one load of a plain global of the weave's (`ProcessPm4`'s test for the processor the
  weave runs on). The GPU thread's loop pays one such load a pass (the pause at a live `mode 4`).
- The pieces of section 3 test their switches where they would act: self-serve up to four loads at each PM4 packet
  (its switch and three of its state, `BufferCache::SelfServeBetweenPackets`), and a list test and an acquire load
  where the GPU thread would take its serves back (`DrainSelfServed`); hot constants two at each pointer-read
  preparation; result snapshots one at each flip.
- Each write of GPU results into guest memory (`WriteBackGpuOwned` and `ServiceFreedReadback`'s parts) counts itself
  in flight for self-serve, whatever its switch: a sequentially consistent add for each tracker region it spans, one
  fence, and a release subtract after.
- `BufferCache` grows: hot constants' table, self-serve's list, its mutex and 256 in-flight counts, and the result
  snapshots' state (their ring is made only with the weave).

These additions haven't been timed against upstream's own build in mode 0. `ProcessPm4`'s loop is one body,
`ProcessPm4Loop<bool>`, whose `false` instantiation is the loop as it was. The table path's functions are templates on
a policy whose GPU-thread instantiation is today's code; where a worker needed part of an upstream function, that part
was split out read only and the function calls it. In builds with the Vulkan recording the render executor gains a
destructor, which tests one such global. `EvictIdlePipelines`' two adds to its
eviction count use release order (on x86-64 the same locked add as relaxed). Nothing is collected in mode 0. The
weave's code is one more set of functions under the shipped PGO profile, and the templated and split functions lose
their counts until the profile is retrained.
