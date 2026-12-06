# `native/lp-pipeline` — Discovery→Reader→Parser Adapter (MAP-13, C99, NO HALIUM)

READ-ONLY. `Sysfs Discovery (MAP-11) → Candidate Validation → Read-Only Reader (MAP-12) → LP Parser (MAP-08) → Validated Mapping Specification`. **Does NOT change MAP-08/09/10/11/12; no second parser; no DM; no block device; no write; no mount; no `UTROOT`; no Halium/Android/`liblp`/`libdevmapper`/`dmsetup`.** `native_dp_render` (MAP-10) **separate, unchanged, not called; renderer not DM executor; no DM made;** DM executor future separate.

## API
`nlp_config_t{fs,sysfs_block_dir,devnode_root,want_partname,disc_store,disc_cap,reader_factory,reader_factory_ctx,reader_destroy,lp_buffers}`; `nlp_reader_factory_fn(ctx,cand,&lpr_t)->0/!0`; `nlp_reader_destroy_fn`. `nlp_run(cfg,&out)`. `nlp_output_t{status,discovery_status,candidate,candidate_valid,reader_status,lp_error,lp_result,mapping_count}`. `nlp_status_t` `SUCCESS,INVALID_INPUT,DISCOVERY_NOT_FOUND,DISCOVERY_AMBIGUOUS,DISCOVERY_INVALID,DISCOVERY_PERMISSION,DISCOVERY_IO_ERROR,READER_ERROR,PARSER_ERROR,OUTPUT_INCOMPLETE`. `nlp_status_str`. (names `nlp_*`, not `nl_`.)

## Tahap
A discovery `bd_scan_super` (no silent pick; no fallback); validated candidate persis 1 + `devnode_matches`/`is_block`/`found`; **`BD_NOT_FOUND`,`AMBIGUOUS`,`INCOMPLETE`,`INVALID`,`MISMATCH`,`PERMISSION`,`IO_ERROR`→distinct; super-named-but-invalid→INVALID not NOT_FOUND;** no `userdata`/microSD/loop. B reader read-only `lpr_t`→`lpr_make_lp_reader`; bounded; no partial-as-success; I/O propagated `NLP_READER_ERROR`. C `lp_parse_and_map` unchanged; **not reimplemented; `LP_ERR_*`→`NLP_PARSER_ERROR` + `lp_error`; no reinterpretation; `metadata_slot_count=2`≠A/B.** D output `mapping_count==num_mappings`, no partial; `NLP_SUCCESS`.

## Ownership & lifecycle
caller owns `bd_candidate_t disc_store`,`lp_buffers_t`,output `lp_result` buffers; **parser `lp_result` outputs point to caller `lp_buffers_t`; borrowed; valid until caller reuse;** `candidate` **copied** into `out`; reader `lpr_t` caller-factory-owned but pipeline-created-transient + **`reader_destroy` always called on success/failure once created; no leak/double-free/dangling; `reader_factory` doesn't open block in pipeline; no alloc; no global mutable state; no partial.** `lp_result.num_mappings=0` on failure; no DM.

## Testing
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined -g native/lp-pipeline/lp_pipeline.c native/lp-pipeline/test/test_lp_pipeline.c native/block-discovery/block_discovery.c native/lp-reader/lp_reader.c native/lp-parser/lp_metadata.c native/lp-parser/sha256.c` → **PASS=22 FAIL=0**. synthetic sysfs + synthetic LP10 regular-file; **not Redmi; no physical block; no raw super; no runtime.** MAP-09 160/160 + MAP-11 64/64 + MAP-12 39/39 retained. no DM; no pin change.
