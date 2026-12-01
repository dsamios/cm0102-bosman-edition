# Bench of 15: engine sites that depend on 20 players a side

Generated 2026-11-26 by reading the original (capstone on clean 3.9.68 cm0102.exe) and build-b15/recomp/gen. Proposals assume the inserted layout; the append layout of docs/research/2026-11-26-bench-15-progress.md changes the expressions, not the sites. Coincidental 20s are listed at the end.


#### 0x6b4360 MATCH_DAY::play_matches

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6b4a48 | `push 0xf63b` | ENGINE ALLOC (PATCH) | `0xf63b -> rt_bench_engine_bytes()` |  |

#### 0x6b5260 match_day_start_watched_match

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6b52fe | `push 0xf63b` | ENGINE ALLOC (PATCH) | `0xf63b -> rt_bench_engine_bytes()` |  |

#### 0x6b5a70 MATCH_DAY::start_next_background_match

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6b5bc6 | `push 0xf63b` | ENGINE ALLOC (PATCH) | `0xf63b -> rt_bench_engine_bytes()` |  |

#### 0x6b6970 match_day_drop_viewer_and_finish_match

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6b6b00 | `push 0xf63b` | ENGINE ALLOC (PATCH) | `0xf63b -> rt_bench_engine_bytes()` |  |

#### 0x6b7f20 CM3_MATCH_ENGINE::init_match

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6b899b | `lea edx, [ebx + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6b8ca5 | `lea eax, [ebx + ecx*2 + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6b8ce4 | `mov dl, byte ptr [ebx + ecx*2 + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6b8ceb | `lea eax, [ebx + ecx*2 + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6b8dc6 | `lea edx, [ebx + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edx = ebx + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6b928d | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6b95b7 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6b96e5 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6b9725 | `cmp eax, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6b98c0 CM3_MATCH_ENGINE::run_match_steps

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6b99b3 | `mov ecx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6b9bf7 | `push 0x14` | RANDOM SLOT rand(20) (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6b9c1c | `lea eax, [eax + edx*4]` | INDEX side*20+slot (INSN) | `eax = eax + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6b9c67 | `lea eax, [eax + edx*4]` | INDEX side*20+slot (INSN) | `eax = eax + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6b9f06 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6b9f22 | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6b9f28 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6b9fde | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6b9ffa | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6ba000 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6bac40 CM3_MATCH_ENGINE::award_pending_foul

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bb0d9 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bb0f3 | `lea edi, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6bb6a9 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bb6c3 | `lea edi, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |

#### 0x6bb8d0 CM3_MATCH_ENGINE::scale_side_anger_from_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bb8e7 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bb8f6 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6bb950 CM3_MATCH_ENGINE::scale_side_anger

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bb96a | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bb972 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6bbb60 CM3_MATCH_ENGINE::recalc_side_score

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bbb6e | `mov dword ptr [esp + 0x18], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bbb9c | `lea ebp, [edi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ebp = edi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6bbd06 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6bbdc3 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6bbe0b | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6bbf60 CM3_MATCH_ENGINE::assign_marking_targets

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bbfce | `lea eax, [eax + edx*4]` | INDEX side*20+slot (INSN) | `eax = eax + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6bbffd | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6bc030 CM3_MATCH_ENGINE::choose_marking_target

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bc234 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bc23c | `lea esi, [ebp + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ebp + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6bc636 | `mov dword ptr [esp + 0x30], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bc646 | `lea esi, [ebp + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ebp + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |

#### 0x6bce80 CM3_MATCH_ENGINE::choose_move_cell

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bd310 | `lea esi, [edx + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = edx + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6bd362 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6bd5b0 CM3_MATCH_ENGINE::is_path_ahead_clear

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bd630 | `lea esi, [edi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = edi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6bd698 | `cmp edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6bd760 CM3_MATCH_ENGINE::build_action_order

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bd767 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bd783 | `lea ecx, [edi + ecx*4]` | INDEX side*20+slot (INSN) | `ecx = edi + (int32_t)ecx/5 * rt_bench_players_per_side()` |  |
| 0x6bd7ce | `lea eax, [edi + edx*4]` | INDEX side*20+slot (INSN) | `eax = edi + (int32_t)edx/5 * rt_bench_players_per_side()` |  |

#### 0x6bd930 CM3_MATCH_ENGINE::period_completed

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bd9f1 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bda08 | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6bda0e | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdb4b | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdb62 | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6bdb68 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdc11 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdc28 | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6bdc2e | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdcff | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdd16 | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6bdd1c | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bddf2 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bde09 | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6bde0f | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdfa8 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bdfbf | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6bdfc5 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6be048 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6be05f | `lea edi, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6be065 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6be120 CM3_MATCH_ENGINE::post_period_end_events

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6be2b7 | `lea eax, [esi + ecx*8 + 0x47b1]` | SIDE-BASE x8 (INSN) | `eax = esi + 0x47b1 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6be2e5 | `cmp dl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6be520 CM3_MATCH_ENGINE::choose_shootout_takers

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6be529 | `mov ecx, 0xa` | MARKS clear size (PATCH) | `10 dwords -> rt_bench_player_count()/4u (52/4=13)` |  |
| 0x6be52e | `lea edi, [ebp + 0x8eda]` | MARKS base (PATCH) | `0x8eda -> rt_bench_engine_field(0x8edau)` |  |
| 0x6be674 | `mov byte ptr [ecx + edx*4 + 0x8eda], 1` | MARKS index (INSN) | `address -> engine+slot + rt_bench_engine_field(0x8eda) + side*rt_bench_players_per_side() (index reg holds side*5)` |  |
| 0x6be682 | `lea eax, [ebp + 0x8eda]` | MARKS base (PATCH) | `0x8eda -> rt_bench_engine_field(0x8edau)` |  |
| 0x6be69e | `lea eax, [ebp + eax*4 + 0x8eda]` | MARKS side row (UNSAFE) | `lea eax,[ebp+side5*4+0x8eda] then 5 dword stores (20 bytes): needs C: memset(engine+field(0x8eda)+side*players,0,players)` | UNSAFE: 26 bytes is not 5 dwords |
| 0x6be6d4 | `mov byte ptr [eax + ecx*4 + 0x8eda], 1` | MARKS index (INSN) | `address -> engine+slot + rt_bench_engine_field(0x8eda) + side*rt_bench_players_per_side() (index reg holds side*5)` |  |

#### 0x6be710 CM3_MATCH_ENGINE::run_penalty_shootout_step

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6be954 | `lea eax, [edx + eax*4]` | INDEX side*20+slot (INSN) | `eax = edx + (int32_t)eax/5 * rt_bench_players_per_side()` |  |
| 0x6be9bb | `mov byte ptr [eax + ecx*4 + 0x8eda], 1` | MARKS index (INSN) | `address -> engine+slot + rt_bench_engine_field(0x8eda) + side*rt_bench_players_per_side() (index reg holds side*5)` |  |
| 0x6beb7f | `mov dword ptr [esp + 0x18], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bebac | `lea ebx, [ebp + 0x22d8]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x22d8 -> rt_bench_side_stride() +0` |  |
| 0x6bebbc | `mov al, byte ptr [ebp + 0x22f1]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x22f1 -> rt_bench_side_stride() +25` |  |
| 0x6bec4f | `mov dword ptr [esp + 0x18], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bec7c | `lea ebx, [ebp + 0x22d8]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x22d8 -> rt_bench_side_stride() +0` |  |
| 0x6bec8c | `mov al, byte ptr [ebp + 0x22f1]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x22f1 -> rt_bench_side_stride() +25` |  |

#### 0x6beeb0 CM3_MATCH_ENGINE::quick_simulate_match

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6bf10c | `lea edi, [edi + edi*4]` | SIDE*20 lea+shl (INSN pair) | `edi = edi * rt_bench_players_per_side(); and 6bf11d shl->no-op (flags dead: next writer sets flags)` | flags: verify |
| 0x6bf120 | `push 0x14` | RANDOM SLOT rand(20) (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bf27b | `lea eax, [eax + edx*4]` | INDEX side*20+slot (INSN) | `eax = eax + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6bf330 | `lea ebx, [edi + edi*4]` | SIDE*20 lea+shl (INSN pair) | `ebx = edi * rt_bench_players_per_side(); and 6bf34a shl->no-op (flags dead: next writer sets flags)` | flags: verify |
| 0x6bf34d | `push 0x14` | RANDOM SLOT rand(20) (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bf446 | `lea ecx, [edi + edi*4]` | SIDE*20 lea+shl (INSN pair) | `ecx = edi * rt_bench_players_per_side(); and 6bf44c shl->no-op (flags dead: next writer sets flags)` | flags: verify |
| 0x6bf546 | `lea eax, [edx + ecx*4]` | INDEX side*20+slot (INSN) | `eax = edx + (int32_t)ecx/5 * rt_bench_players_per_side()` |  |
| 0x6bf607 | `lea eax, [edx + ecx*4]` | INDEX side*20+slot (INSN) | `eax = edx + (int32_t)ecx/5 * rt_bench_players_per_side()` |  |
| 0x6bfa7c | `mov dword ptr [esp + 0x3c], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bfabe | `lea eax, [esi + edx*8 + 0x47a5]` | SIDE-BASE x8 (INSN) | `eax = esi + 0x47a5 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6bfbd3 | `lea eax, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6bfbda | `mov ecx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bfc08 | `mov ecx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6bfc10 | `lea eax, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6c025f | `lea edi, [esi + 0x6a7d]` | SIDE1 CONST disp (PATCH) | `0x6a7d -> rt_bench_side1_field(0x6a7d)` |  |
| 0x6c0268 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c0300 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c0313 | `mov dl, byte ptr [esi + ecx*2 + 0x6a7a]` | SIDE1 CONST disp (PATCH) | `0x6a7a -> rt_bench_side1_field(0x6a7a)` |  |
| 0x6c031f | `mov byte ptr [eax + 0x6a7a], dl` | SIDE1 CONST disp (PATCH) | `0x6a7a -> rt_bench_side1_field(0x6a7a)` |  |
| 0x6c0325 | `add word ptr [eax + 0x6aa3], 0x1db` | SIDE1 CONST disp (PATCH) | `0x6aa3 -> rt_bench_side1_field(0x6aa3)` |  |
| 0x6c038f | `mov dword ptr [esp + 0x44], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c03a1 | `lea edi, [esi + ecx*8 + 0x4803]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4803 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c04e0 | `lea edi, [esi + ecx*8 + 0x47cb]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x47cb + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c05ca | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c06b0 CM3_MATCH_ENGINE::adjust_attacking_side_ratings

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c06cb | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c06d3 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c07a0 CM3_MATCH_ENGINE::adjust_defending_side_ratings

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c07ba | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c07c2 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c0890 CM3_MATCH_ENGINE::adjust_shooting_side_ratings_set_piece

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c08ab | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c08b3 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c0980 CM3_MATCH_ENGINE::adjust_shooting_side_ratings

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c099b | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c09a3 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c0a70 CM3_MATCH_ENGINE::adjust_defending_side_ratings_set_piece

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c0a8b | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c0a93 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c0b70 CM3_MATCH_ENGINE::reward_defenders_for_stopped_shot

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c0b8b | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c0b93 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c0c60 CM3_MATCH_ENGINE::compute_side_phase_strengths

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c0cc4 | `lea esi, [edi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = edi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c1aae | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c2050 CM3_MATCH_ENGINE::pick_shot_taker

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c207b | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c22ee | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c2310 CM3_MATCH_ENGINE::pick_booked_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c233a | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c23d7 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c23f0 CM3_MATCH_ENGINE::pick_assist_provider

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c241b | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c271b | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c2750 CM3_MATCH_ENGINE::pick_random_forward

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c277a | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c2863 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c2880 CM3_MATCH_ENGINE::pick_tackling_defender

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c28aa | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c2a22 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c2fe0 CM3_MATCH_ENGINE::get_match_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c2fed | `lea eax, [edx + eax*4]` | INDEX side*20+slot (INSN) | `eax = edx + (int32_t)eax/5 * rt_bench_players_per_side()` | ALREADY PATCHED (bench_storage.py) |

#### 0x6c3010 CM3_MATCH_ENGINE::is_closest_teammate_to_cell

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c3068 | `lea esi, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c30c1 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c30e0 CM3_MATCH_ENGINE::find_nearest_outfield_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c310d | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c3114 | `mov al, byte ptr [ecx + eax*8 + 0x47af]` | SIDE-BASE x8 (INSN) | `address -> ecx + 0x47af + rt_bench_side_offset((int32_t)eax / 1115)` | INSN; mem form |

#### 0x6c3950 CM3_MATCH_ENGINE::min_outfield_distance_to_cell

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c397d | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c39d6 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c3a00 CM3_MATCH_ENGINE::count_players_near_cell

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c3a1d | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c3a25 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c3aa0 CM3_MATCH_ENGINE::update_offside_lines

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c3aa7 | `mov al, byte ptr [edi + 0x6a87]` | SIDE1 CONST disp (PATCH) | `0x6a87 -> rt_bench_side1_field(0x6a87)` |  |
| 0x6c3aad | `lea esi, [edi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |

#### 0x6c41b0 CM3_MATCH_ENGINE::is_clear_ahead_of_cell

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c41f8 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c4274 | `cmp edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c4290 CM3_MATCH_ENGINE::set_up_throw_in

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c432a | `mov dword ptr [esp + 0x14], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c4470 CM3_MATCH_ENGINE::set_up_corner_kick

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c44dc | `lea edi, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6c46c0 | `cmp eax, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c4820 CM3_MATCH_ENGINE::set_up_free_kick

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c48be | `mov dword ptr [esp + 0x20], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c49bc | `add ecx, 0x22d8` | SIDE ADVANCE (PATCH) | `0x22d8 -> rt_bench_side_stride()` |  |
| 0x6c4b69 | `lea edi, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c4e2c | `cmp eax, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c4ec0 CM3_MATCH_ENGINE::set_up_goal_kick

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c4f33 | `mov dword ptr [esp + 0x1c], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c4fea | `add esi, 0x22d8` | SIDE ADVANCE (PATCH) | `0x22d8 -> rt_bench_side_stride()` |  |

#### 0x6c50d0 CM3_MATCH_ENGINE::set_up_penalty

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c511f | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c5176 | `mov al, byte ptr [esi + 0x21ee]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x21ee -> rt_bench_side_stride() -234` |  |
| 0x6c5180 | `lea ecx, [esi + 0x21d5]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x21d5 -> rt_bench_side_stride() -259` |  |
| 0x6c5198 | `mov al, byte ptr [esi + 0x22d8]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x22d8 -> rt_bench_side_stride() +0` |  |
| 0x6c51a2 | `mov al, byte ptr [esi + 0x22d7]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x22d7 -> rt_bench_side_stride() -1` |  |
| 0x6c51b1 | `mov dl, byte ptr [esi + 0x22d7]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x22d7 -> rt_bench_side_stride() -1` |  |
| 0x6c51c1 | `lea ecx, [esi + 0x21d5]` | SIDE STRIDE disp rel. to side-0 player (PATCH) | `0x21d5 -> rt_bench_side_stride() -259` |  |

#### 0x6c51e0 CM3_MATCH_ENGINE::set_up_kick_off

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c5242 | `mov dword ptr [esp + 0x28], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c525f | `lea edx, [ebp + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edx = ebp + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c5376 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c538c | `lea esi, [ebp + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ebp + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |

#### 0x6c54a0 CM3_MATCH_ENGINE::handle_stoppage

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c5613 | `lea esi, [edi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = edi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6c567c | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c5769 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c577f | `lea esi, [edi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = edi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c5dea | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c5df9 | `lea eax, [edi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = edi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6c5f7e | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c5f8d | `lea eax, [edi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = edi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c60d8 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c60e7 | `lea eax, [edi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = edi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c6221 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c6230 | `lea eax, [edi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = edi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6c6a30 CM3_MATCH_ENGINE::find_best_pass_receiver

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c6bf7 | `lea edi, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6c6c49 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c6c73 | `lea eax, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6c6d3c | `lea edi, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c6da1 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c735a | `lea edi, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6c73ac | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c75ed | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c7603 | `lea edi, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6c7e85 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6c7e9b | `lea eax, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c873e | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c87e0 CM3_MATCH_ENGINE::get_opposition_challenge

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6c8d2d | `lea ecx, [edi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = edi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6c8d34 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6c9cd0 CM3_MATCH_ENGINE::resolve_ball_challenge

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6ca62c | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6ca64a | `lea esi, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x6cacda | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6cacf6 | `lea esi, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6cb0e7 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6cb105 | `lea esi, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |

#### 0x6cb700 CM3_MATCH_ENGINE::count_players_ahead_of_row

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cb71d | `mov esi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6cb725 | `lea edx, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edx = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6cb780 CM3_MATCH_ENGINE::check_clear_run_on_goal

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cb817 | `lea esi, [ebp + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ebp + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6cb877 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6cb893 | `lea esi, [ebp + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ebp + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6cb8eb | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6cbbb0 CM3_MATCH_ENGINE::count_players_on_pitch

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cbbc0 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` | ALREADY PATCHED (bench_storage.py) |
| 0x6cbbcf | `lea edx, [ecx + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edx = ecx + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` | ALREADY PATCHED (bench_storage.py) |

#### 0x6cd660 CM3_MATCH_ENGINE::update_defensive_lines

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cd671 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6cd6eb | `lea eax, [esi + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6cd6f1 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6cd770 CM3_MATCH_ENGINE::move_ball_to_cell

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cd938 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6cd94e | `lea edi, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6cda20 CM3_MATCH_ENGINE::send_off_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cdc42 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |

#### 0x6cdd50 CM3_MATCH_ENGINE::remove_player_from_pitch

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cdf3e | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6cdf5b | `lea edi, [ebp + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = ebp + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |

#### 0x6ce110 CM3_MATCH_ENGINE::get_goalkeeper

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6ce13f | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6ce1cb | `cmp dl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6ce222 | `lea esi, [ecx + 0x6a6e]` | SIDE1 CONST disp (PATCH) | `0x6a6e -> rt_bench_side1_field(0x6a6e)` |  |
| 0x6ce228 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6ce2b4 | `cmp dl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6ce460 CM3_MATCH_ENGINE::rebuild_team_match_stats

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6ce4f2 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6ce6ca | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6ce8a2 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6ceb90 CM3_MATCH_ENGINE::pick_restart_taker

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6ceba6 | `lea ecx, [esi + esi*4]` | SIDE*20 lea+shl (INSN pair) | `ecx = esi * rt_bench_players_per_side(); and 6cebad shl->no-op (flags dead: next writer sets flags)` | flags: verify |
| 0x6cf5c8 | `cmp edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side() ; cmp edx,20 restart-taker slot loop` |  |

#### 0x6cf710 CM3_MATCH_ENGINE::adjust_side_rating_points

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6cf72b | `lea eax, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `eax = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6cf732 | `mov ecx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6d0b60 CM3_MATCH_ENGINE::process_injured_players

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d0b74 | `mov dword ptr [esp + 0x14], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d0b8d | `lea esi, [edi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = edi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d0ea8 | `lea eax, [eax + ecx*4]` | INDEX side*20+slot (INSN) | `eax = eax + (int32_t)ecx/5 * rt_bench_players_per_side()` |  |

#### 0x6d0f80 CM3_MATCH_ENGINE::pick_man_of_the_match

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d106c | `add esi, 0x22d8` | SIDE ADVANCE (PATCH) | `0x22d8 -> rt_bench_side_stride()` |  |

#### 0x6d10a0 CM3_MATCH_ENGINE::set_instruction_for_top_rated_players

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d10ac | `mov dword ptr [esp + 0x18], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d10c5 | `lea esi, [ebp + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ebp + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6d1210 CM3_MATCH_ENGINE::process_queued_fouls

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d14a2 | `mov dword ptr [esp + 0x18], 0x14` | LOOP COUNTER (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d14bf | `lea ebp, [esi + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ebp = esi + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |

#### 0x6d1cc0 match_eng_update_post_match_reputations

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d1f9c | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d1faa | `lea ecx, [ebp + 0x6a87]` | SIDE1 CONST disp (PATCH) | `0x6a87 -> rt_bench_side1_field(0x6a87)` |  |
| 0x6d1fc2 | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d1fe3 | `lea eax, [eax + edx*4]` | INDEX side*20+slot (INSN) | `eax = eax + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6d2084 | `lea ecx, [eax + eax*4]` | SIDE*20 lea+shl (INSN pair) | `ecx = eax * rt_bench_players_per_side(); and 6d2087 shl->no-op (flags dead: next writer sets flags)` | flags: verify |
| 0x6d25b2 | `cmp dl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side() ; reputation slot loop` |  |

#### 0x6d4330 CM3_MATCH_ENGINE::find_marking_target

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d4348 | `lea eax, [ecx + eax*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)eax/5 * rt_bench_players_per_side()` |  |
| 0x6d4398 | `lea ebp, [edi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ebp = edi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d44f6 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d46f8 | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6d4b70 CM3_MATCH_ENGINE::is_context_commentary_allowed

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d4d2a | `lea ecx, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6d4d31 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d4da2 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d4daf | `lea ecx, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d4e30 | `lea ecx, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6d4e3c | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d4f1b | `lea ecx, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6d4f27 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d4ff7 | `lea ecx, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6d5003 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d5101 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d5110 | `lea ecx, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d529a | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d52a9 | `lea ecx, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d5394 | `lea ecx, [esi + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6d53a0 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d54b7 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d54c6 | `lea ecx, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d5600 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d560f | `lea ecx, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ecx = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6d59b0 CM3_MATCH_ENGINE::count_markers_of_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d59c5 | `mov edi, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6d59e0 | `lea esi, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6d5a10 CM3_MATCH_ENGINE::find_marker_of_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d5a3a | `lea esi, [esi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = esi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d5a5b | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6d5a70 CM3_MATCH_ENGINE::find_free_teammate_in_final_third

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6d5a94 | `lea esi, [edi + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = edi + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6d5ad3 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6ddab0 MATCH_MAN::set_computer_instructions

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6ddca4 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6ddcbd | `lea ebx, [eax + edx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `ebx = eax + 0x4796 + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x6ddd57 | `lea esi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `esi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |
| 0x6de387 | `lea eax, [edx + ecx*4]` | INDEX side*20+slot (INSN) | `eax = edx + (int32_t)ecx/5 * rt_bench_players_per_side()` |  |
| 0x6df442 | `cmp eax, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6df460 MATCH_MAN::choose_mentality

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6df4b1 | `mov dword ptr [esp + 0x24], 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6df4cd | `lea edi, [ecx + eax*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = ecx + 0x4796 + rt_bench_side_offset((int32_t)eax / 1115)` |  |

#### 0x6e0d00 MATCH_MAN::place_player_in_team

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6e0d0f | `cmp al, 0x13` | LOOP BOUND (PATCH) | `19 -> rt_bench_players_per_side() - 1u ; assert slot<=19 -> players-1` |  |

#### 0x6e1090 MATCH_MAN::make_substitutions

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6e10b5 | `mov ecx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` | UNSAFE: clears 20-dword local array [esp+0x40]; frame (sub esp,0x4c4) has adjacent 20-sized arrays |
| 0x6e10c7 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` | make_substitutions: candidate collection; local arrays sized 20 (see notes) |
| 0x6e1448 | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6e190e | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6e1a40 MATCH_MAN::find_captain_slot

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6e1a85 | `cmp bl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6e1aa0 MATCH_MAN::reassign_positions

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6e1aa6 | `mov edx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6e1b19 | `mov ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6e1c83 | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6e1cd0 MATCH_MAN::find_match_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6e1ce5 | `cmp cl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6e2000 match_man_assign_players_to_positions

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6e21ab | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6e2bc7 | `cmp dl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x6e2c9c | `cmp al, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6ea760 MATCH_OFFICIAL::find_offside_player

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6ea89c | `lea esi, [edx + eax*8]` | SIDE-BASE x8 (INSN) | `esi = edx + rt_bench_side_offset((int32_t)eax / 1115)   (edx already = engine+0x4796 from 0x6ea813)` | no bank disp in operand |
| 0x6eab05 | `cmp ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x6ec010 MATCH_PLAYER::calc_match_attributes

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x6ec095 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6ec132 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6eeac0 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x6eeb86 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |

#### 0x702050 MATCH_PLAYER::take_shot

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x703e68 | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x703ea2 | `add ecx, 0x22d8` | SIDE ADVANCE (PATCH) | `0x22d8 -> rt_bench_side_stride()` |  |

#### 0x7160f0 MATCH_PLAYER::find_man_marking_target

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x716172 | `lea edi, [ebp + ecx*8 + 0x4796]` | SIDE-BASE x8 (INSN) | `edi = ebp + 0x4796 + rt_bench_side_offset((int32_t)ecx / 1115)` |  |
| 0x71618f | `cmp cl, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |

#### 0x716630 MATCH_PLAYER::start_fight

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x716aad | `mov ebp, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` |  |
| 0x716aff | `add ebx, 0x22d8` | SIDE ADVANCE (PATCH) | `0x22d8 -> rt_bench_side_stride()` |  |

#### 0x729ff0 Match_Stats::fill_match_record

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x72a6c1 | `lea eax, [ecx + edx*4]` | INDEX side*20+slot (INSN) | `eax = ecx + (int32_t)edx/5 * rt_bench_players_per_side()` |  |
| 0x72a7cf | `lea edi, [edi + edx*8 + 0x47ff]` | SIDE-BASE x8 (INSN) | `edi = edi + 0x47ff + rt_bench_side_offset((int32_t)edx / 1115)` |  |
| 0x72a9b0 | `cmp ebx, 0x14` | LOOP BOUND (PATCH) | `20 -> rt_bench_players_per_side()` | Match_Stats team record holds 20 player rows (stride 0x49): needs record/0x625 format growth, not just the bound |

#### 0x84be20 SimulatedStats::play_daily_matches

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x84c33e | `push 0xf63b` | ENGINE ALLOC (PATCH) | `0xf63b -> rt_bench_engine_bytes()` |  |

#### 0x95d2a0 

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x95d2a5 | `push 0x28` | BANK COUNT in EH unwind (PATCH) | `40 -> rt_bench_player_count()` |  |

#### 0x95d360 

| addr | instruction | class | proposal | flag |
|---|---|---|---|---|
| 0x95d365 | `push 0x28` | BANK COUNT in EH unwind (PATCH) | `40 -> rt_bench_player_count()` |  |

## Coincidental (not changed)

- **imm 19/20/39/40 not tied to the bank (attribute/threshold/clamp/action code)** (119): 0x6b3d2d, 0x6b3e42, 0x6b5f94, 0x6b602a, 0x6b755f, 0x6b7c7f, 0x6bbeee, 0x6c0f84, 0x6c261f, 0x6c58ff, 0x6cf15d, 0x6cf369, 0x6cf470, 0x6d2759, 0x6d29de, 0x6d3169, 0x6d316f, 0x6d3687, 0x6d368c, 0x6d3e48, 0x6d3e4d, 0x6d6af0, 0x6d6afd, 0x6d6b55, 0x6ddbf4, 0x6df704, 0x6df709, 0x6e0e41, 0x6e49a5, 0x6e49a5, 0x6e49f6, 0x6e4bb4, 0x6e4bb4, 0x6e4c69, 0x6e4c69, 0x6e4c69, 0x6e7134, 0x6e7134, 0x6e7134, 0x6e7134, 0x6e75e1, 0x6e75e1, 0x6e75e1, 0x6e75e1, 0x6e7632, 0x6e7632, 0x6e7632, 0x6e7632, 0x6e782a, 0x6e782a, 0x6e782a, 0x6e782a, 0x6e875b, 0x6e8853, 0x6e8858, 0x6e88d7, 0x6e9af0, 0x6eb42e, 0x6eb43e, 0x6ec93f, 0x6ed927, 0x6edb4d, 0x6edb51, 0x6edb56, 0x6edbd5, 0x6edd3d, 0x6edd42, 0x6edd46, 0x6edd64, 0x6edd8a, 0x6edd8f, 0x6edd93, 0x6ede98, 0x6edfda, 0x6edfde, 0x6eecc8, 0x6eed30, 0x6eed63, 0x6eedd0, 0x6eeef7, 0x6eef12, 0x6eef2d, 0x6eef6b, 0x6ef04d, 0x6ef077, 0x6ef203, 0x6ef245, 0x6ef287, 0x6ef2da, 0x6ef31c, 0x6ef419, 0x6f2363, 0x6f512a, 0x6f6fbf, 0x6f9194, 0x6fa4d8, 0x6fc541, 0x70330c, 0x7035de, 0x703807, 0x707f8c, 0x707f8c, 0x707f90, 0x707f90, 0x70fc13, 0x71333a, 0x713355, 0x713382, 0x7133a8, 0x713faa, 0x7173dc, 0x7173e0, 0x7175f2, 0x717a3b, 0x7197d3, 0x722d40, 0x7263e1, 0x7282a4, 0x729f23
- **x*20 / x*100 arithmetic (not side*20)** (51): 0x6b4c5a, 0x6b4cd4, 0x6b4d34, 0x6b4d70, 0x6b8fc7, 0x6c786c, 0x6c786c, 0x6d33c9, 0x6d3cc6, 0x6df61d, 0x6dfa5d, 0x6e5d81, 0x6e5d81, 0x6e5d81, 0x6e5edd, 0x6e5edd, 0x6e5edd, 0x6e836d, 0x6e836d, 0x6e836d, 0x6e836d, 0x6e8477, 0x6e8477, 0x6e8477, 0x6e8477, 0x6eb86e, 0x6f2b4d, 0x6f3a37, 0x6f4b9e, 0x6f4d1a, 0x6f60d0, 0x706db9, 0x706f30, 0x70ad33, 0x70add9, 0x70c3de, 0x70c484, 0x70d933, 0x71ec4a, 0x71ecd1, 0x71ed58, 0x71eddf, 0x71ee66, 0x71eeed, 0x72052b, 0x720599, 0x720647
- **compares a player/staff attribute or stats field with 20** (55): 0x6b5686, 0x6b7beb, 0x6b8ed5, 0x6b915f, 0x6b92dd, 0x6b92eb, 0x6b92f1, 0x6b9c3b, 0x6b9c55, 0x6c05f4, 0x6c063f, 0x6c8f1f, 0x6c9054, 0x6d275d, 0x6dc52f, 0x6dde13, 0x6dde9b, 0x6ddf14, 0x6ddf82, 0x6ddfff, 0x6de079, 0x6de47e, 0x6de8af, 0x6de8b5, 0x6e1030, 0x6e104c, 0x6e25bf, 0x6e498c, 0x6e498c, 0x6e4a28, 0x6e711f, 0x6e711f, 0x6e711f, 0x6e711f, 0x6e7129, 0x6e7129, 0x6e7129, 0x6e7129, 0x6e75c8, 0x6e75c8, 0x6e75c8, 0x6e75c8, 0x6e7664, 0x6e7664, 0x6e7664, 0x6e7664, 0x6eb515, 0x6ed11b, 0x6ee0ce, 0x714685
- **side-0 constant offset (bank start unchanged)** (56): 0x6b7e75, 0x6b8849, 0x6b99a8, 0x6b9c46, 0x6b9f00, 0x6b9fd8, 0x6bbf75, 0x6bd9eb, 0x6bdb45, 0x6bdc0b, 0x6bdcf9, 0x6bddec, 0x6bdfa2, 0x6be042, 0x6beb79, 0x6bec49, 0x6bf18c, 0x6bf1d1, 0x6bf1db, 0x6bf29c, 0x6bf2d7, 0x6bf2e8, 0x6bf3ba, 0x6bf402, 0x6bf40c, 0x6bf496, 0x6bf56d, 0x6bf62d, 0x6bf645, 0x6bf650, 0x6bfa9e, 0x6bfaa4, 0x6bfb40, 0x6bfb48, 0x6bfb4e, 0x6bfb56, 0x6bfb8b, 0x6bfb91, 0x6bfd14, 0x6bfd1a, 0x6c0287, 0x6c028d, 0x6c02f7, 0x6c3ddd, 0x6c431c, 0x6c48a4, 0x6c4f1f, 0x6c5119, 0x6c523c, 0x6cd66b, 0x6ce139, 0x6ce4ad, 0x6ce67b, 0x6ce853, 0x6d0f93, 0x6d1f84
- **consumer of an index whose producer is listed** (46): 0x6b8c15, 0x6b8c54, 0x6b8c5b, 0x6b929e, 0x6b95c8, 0x6b96f6, 0x6b9c30, 0x6b9c7b, 0x6bbd17, 0x6bbdd4, 0x6bbfe1, 0x6bd794, 0x6bd79b, 0x6bd7df, 0x6bd7e6, 0x6be96a, 0x6bf13f, 0x6bf374, 0x6bf463, 0x6bf557, 0x6bf561, 0x6bf618, 0x6bf621, 0x6bfa92, 0x6bfb7f, 0x6bfd08, 0x6c027b, 0x6c2ffe, 0x6cdc53, 0x6cebee, 0x6cebf8, 0x6d0eb9, 0x6d0ec0, 0x6d1ff4, 0x6d20aa, 0x6d4359, 0x6d4362, 0x6de39b, 0x6ec0a6, 0x6ec146, 0x6eead5, 0x6eeadc, 0x6eeb9b, 0x6eeba2, 0x72a6d2, 0x72a6d9
- **side*0x18e3 index into the 0x91e2 team-tactics subobjects (only the 0x91e2/0x9766 displacement moves)** (72): 0x6b8fcf, 0x6ba1ac, 0x6ba1ff, 0x6bbbc2, 0x6bc443, 0x6bc7e3, 0x6bc8a4, 0x6bcff1, 0x6c2e0f, 0x6c71aa, 0x6c71aa, 0x6c7447, 0x6c7447, 0x6c79ce, 0x6c79ce, 0x6c81bc, 0x6c81bc, 0x6c8293, 0x6c8293, 0x6c96b1, 0x6d42eb, 0x6de543, 0x6de62a, 0x6de755, 0x6de8f4, 0x6e0c1b, 0x6e5180, 0x6e5180, 0x6e5180, 0x6e789f, 0x6e789f, 0x6e789f, 0x6e789f, 0x6eefe5, 0x6f2e2f, 0x6f3ed2, 0x6f3f08, 0x6f3f3a, 0x6f4613, 0x6fafd7, 0x6fb245, 0x700ff3, 0x70169a, 0x711357, 0x712969, 0x712b17, 0x712b6d, 0x712c1d, 0x713147, 0x71330d, 0x713fe0, 0x71425d, 0x7143df, 0x7146a6, 0x714dea, 0x714f3c, 0x7150cc, 0x7153f1, 0x7156cb, 0x715705, 0x715737, 0x715765, 0x716106, 0x716135, 0x7161ac, 0x7161e2, 0x716283, 0x7162d3, 0x716339, 0x716389, 0x7163d6, 0x72a6fb
- **rand(20) probability roll** (47): 0x6baf2d, 0x6bb4f3, 0x6bbc4c, 0x6c0fa1, 0x6c1281, 0x6c14f8, 0x6c217a, 0x6c263b, 0x6ca49c, 0x6cab57, 0x6caf68, 0x6d133c, 0x6d1dcd, 0x6dd156, 0x6e95fb, 0x6eb502, 0x6ee59c, 0x6f0ec3, 0x6f19ed, 0x6f252a, 0x6f25fa, 0x6f632e, 0x6f6879, 0x6f6937, 0x6f74e0, 0x6f7fac, 0x6f87db, 0x6f9357, 0x6f9427, 0x6fbc8d, 0x6fc70c, 0x6fc7dc, 0x6fced5, 0x702a76, 0x704e4c, 0x7051e6, 0x705665, 0x705c48, 0x70d461, 0x70e58c, 0x70f392, 0x70fddd, 0x70fead, 0x7104cb, 0x711918, 0x714073, 0x714d79
- **call of patched getter/counter** (12): 0x6d7642, 0x6d7682, 0x6df7b7, 0x6df7c5, 0x7085bf, 0x7085bf, 0x7085d0, 0x7085d0, 0x70b662, 0x70b673, 0x70ca4c, 0x70ca5d
- **rand(40) probability roll** (13): 0x6ffc3e, 0x6ffc3e, 0x707d78, 0x707d78, 0x707f5d, 0x707f5d, 0x708904, 0x708904, 0x70b07b, 0x70b1a4, 0x70b274, 0x70c6fe, 0x70c832
- **byte offset stepped by a listed 0x22d8 site** (2): 0x703e6d, 0x716ab2
