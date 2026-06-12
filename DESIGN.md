# Subroutine Support for DDC

## Overview

Add subroutine (callable block sequences) support to the DDC runtime.
Subroutines allow the main program (or another subroutine) to branch into a
different set of blocks, passing IO instances as parameters.

## New Block Types

| Type ID | Constant               | Purpose                           |
|---------|------------------------|-----------------------------------|
| 200     | `DDC_TYPE_CALL`        | Invokes a subroutine              |
| 201     | `DDC_TYPE_RETURN`      | Returns control to the caller     |
| 202     | `DDC_TYPE_SUBROUTINE`  | Marker block wrapping a subroutine|

## New IO Type

| IO ID   | Constant         | Purpose                                    |
|---------|------------------|--------------------------------------------|
| 50      | `DDC_IO_PARAM`   | Parameter IO type used inside sub bodies   |

## Program Layout

```
[main block 1]
[main block 2]
[END]                              ← main program terminator
--- subroutine area ---
[SUBROUTINE marker: sub_id=1]      ← wrapper: length covers body + RETURN
  [body block 1]                   ← references DDC_IO_PARAM IOs
  [body block 2]
  [RETURN]
[SUBROUTINE marker: sub_id=2]
  [body block 1]
  [RETURN]
```

The main loop never enters the subroutine area — only a CALL block jumps there.

## Subroutine Marker Block

- `num_io = 0`
- Config: `uint32_t sub_id`
- No runtime handler (skipped by the processor loop)

## CALL Block

- `num_io = 0` (all parameter info lives in config to avoid variable-IO-count issues)
- Config layout:
  ```
  uint32_t sub_id;         // which subroutine to call
  uint8_t  num_params;     // how many parameter mappings follow
  ddc_io_t params[];       // caller's IO instances (io_id, instance, flags)
  ```
- No runtime handler — the processor loop handles CALL directly

## RETURN Block

- `num_io = 0`, `state_size = 0`, no config
- No runtime handler — the processor loop handles RETURN directly

## Context Structure Changes

```c
struct ddc_call_frame {
    uint8_t const *ret_prog;    // resume position in caller
    uint8_t       *ret_state;   // resume state pointer in caller
    uint8_t       *sub_state;   // this invocation's private state
    ddc_io_t      *param_map;   // pointer into CALL's config data
    uint8_t        param_count;
};

#define DDC_MAX_CALL_DEPTH   8
#define DDC_MAX_SUBROUTINES 32

struct ddc_context {
    // ... existing fields ...

    // Subroutine table (built during init)
    uint8_t const *sub_bodies[DDC_MAX_SUBROUTINES];  // body start offset
    size_t         sub_body_sizes[DDC_MAX_SUBROUTINES]; // body byte lengths
    size_t         sub_state_sizes[DDC_MAX_SUBROUTINES]; // total state per body
    size_t         sub_count;

    // Call stack
    struct ddc_call_frame frame_stack[DDC_MAX_CALL_DEPTH];
    size_t                frame_depth;
    // Context pointer for param IO resolver
    bool                  return_pending;  // set by loop after RETURN
};
```

## Init Changes (ddc_init)

After initialising the main program (existing logic):

1. Scan from `END` block to end of buffer.
2. For each `DDC_TYPE_SUBROUTINE` marker:
   - Record `sub_bodies[id]` = first byte past the marker header
   - Scan body blocks (until `DDC_TYPE_RETURN`) to compute:
     - `sub_body_sizes[id]` = byte length of body
     - `sub_state_sizes[id]` = sum of `state_size` for each body block
3. Pre-allocate `state_stack` buffer:
   - `state_stack = alloc(DDC_MAX_CALL_DEPTH × max_sub_state)`
   - Each frame gets a slice: `state_stack[depth]`

## Processor Loop (ddc_program_run)

```
while pos < end:
  hdr = *pos

  if hdr.type_id == END:                        break outer
  if hdr.type_id == SUBROUTINE:                 pos += hdr.length; continue   # skip marker

  if hdr.type_id == RETURN:
    if frame_depth == 0:                        break outer  # unbalanced return
    depth--; restore ret_prog, ret_state;       continue

  if hdr.type_id == CALL:
    parse config → sub_id, num_params, params[]
    depth++; frame.ret_prog = pos + hdr.length
    frame.ret_state = state; frame.sub_state = state_stack[depth]
    frame.param_map = params; frame.param_count = num_params
    pos = sub_bodies[sub_id]; state = frame.sub_state
    continue

  type = find_type(hdr.type_id)
  type->handler(hdr, state, read_io, write_io, io_arg)
  pos += hdr.length; state += type->state_size
```

## IO Parameter Routing

The `DDC_IO_PARAM` IO type is registered with `io_ctx` pointing to the context.

```c
static int32_t param_read(void *io_ctx, ddc_instance_t instance) {
    ddc_context_t *ctx = io_ctx;
    if (ctx->frame_depth == 0) return 0;
    struct ddc_call_frame *frame = &ctx->frame_stack[ctx->frame_depth - 1];
    if (instance >= frame->param_count) return 0;
    ddc_io_t const *caller_io = &frame->param_map[instance];
    ddc_io_type_t const *t = ddc_find_io_type(caller_io->io_id);
    if (!t) return 0;
    return t->read(t->io_ctx, caller_io->instance);
}
```

Similarly for `param_write`.

## Builder Changes

### ddc_builder_add_subroutine()

```c
ddc_error_t ddc_builder_add_subroutine(
    ddc_builder_t   *builder,
    uint32_t         sub_id,
    ddc_populate_fn  populate,
    void            *user_data);
```

- Adds the subroutine AFTER any existing `END` block in the builder's entries
- Auto-inserts `SUBROUTINE` marker with `sub_id` in config
- Calls `populate` to add body blocks
- Auto-appends `RETURN` block

### ddc_builder_load_subroutine()

```c
ddc_error_t ddc_builder_load_subroutine(
    ddc_builder_t *builder,
    const char    *filename,
    uint32_t       sub_id);
```

- Opens `.sub` file, reads it via raw binary loader
- Remaps the subroutine ID

## File-Based Subroutine Library

A `.sub` file is a minimal binary blob:
```
[SUBROUTINE marker: id=0 (placeholder, remapped on load)]
[body block 1]
[body block 2]
[RETURN]
```

Users can build a library of `.sub` files containing reusable logic.

## Subroutine Format (`.sub` files)

Same binary format as a program fragment: marker → body blocks → RETURN.
The file extension is `.sub`. The raw serializer can save/load these.

## Implementation Order

- [x] Step 1: Create this design document
- [ ] Step 2: Add type/IO constants to headers
- [ ] Step 3: Write block type defs (call, return, subroutine)
- [ ] Step 4: Write param IO type
- [ ] Step 5: Extend context struct + private header
- [ ] Step 6: Modify processor loop
- [ ] Step 7: Modify init to scan subroutines
- [ ] Step 8: Extend builder
- [ ] Step 9: Add file load support
- [ ] Step 10: Wire into build system + registration
- [ ] Step 11: Tests
- [ ] Step 12: Build verification

## Error Codes

```c
DDC_ERROR_CALL_DEPTH_EXCEEDED,    // frame_stack overflow
DDC_ERROR_SUBROUTINE_NOT_FOUND,   // unknown sub_id in CALL
DDC_ERROR_RETURN_WITHOUT_CALL,    // unbalanced RETURN
```
