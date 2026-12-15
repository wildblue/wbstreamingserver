# Recording recovery and partial files

## Current behavior

The recorder writes MPEG-TS segments to a `.partial` path while the worker is recording. A successful graceful segment close writes the muxer trailer and promotes the file to its final `.ts` name.

If a muxer write fails or the worker aborts a segment, the output remains `.partial`; it is not promoted to a completed recording. A process crash can also leave a `.partial` file because normal finalization did not run.

On startup, the recorder currently **preserves existing `.partial` files unchanged**. It does not automatically rename, delete, truncate or attempt to repair them. This is intentional: a file that happens to be decodable may still be truncated, and automatic promotion could misrepresent an incomplete capture as complete.

## Operator guidance

1. Preserve the original `.partial` file; do not overwrite or rename it to `.ts`.
2. Inspect a copy with `ffprobe` and an independent decode attempt.
3. If the copied stream can be remuxed, write the result to a new filename and retain the original.
4. Label any recovered output as recovered/incomplete unless the capture boundary and timestamps can be independently established.

Example inspection commands:

```sh
ffprobe -v warning -show_format -show_streams interrupted.ts.partial
ffmpeg -v warning -i interrupted.ts.partial -map 0 -c copy recovered.ts
```

A successful probe or remux does not prove that the entire intended recording was captured.

## Not yet implemented

There is no automated partial-file scanner, validator, recovery command, crash-restart test using a terminated child process, or guarantee that all partial files are recoverable. The current regression test only verifies that startup leaves a pre-existing partial file untouched and does not auto-promote it.

Future recovery tooling should operate on a copy, preserve the original, validate timestamps and decode continuity, and create a distinct recovered output. It must never silently convert a partial file into a normal completed recording.
