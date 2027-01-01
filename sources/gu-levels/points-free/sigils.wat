;; 点数制-允许免素材 · 纹章、动作、命中与冲击波
  (func $sigil_guard (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 176
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        local.get $p0
        i32.const 3
        call $rm.rm_call_arg
        local.tee $l2
        i32.const 334
        i32.eq
        br_if $B1
        local.get $l2
        i32.const 171
        i32.ne
        br_if $B0
      end
      local.get $p0
      call $rm.rm_call_result
      br_if $B0
      block $B2
        local.get $p0
        i32.const 2
        call $rm.rm_call_arg
        call $f59
        local.tee $l2
        i32.const 18
        i32.gt_u
        br_if $B2
        i32.const 1
        local.get $l2
        i32.shl
        i32.const 458880
        i32.and
        i32.eqz
        br_if $B2
        local.get $p0
        i32.const 1
        call $rm.rm_call_set_result
        i32.eqz
        br_if $B0
        i32.const 2
        i32.const 271981
        i32.const 39
        call $rm.rm_log
        unreachable
      end
      i32.const 0
      i32.load8_u offset=998564
      i32.eqz
      br_if $B0
      local.get $l1
      i32.const 164
      i32.add
      call $f42
      local.get $l1
      i32.load offset=168
      local.tee $l2
      i32.eqz
      br_if $B0
      local.get $l2
      local.get $p0
      i32.const 2
      call $rm.rm_call_arg
      i32.ne
      br_if $B0
      local.get $l2
      i32.const 1236
      i32.add
      call $f66
      i32.const 8
      i32.ne
      br_if $B0
      local.get $l1
      i32.const 4
      i32.add
      local.get $l2
      call $f43
      call $f50
      local.get $l1
      i32.load offset=92
      i32.eqz
      br_if $B0
      local.get $p0
      i32.const 1
      call $f81
    end
    local.get $l1
    i32.const 176
    i32.add
    global.set $stack_pointer)

  (func $sigil_stats (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 192
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              i32.const 0
              i32.load8_u offset=998564
              i32.eqz
              br_if $B4
              i32.const 0
              i32.load offset=998568
              i32.eqz
              br_if $B4
              local.get $l1
              i32.const 176
              i32.add
              call $f42
              local.get $p0
              i32.const 0
              call $rm.rm_call_arg
              local.set $p0
              local.get $l1
              i32.load offset=180
              local.tee $l2
              i32.eqz
              br_if $B4
              local.get $p0
              local.get $l2
              i32.const 4
              i32.add
              i32.ne
              br_if $B4
              local.get $l1
              local.get $l1
              i64.load offset=176 align=4
              i64.store
              local.get $l1
              local.get $l1
              i32.load offset=184
              i32.store offset=8
              local.get $l1
              i32.const 16
              i32.add
              local.get $l1
              call $f171
              call $f50
              local.get $l1
              i32.load offset=16
              i32.eqz
              br_if $B4
              local.get $p0
              i32.const 826
              local.get $l1
              i32.load offset=24
              i32.const 1600
              call $f175
              local.get $p0
              i32.const 828
              local.get $l1
              i32.load offset=36
              i32.const 100
              call $f175
              local.get $p0
              i32.const 838
              local.get $l1
              i32.load offset=40
              i32.const 2000
              call $f175
              block $B5
                local.get $l1
                i32.load offset=52
                i32.eqz
                br_if $B5
                local.get $l1
                i32.load offset=176
                local.tee $l2
                i32.const 24446032
                call $f55
                i32.eqz
                br_if $B5
                local.get $l2
                call $f56
                i32.eqz
                br_if $B5
                local.get $p0
                i32.const 826
                i32.add
                local.get $l1
                i32.const 190
                i32.add
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B3
                local.get $p0
                i32.const 826
                local.get $l1
                i32.load16_s offset=190
                i32.const 10
                i32.div_s
                i32.extend16_s
                i32.const 1600
                call $f175
                local.get $p0
                i32.const 838
                i32.add
                local.get $l1
                i32.const 190
                i32.add
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $p0
                i32.const 838
                local.get $l1
                i32.load16_s offset=190
                i32.const 10
                i32.div_s
                i32.extend16_s
                i32.const 2000
                call $f175
              end
              local.get $p0
              i32.const 830
              i32.add
              local.get $l1
              i32.const 190
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B1
              block $B6
                local.get $l1
                i32.load16_u offset=190
                local.tee $l2
                i32.const -1
                i32.add
                i32.const 65535
                i32.and
                i32.const 8
                i32.gt_u
                br_if $B6
                local.get $p0
                i32.const 834
                i32.add
                local.get $l1
                i32.const 190
                i32.add
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B0
                local.get $l1
                i32.load16_s offset=190
                i32.const 1
                i32.lt_s
                br_if $B6
                local.get $p0
                i32.const 834
                local.get $l1
                i32.const 16
                i32.add
                i32.const 12
                i32.const 16
                local.get $l2
                i32.const 65535
                i32.and
                i32.const 6
                i32.lt_u
                select
                i32.add
                i32.load
                i32.const 128
                call $f175
              end
              local.get $p0
              i32.const 832
              i32.add
              local.get $l1
              i32.const 190
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l1
              i32.load16_u offset=190
              local.tee $l2
              i32.const -1
              i32.add
              i32.const 65535
              i32.and
              i32.const 8
              i32.gt_u
              br_if $B4
              local.get $p0
              i32.const 836
              i32.add
              local.get $l1
              i32.const 190
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B0
              local.get $l1
              i32.load16_s offset=190
              i32.const 1
              i32.lt_s
              br_if $B4
              local.get $p0
              i32.const 836
              local.get $l1
              i32.const 16
              i32.add
              i32.const 12
              i32.const 16
              local.get $l2
              i32.const 65535
              i32.and
              i32.const 6
              i32.lt_u
              select
              i32.add
              i32.load
              i32.const 128
              call $f175
            end
            local.get $l1
            i32.const 192
            i32.add
            global.set $stack_pointer
            return
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f175 (type $t10) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l4
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          local.get $p1
          local.get $p0
          i32.add
          local.tee $l5
          local.get $l4
          i32.const 8
          i32.add
          i32.const 2
          call $rm.rm_guest_read_bytes
          br_if $B2
          block $B3
            local.get $p2
            i32.const 1
            i32.lt_s
            br_if $B3
            local.get $p3
            local.get $l4
            i32.load16_s offset=8
            local.tee $l6
            i32.le_s
            br_if $B3
            local.get $l4
            local.get $p3
            local.get $p2
            local.get $l6
            i32.add
            local.tee $p2
            local.get $p3
            local.get $p2
            i32.lt_s
            select
            i32.store16 offset=10
            local.get $l5
            local.get $l4
            i32.const 10
            i32.add
            i32.const 2
            call $rm.rm_guest_write_bytes
            br_if $B1
            local.get $l4
            i32.const 1
            i32.store offset=12
            local.get $p0
            local.get $p1
            i32.const 1
            i32.shl
            i32.add
            i32.const -708
            i32.add
            local.get $l4
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_write_bytes
            br_if $B0
          end
          local.get $l4
          i32.const 16
          i32.add
          global.set $stack_pointer
          return
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $meter_draw (type $t16)
    (local $l0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 f64)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 96
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    block $B0
      i32.const 0
      i32.load offset=1000496
      i32.eqz
      br_if $B0
      i32.const 0
      i32.load offset=1002928
      i32.eqz
      br_if $B0
      i32.const 0
      local.set $l1
      block $B1
        i32.const 0
        i32.load offset=1003024
        i32.eqz
        br_if $B1
        local.get $l0
        i32.const 0
        i32.load offset=1000568
        i32.store offset=32
        local.get $l0
        i32.const 48
        i32.add
        i32.const 40
        i32.const 273321
        local.get $l0
        i32.const 32
        i32.add
        call $f51
        drop
        i32.const 0
        i32.load offset=1000568
        local.set $l2
        loop $L2
          local.get $l0
          i32.const 48
          i32.add
          local.get $l1
          i32.add
          local.set $l3
          local.get $l1
          i32.const 1
          i32.add
          local.tee $l4
          local.set $l1
          local.get $l3
          i32.load8_u
          br_if $L2
        end
        f64.const 0x0p+0 (;=0;)
        f64.const 0x0p+0 (;=0;)
        local.get $l0
        i32.const 48
        i32.add
        local.get $l4
        i32.const -1
        i32.add
        i32.const -1063681
        call $rm.rm_ui_text_at
        f64.const 0x1.54p+6 (;=85;)
        f64.const 0x1.4p+2 (;=5;)
        f64.const 0x1.9cp+6 (;=103;)
        f64.const 0x1p+3 (;=8;)
        local.get $l2
        f64.convert_i32_s
        f64.const 0x1.9p+6 (;=100;)
        f64.div
        i32.const -4433409
        i32.const 404827103
        call $rm.rm_ui_progress
        br $B0
      end
      i32.const 0
      local.set $l1
      block $B3
        i32.const 0
        i32.load offset=1003028
        i32.eqz
        br_if $B3
        i32.const 264480
        i32.const 264457
        i32.const 0
        f64.load offset=1000512
        i32.const 0
        f64.load offset=1000536
        f64.sub
        local.tee $l5
        f64.const 0x1.38p+6 (;=78;)
        f64.le
        select
        i32.const 264457
        local.get $l5
        f64.const 0x1.5p+5 (;=42;)
        f64.ge
        select
        local.set $l4
        loop $L4
          local.get $l4
          local.get $l1
          i32.add
          local.set $l3
          local.get $l1
          i32.const 1
          i32.add
          local.tee $l2
          local.set $l1
          local.get $l3
          i32.load8_u
          br_if $L4
        end
        f64.const 0x0p+0 (;=0;)
        f64.const 0x0p+0 (;=0;)
        local.get $l4
        local.get $l2
        i32.const -1
        i32.add
        i32.const -1063681
        call $rm.rm_ui_text_at
        f64.const 0x1.54p+6 (;=85;)
        f64.const 0x1.4p+2 (;=5;)
        f64.const 0x1.9cp+6 (;=103;)
        f64.const 0x1p+3 (;=8;)
        local.get $l5
        f64.const 0x1.5p+5 (;=42;)
        local.get $l5
        f64.const 0x1.5p+5 (;=42;)
        f64.lt
        select
        f64.const 0x1.5p+5 (;=42;)
        f64.div
        f64.const 0x0p+0 (;=0;)
        local.get $l5
        f64.const 0x1.38p+6 (;=78;)
        f64.le
        select
        i32.const -4433409
        i32.const 404827103
        call $rm.rm_ui_progress
        br $B0
      end
      i32.const 0
      local.set $l1
      block $B5
        i32.const 0
        i32.load offset=1003008
        i32.eqz
        br_if $B5
        local.get $l0
        i32.const 0
        i32.load offset=1000564
        i32.store offset=16
        local.get $l0
        i32.const 48
        i32.add
        i32.const 40
        i32.const 273515
        local.get $l0
        i32.const 16
        i32.add
        call $f51
        drop
        i32.const 0
        i32.load offset=1000564
        local.set $l2
        loop $L6
          local.get $l0
          i32.const 48
          i32.add
          local.get $l1
          i32.add
          local.set $l3
          local.get $l1
          i32.const 1
          i32.add
          local.tee $l4
          local.set $l1
          local.get $l3
          i32.load8_u
          br_if $L6
        end
        f64.const 0x0p+0 (;=0;)
        f64.const 0x0p+0 (;=0;)
        local.get $l0
        i32.const 48
        i32.add
        local.get $l4
        i32.const -1
        i32.add
        i32.const -1063681
        call $rm.rm_ui_text_at
        f64.const 0x1.54p+6 (;=85;)
        f64.const 0x1.4p+2 (;=5;)
        f64.const 0x1.9cp+6 (;=103;)
        f64.const 0x1p+3 (;=8;)
        local.get $l2
        f64.convert_i32_s
        f64.const 0x1.388p+11 (;=2500;)
        f64.div
        i32.const -4433409
        i32.const 404827103
        call $rm.rm_ui_progress
      end
      i32.const 0
      local.set $l1
      local.get $l0
      i32.const 0
      i32.load offset=1000580
      i32.const 500
      i32.div_s
      i32.store
      local.get $l0
      i32.const 48
      i32.add
      i32.const 40
      i32.const 273312
      local.get $l0
      call $f51
      drop
      i32.const 0
      i32.load offset=1000584
      local.set $l2
      i32.const 0
      f64.load offset=1000520
      local.set $l5
      i32.const 0
      i32.load offset=1003008
      local.set $l6
      loop $L7
        local.get $l0
        i32.const 48
        i32.add
        local.get $l1
        i32.add
        local.set $l3
        local.get $l1
        i32.const 1
        i32.add
        local.tee $l4
        local.set $l1
        local.get $l3
        i32.load8_u
        br_if $L7
      end
      f64.const 0x0p+0 (;=0;)
      i32.const 21
      i32.const 0
      local.get $l6
      select
      local.tee $l1
      f64.convert_i32_u
      local.get $l0
      i32.const 48
      i32.add
      local.get $l4
      i32.const -1
      i32.add
      i32.const -1063681
      call $rm.rm_ui_text_at
      f64.const 0x1.54p+6 (;=85;)
      local.get $l1
      i32.const 5
      i32.add
      f64.convert_i32_u
      f64.const 0x1.9cp+6 (;=103;)
      f64.const 0x1p+3 (;=8;)
      local.get $l5
      local.get $l2
      f64.convert_i32_s
      f64.div
      f64.const 0x0p+0 (;=0;)
      local.get $l2
      i32.const 0
      i32.gt_s
      select
      i32.const -4433409
      i32.const 404827103
      call $rm.rm_ui_progress
    end
    local.get $l0
    i32.const 96
    i32.add
    global.set $stack_pointer)

  (func $move_update (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 f32)
    (local $l3 i32)
    (local $l4 f64)
    (local $l5 f64)
    (local $l6 f64)
    (local $l7 i32)
    (local $l8 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                local.get $p0
                i32.const 0
                call $rm.rm_call_arg
                local.tee $p0
                call $f178
                i32.eqz
                br_if $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                local.get $p0
                                i32.const 28
                                i32.add
                                local.get $l1
                                i32.const 28
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B13
                                local.get $l1
                                f32.load offset=28
                                local.tee $l2
                                f32.const 0x0p+0 (;=0;)
                                f32.gt
                                i32.eqz
                                br_if $B5
                                local.get $l2
                                f32.const 0x1p+3 (;=8;)
                                f32.le
                                i32.eqz
                                br_if $B5
                                local.get $p0
                                local.get $p0
                                call $f179
                                local.tee $l3
                                call $f180
                                i32.const 0
                                i32.const 0
                                f64.load offset=1000512
                                local.get $l2
                                f64.promote_f32
                                local.tee $l4
                                f64.add
                                f64.store offset=1000512
                                i32.const 0
                                i32.const 0
                                f64.load offset=1000504
                                local.get $l4
                                f64.add
                                f64.store offset=1000504
                                i32.const 0
                                f64.load offset=1000520
                                f64.const 0x0p+0 (;=0;)
                                f64.gt
                                i32.eqz
                                br_if $B6
                                f64.const 0x1p+0 (;=1;)
                                local.set $l5
                                block $B14
                                  i32.const 0
                                  i32.load offset=1003092
                                  i32.const 17
                                  i32.eq
                                  br_if $B14
                                  f64.const 0x1p+0 (;=1;)
                                  local.set $l6
                                  br $B7
                                end
                                local.get $p0
                                i32.const 9478
                                i32.add
                                local.get $l1
                                i32.const 28
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_read_bytes
                                br_if $B12
                                local.get $l1
                                i32.load16_u offset=28
                                local.set $l7
                                local.get $p0
                                i32.const 9482
                                i32.add
                                local.get $l1
                                i32.const 28
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_read_bytes
                                br_if $B11
                                local.get $l1
                                i32.load16_u offset=28
                                local.set $l8
                                f64.const 0x1p-2 (;=0.25;)
                                local.set $l6
                                block $B15
                                  local.get $l7
                                  i32.const 65535
                                  i32.and
                                  local.tee $l7
                                  i32.const 1
                                  i32.ne
                                  br_if $B15
                                  local.get $l8
                                  i32.const 65535
                                  i32.and
                                  i32.const 6
                                  i32.eq
                                  br_if $B8
                                end
                                local.get $l7
                                i32.const 32
                                i32.ne
                                br_if $B10
                                local.get $l3
                                i32.const 6
                                i32.eq
                                br_if $B8
                                local.get $l8
                                i32.const -3
                                i32.add
                                i32.const 65535
                                i32.and
                                i32.const 3
                                i32.lt_u
                                br_if $B8
                                local.get $l3
                                i32.const -7
                                i32.add
                                br_table $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B8 $B8 $B8 $B8 $B8 $B8 $B9 $B9 $B8 $B8 $B9
                              end
                              i32.const 2
                              i32.const 272099
                              i32.const 47
                              call $rm.rm_log
                              unreachable
                            end
                            i32.const 2
                            i32.const 272099
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272099
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        local.get $l3
                        i32.const -6
                        i32.add
                        br_table $B8 $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B8 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B8 $B8 $B8 $B8 $B8 $B8 $B8 $B9 $B9 $B8 $B8 $B9
                      end
                      local.get $l3
                      i32.const -100
                      i32.add
                      i32.const 14
                      i32.lt_u
                      br_if $B8
                      local.get $l3
                      i32.const -65
                      i32.and
                      i32.const 136
                      i32.eq
                      br_if $B8
                      f64.const 0x1p-2 (;=0.25;)
                      f64.const 0x1p+0 (;=1;)
                      local.get $l3
                      i32.const -202
                      i32.add
                      i32.const 8
                      i32.lt_u
                      select
                      local.set $l6
                    end
                    block $B16
                      block $B17
                        block $B18
                          local.get $l3
                          i32.const 23
                          i32.gt_u
                          br_if $B18
                          i32.const 1
                          local.get $l3
                          i32.shl
                          i32.const 8394752
                          i32.and
                          br_if $B17
                        end
                        local.get $l3
                        i32.const -4
                        i32.and
                        i32.const 40
                        i32.eq
                        br_if $B17
                        local.get $l3
                        i32.const -114
                        i32.add
                        i32.const 3
                        i32.gt_u
                        br_if $B16
                      end
                      local.get $p0
                      i32.const 1204
                      i32.add
                      local.get $l1
                      i32.const 28
                      i32.add
                      i32.const 2
                      call $rm.rm_guest_read_bytes
                      br_if $B4
                      f64.const 0x1p-2 (;=0.25;)
                      f64.const 0x1p-1 (;=0.5;)
                      local.get $l1
                      i32.load16_u offset=28
                      i32.const -1022
                      i32.add
                      i32.const 65535
                      i32.and
                      i32.const 6
                      i32.lt_u
                      select
                      local.set $l5
                      br $B7
                    end
                    block $B19
                      block $B20
                        local.get $l3
                        i32.const -9
                        i32.add
                        local.tee $l7
                        i32.const 25
                        i32.gt_u
                        br_if $B20
                        i32.const 1
                        local.get $l7
                        i32.shl
                        i32.const 33751041
                        i32.and
                        br_if $B19
                      end
                      local.get $l3
                      i32.const -52
                      i32.add
                      i32.const 5
                      i32.lt_u
                      br_if $B19
                      local.get $l3
                      i32.const -143
                      i32.add
                      i32.const 9
                      i32.gt_u
                      br_if $B7
                    end
                    f64.const 0x1p-1 (;=0.5;)
                    local.set $l5
                  end
                  i32.const 0
                  i32.const 0
                  f64.load offset=1000528
                  local.get $l4
                  f64.add
                  local.tee $l4
                  local.get $l4
                  f64.const 0x1p-1 (;=0.5;)
                  f64.mul
                  i32.trunc_sat_f64_s
                  i32.const 1
                  i32.shl
                  f64.convert_i32_s
                  local.tee $l4
                  f64.sub
                  f64.store offset=1000528
                  i32.const 0
                  i32.const 0
                  f64.load offset=1000520
                  local.get $l5
                  local.get $l4
                  f64.mul
                  local.get $l6
                  f64.mul
                  f64.sub
                  local.tee $l4
                  f64.store offset=1000520
                  local.get $l4
                  f64.const 0x0p+0 (;=0;)
                  f64.le
                  i32.eqz
                  br_if $B6
                  i32.const 0
                  i64.const 0
                  i64.store offset=1000520
                  i32.const 0
                  i32.const 0
                  i32.store offset=1000580
                end
                i32.const 0
                i32.load offset=1003092
                i32.const 17
                i32.eq
                br_if $B5
                block $B21
                  local.get $l3
                  i32.const -1
                  i32.gt_s
                  br_if $B21
                  i32.const 0
                  i32.load offset=1000572
                  i32.eqz
                  br_if $B5
                  local.get $p0
                  i32.const 10057
                  i32.add
                  local.get $l1
                  i32.const 28
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $l1
                  i32.load8_u offset=28
                  i32.const 1
                  i32.and
                  br_if $B5
                  i32.const 0
                  i32.const 0
                  i32.store offset=1000572
                  br $B5
                end
                block $B22
                  i32.const 0
                  i32.load offset=1003068
                  i32.eqz
                  br_if $B22
                  local.get $l3
                  i32.const 2147483646
                  i32.and
                  i32.const 28
                  i32.ne
                  br_if $B22
                  i32.const 0
                  f64.load offset=1000504
                  local.tee $l4
                  f64.const 0x1.ap+4 (;=26;)
                  f64.ge
                  i32.eqz
                  br_if $B22
                  local.get $l4
                  f64.const 0x1.bp+5 (;=54;)
                  f64.lt
                  i32.eqz
                  br_if $B22
                  local.get $p0
                  i32.const 4076
                  i32.add
                  local.get $l1
                  i32.const 28
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  local.get $p0
                  local.get $l1
                  i32.load16_u offset=28
                  i32.const 16384
                  i32.const -16384
                  local.get $l3
                  i32.const 28
                  i32.eq
                  select
                  i32.add
                  i32.const 65535
                  i32.and
                  f64.const 0x1.8p+1 (;=3;)
                  call $f181
                end
                local.get $p0
                i32.const 5172
                i32.add
                local.get $l1
                i32.const 28
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B1
                local.get $l1
                i32.load8_u offset=28
                i32.const 64
                i32.and
                br_if $B5
                local.get $p0
                i32.const 10096
                i32.add
                local.get $l1
                i32.const 28
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B0
                local.get $l1
                i32.load8_u offset=28
                i32.const 1
                i32.and
                br_if $B5
                block $B23
                  block $B24
                    block $B25
                      local.get $l3
                      i32.const 2
                      i32.ne
                      br_if $B25
                      i32.const 0
                      i32.load offset=1002992
                      i32.eqz
                      br_if $B25
                      i32.const 0
                      i32.load8_u offset=1000605
                      i32.const 1
                      i32.and
                      br_if $B25
                      local.get $p0
                      i32.const 5112
                      i32.add
                      call $f67
                      i32.const 32
                      i32.and
                      i32.eqz
                      br_if $B24
                      local.get $p0
                      i32.const 5108
                      i32.add
                      call $f67
                      i32.const 320
                      i32.and
                      br_if $B24
                      local.get $p0
                      i32.const 1280
                      i32.add
                      call $f61
                      local.tee $l2
                      f32.const 0x1.ep+5 (;=60;)
                      f32.ge
                      i32.eqz
                      br_if $B24
                      local.get $l2
                      f32.const 0x1.88p+6 (;=98;)
                      f32.le
                      i32.eqz
                      br_if $B24
                      i32.const 0
                      i32.const 1
                      i32.store8 offset=1000605
                      local.get $l1
                      i32.const 0
                      i32.store offset=24
                      local.get $l1
                      i64.const 16
                      i64.store offset=16 align=4
                      local.get $l1
                      local.get $p0
                      i32.store offset=12
                      i32.const 2799216
                      local.get $l1
                      i32.const 12
                      i32.add
                      i32.const 4
                      call $f57
                      drop
                      br $B24
                    end
                    local.get $l3
                    i32.const 2147483646
                    i32.and
                    i32.const 22
                    i32.ne
                    br_if $B24
                    i32.const 0
                    i32.load offset=1003064
                    i32.eqz
                    br_if $B24
                    i32.const 1
                    local.set $l7
                    local.get $p0
                    i32.const 5108
                    i32.add
                    call $f67
                    i32.const 64
                    i32.and
                    br_if $B23
                  end
                  i32.const 0
                  local.set $l7
                  i32.const 0
                  i32.load offset=1002996
                  i32.eqz
                  br_if $B5
                  block $B26
                    local.get $l3
                    i32.const -35
                    i32.add
                    br_table $B23 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B23 $B26
                  end
                  local.get $l3
                  i32.const 9
                  i32.ne
                  br_if $B5
                end
                local.get $l1
                i32.const 0
                i32.store offset=8
                local.get $l1
                local.get $p0
                i32.store offset=4
                i32.const 2614792
                local.get $l1
                i32.const 4
                i32.add
                i32.const 2
                call $f57
                i32.eqz
                br_if $B5
                local.get $l1
                local.get $p0
                i32.store
                local.get $p0
                i32.const 2618832
                local.get $l1
                i32.const 1
                call $f57
                i32.const 65535
                i32.and
                i32.const 0
                i32.load offset=1003064
                f64.convert_i32_s
                f64.const 0x1.8p+0 (;=1.5;)
                f64.mul
                f64.const 0x1p+1 (;=2;)
                local.get $l7
                select
                call $f181
              end
              local.get $l1
              i32.const 32
              i32.add
              global.set $stack_pointer
              return
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f178 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    local.set $l2
    block $B0
      block $B1
        block $B2
          local.get $p0
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=1002928
          i32.eqz
          br_if $B2
          local.get $l1
          i32.const 16
          i32.add
          call $f42
          block $B3
            local.get $l1
            i32.load offset=16
            local.get $p0
            i32.eq
            br_if $B3
            i32.const 0
            local.set $l2
            br $B2
          end
          i32.const 0
          i32.load offset=342204
          i32.const 25741896
          i32.add
          local.get $l1
          i32.const 28
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load offset=28
          i32.const 28
          i32.add
          local.get $l1
          i32.const 28
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B0
          block $B4
            block $B5
              block $B6
                local.get $l1
                i32.load offset=28
                i32.const 5
                i32.ne
                br_if $B6
                local.get $p0
                i32.const 0
                i32.load offset=1003092
                i32.const 2
                i32.shl
                i32.const 299264
                i32.add
                i32.load
                call $f55
                i32.eqz
                br_if $B6
                local.get $l1
                local.get $l1
                i32.load offset=24
                i32.store offset=8
                local.get $l1
                local.get $l1
                i64.load offset=16 align=4
                i64.store
                local.get $l1
                call $f171
                i32.const 0
                i32.load offset=1002928
                i32.eq
                br_if $B5
              end
              i32.const 0
              local.set $l2
              i32.const 0
              i32.load offset=1000496
              i32.eqz
              br_if $B2
              i32.const 0
              local.set $l2
              i32.const 1000496
              i32.const 0
              i32.const 2432
              memory.fill
              br $B4
            end
            block $B7
              i32.const 0
              i32.load offset=1000496
              local.get $p0
              i32.ne
              br_if $B7
              i32.const 1
              local.set $l2
              br $B2
            end
            i32.const 1000496
            i32.const 0
            i32.const 2432
            memory.fill
            i32.const 0
            local.get $p0
            i32.store offset=1000496
            i32.const 1
            local.set $l2
          end
          i32.const 0
          i32.const -1
          i32.store offset=1000600
          i32.const 0
          i32.const -2
          i32.store offset=1000560
          i32.const 0
          i64.const -4571364728013586432
          i64.store offset=1000544
          i32.const 0
          i64.const -4571364728013586432
          i64.store offset=1000536
        end
        local.get $l1
        i32.const 32
        i32.add
        global.set $stack_pointer
        local.get $l2
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f179 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        local.get $p0
        i32.const 9478
        i32.add
        local.get $l1
        i32.const 12
        i32.add
        i32.const 2
        call $rm.rm_guest_read_bytes
        br_if $B1
        i32.const -1
        local.set $l2
        block $B2
          local.get $l1
          i32.load16_u offset=12
          i32.const 16
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 9482
          i32.add
          local.get $l1
          i32.const 14
          i32.add
          i32.const 2
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l1
          i32.load16_u offset=14
          local.set $l2
          i32.const 0
          i32.load offset=1003092
          i32.const 17
          i32.ne
          br_if $B2
          local.get $l2
          i32.const -32768
          i32.add
          i32.const -1
          local.get $l2
          i32.extend16_s
          i32.const -32512
          i32.lt_s
          select
          local.set $l2
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        local.get $l2
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f180 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          i32.const 0
          i32.load offset=1000560
          local.get $p1
          i32.eq
          br_if $B2
          i32.const 0
          i64.const 0
          i64.store offset=1000504
          i32.const 0
          local.get $p1
          i32.store offset=1000560
          i32.const 0
          i32.const 0
          i32.store8 offset=1000605
          block $B3
            i32.const 0
            i32.load offset=1003008
            i32.eqz
            br_if $B3
            i32.const 0
            local.set $l3
            block $B4
              block $B5
                block $B6
                  i32.const 0
                  i32.load offset=1003092
                  i32.const 11
                  i32.ne
                  br_if $B6
                  local.get $p1
                  i32.const 18
                  i32.ne
                  br_if $B4
                  i32.const 0
                  i32.load8_u offset=1000604
                  br_if $B3
                  i32.const 0
                  i32.load offset=1000564
                  local.tee $l3
                  i32.const 500
                  i32.ge_s
                  br_if $B5
                  br $B3
                end
                block $B7
                  local.get $p1
                  i32.const -57
                  i32.add
                  i32.const 2
                  i32.lt_u
                  br_if $B7
                  local.get $p1
                  i32.const -118
                  i32.add
                  i32.const 9
                  i32.lt_u
                  br_if $B7
                  i32.const 0
                  local.set $l3
                  local.get $p1
                  i32.const -137
                  i32.add
                  i32.const 1
                  i32.gt_u
                  br_if $B4
                end
                i32.const 0
                i32.load8_u offset=1000604
                br_if $B3
                i32.const 0
                i32.load offset=1000564
                local.tee $l3
                i32.const 500
                i32.lt_s
                br_if $B3
                local.get $p1
                i32.const -137
                i32.add
                i32.const 2
                i32.lt_u
                br_if $B5
                local.get $p1
                i32.const 57
                i32.ne
                br_if $B3
              end
              i32.const 0
              local.get $l3
              i32.const -500
              i32.add
              i32.store offset=1000564
              i32.const 1
              local.set $l3
            end
            i32.const 0
            local.get $l3
            i32.store8 offset=1000604
          end
          block $B8
            i32.const 0
            i32.load offset=1003048
            i32.eqz
            br_if $B8
            i32.const 2
            local.set $l3
            block $B9
              block $B10
                block $B11
                  local.get $p1
                  i32.const -13
                  i32.add
                  br_table $B9 $B11 $B10
                end
                i32.const 0
                local.set $l3
                br $B9
              end
              local.get $p1
              i32.const 25
              i32.ne
              local.get $p1
              i32.const -9
              i32.and
              i32.const 16
              i32.ne
              i32.and
              br_if $B8
              i32.const 0
              i32.load offset=1000572
              local.tee $l3
              i32.eqz
              br_if $B8
              local.get $l3
              i32.const 3
              local.get $l3
              i32.const 3
              i32.lt_s
              select
              i32.const 1
              i32.add
              local.set $l3
            end
            i32.const 0
            local.get $l3
            i32.store offset=1000572
          end
          i32.const 0
          i32.load offset=1003012
          i32.eqz
          br_if $B2
          block $B12
            local.get $p1
            i32.const -8
            i32.add
            br_table $B12 $B2 $B2 $B12 $B2
          end
          local.get $p0
          i32.const 11072
          i32.add
          local.tee $p1
          local.get $l2
          i32.const 8
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l2
          f32.load offset=8
          f32.const 0x1.4p+3 (;=10;)
          f32.lt
          i32.eqz
          br_if $B2
          local.get $l2
          i32.const 1092616192
          i32.store offset=12
          local.get $p1
          local.get $l2
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_write_bytes
          br_if $B0
        end
        local.get $l2
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f181 (type $t23) (param $p0 i32) (param $p1 i32) (param $p2 f64)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 f64)
    global.get $stack_pointer
    i32.const 48
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    local.get $l3
    local.get $p0
    i32.store offset=28
    block $B0
      block $B1
        block $B2
          block $B3
            local.get $p0
            i32.const 4112
            i32.add
            local.tee $l4
            local.get $l3
            i32.const 16
            i32.add
            i32.const 12
            call $rm.rm_guest_read_bytes
            br_if $B3
            local.get $l3
            i32.const 0
            i32.store offset=8
            local.get $l3
            local.get $p2
            local.get $p1
            i32.const 32767
            i32.and
            local.tee $p0
            i32.const 32768
            local.get $p0
            i32.sub
            local.tee $l5
            local.get $p0
            local.get $l5
            i32.lt_u
            select
            f64.convert_i32_u
            f64.const 0x1.921fb54442d18p-14 (;=9.58738e-05;)
            f64.mul
            local.tee $l6
            local.get $l6
            local.get $l6
            f64.mul
            local.tee $l6
            f64.const -0x1.8p+2 (;=-6;)
            f64.div
            local.get $l6
            f64.const -0x1.4p+4 (;=-20;)
            f64.div
            local.get $l6
            f64.const -0x1.5p+5 (;=-42;)
            f64.div
            local.get $l6
            f64.const -0x1.2p+6 (;=-72;)
            f64.div
            local.get $l6
            f64.const -0x1.b8p+6 (;=-110;)
            f64.div
            f64.const 0x1p+0 (;=1;)
            local.get $l6
            f64.const 0x1.38p+7 (;=156;)
            f64.div
            f64.sub
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            local.tee $l6
            f64.neg
            local.get $l6
            local.get $p1
            i32.extend16_s
            i32.const 0
            i32.lt_s
            select
            f64.mul
            f32.demote_f64
            f32.store offset=4
            local.get $l3
            local.get $p2
            local.get $p1
            i32.const 16384
            i32.add
            local.tee $p0
            i32.const 32767
            i32.and
            local.tee $p1
            i32.const 32768
            local.get $p1
            i32.sub
            local.tee $l5
            local.get $p1
            local.get $l5
            i32.lt_u
            select
            f64.convert_i32_u
            f64.const 0x1.921fb54442d18p-14 (;=9.58738e-05;)
            f64.mul
            local.tee $l6
            local.get $l6
            local.get $l6
            f64.mul
            local.tee $l6
            f64.const -0x1.8p+2 (;=-6;)
            f64.div
            local.get $l6
            f64.const -0x1.4p+4 (;=-20;)
            f64.div
            local.get $l6
            f64.const -0x1.5p+5 (;=-42;)
            f64.div
            local.get $l6
            f64.const -0x1.2p+6 (;=-72;)
            f64.div
            local.get $l6
            f64.const -0x1.b8p+6 (;=-110;)
            f64.div
            f64.const 0x1p+0 (;=1;)
            local.get $l6
            f64.const 0x1.38p+7 (;=156;)
            f64.div
            f64.sub
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            f64.const 0x1p+0 (;=1;)
            f64.add
            f64.mul
            local.tee $l6
            f64.neg
            local.get $l6
            local.get $p0
            i32.extend16_s
            i32.const 0
            i32.lt_s
            select
            f64.mul
            f32.demote_f64
            f32.store offset=12
            local.get $l4
            local.get $l3
            i32.const 4
            i32.add
            i32.const 12
            call $rm.rm_guest_write_bytes
            br_if $B2
            i32.const 0
            i32.load offset=342204
            i32.const 5480188
            i32.add
            local.get $l3
            i32.const 28
            i32.add
            i32.const 1
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            local.get $l3
            local.get $l3
            i32.const 44
            i32.add
            local.get $l3
            i32.const 32
            i32.add
            call $rm.rm_guest_call_fp
            local.set $p1
            local.get $l3
            i32.load offset=28
            i32.const 4112
            i32.add
            local.get $l3
            i32.const 16
            i32.add
            i32.const 12
            call $rm.rm_guest_write_bytes
            br_if $B1
            local.get $p1
            i32.const 1
            i32.ne
            br_if $B0
            local.get $l3
            i32.const 48
            i32.add
            global.set $stack_pointer
            return
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272147
        i32.const 49
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 269354
    i32.const 17
    call $rm.rm_log
    unreachable)

  (func $move_direction (type $t15) (param $p0 i32)
    block $B0
      local.get $p0
      call $rm.rm_call_result
      br_if $B0
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      local.get $p0
      i32.const 1
      call $rm.rm_call_arg
      i32.const 65535
      i32.and
      call $f112
      i32.eqz
      br_if $B0
      local.get $p0
      i32.const 1
      call $rm.rm_call_set_result
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 271981
      i32.const 39
      call $rm.rm_log
      unreachable
    end)

  (func $f183 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $l1
    call $f42
    i32.const 0
    local.set $l2
    block $B0
      block $B1
        local.get $p0
        i32.eqz
        br_if $B1
        local.get $p0
        local.get $l1
        i32.load
        i32.ne
        br_if $B1
        local.get $l1
        i32.load offset=8
        i32.const 1029
        i32.add
        local.get $l1
        i32.const 15
        i32.add
        i32.const 1
        call $rm.rm_guest_read_bytes
        br_if $B0
        local.get $l1
        i32.load8_u offset=15
        i32.const 64
        i32.and
        i32.const 6
        i32.shr_u
        local.set $l2
      end
      local.get $l1
      i32.const 16
      i32.add
      global.set $stack_pointer
      local.get $l2
      return
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $blade (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          i32.const 0
          i32.load offset=1002928
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=1003092
          i32.const 17
          i32.eq
          br_if $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.set $l2
          local.get $p0
          i32.const 1
          call $rm.rm_call_arg
          local.tee $l3
          i32.eqz
          br_if $B2
          local.get $l3
          i32.const 16
          i32.add
          local.get $l1
          i32.const 11
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load8_u offset=11
          br_if $B2
          local.get $l3
          i32.const 12
          i32.add
          local.get $l1
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l1
          i32.load offset=12
          local.get $l2
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 2
          call $rm.rm_call_arg
          local.get $l3
          i32.const 192
          i32.add
          i32.eq
          br_if $B2
          local.get $l2
          call $f178
          i32.eqz
          br_if $B2
          local.get $l2
          call $f179
          local.set $p0
          local.get $l3
          i32.const 136
          i32.add
          call $f65
          local.set $l4
          local.get $p0
          i32.const 0
          i32.lt_s
          br_if $B2
          local.get $l3
          i32.const 132
          i32.add
          call $f65
          local.get $l2
          i32.const 12700
          i32.add
          call $f65
          i32.ne
          br_if $B2
          local.get $l2
          local.get $p0
          call $f180
          i32.const 125
          local.set $l2
          block $B3
            block $B4
              i32.const 0
              i32.load offset=1002992
              i32.eqz
              br_if $B4
              local.get $p0
              i32.const 2
              i32.gt_u
              br_if $B4
              local.get $l4
              i32.eqz
              br_if $B3
            end
            block $B5
              i32.const 0
              i32.load offset=1003080
              i32.eqz
              br_if $B5
              block $B6
                block $B7
                  local.get $p0
                  br_table $B6 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B6 $B7
                end
                local.get $p0
                i32.const 44
                i32.ne
                br_if $B5
              end
              local.get $l4
              i32.eqz
              br_if $B3
            end
            block $B8
              i32.const 0
              i32.load offset=1003072
              i32.eqz
              br_if $B8
              local.get $p0
              i32.const 25
              i32.gt_u
              br_if $B8
              i32.const 1
              local.get $p0
              i32.shl
              i32.const 50397184
              i32.and
              br_if $B3
            end
            block $B9
              i32.const 0
              i32.load offset=1003084
              i32.eqz
              br_if $B9
              local.get $p0
              i32.const 4
              i32.ne
              br_if $B9
              local.get $l4
              i32.const 4
              i32.eq
              br_if $B3
            end
            block $B10
              i32.const 0
              i32.load offset=1003016
              i32.eqz
              br_if $B10
              local.get $p0
              i32.const 6
              i32.eq
              br_if $B3
            end
            block $B11
              i32.const 0
              i32.load offset=1003012
              i32.eqz
              br_if $B11
              local.get $p0
              i32.const -8
              i32.add
              br_table $B3 $B11 $B11 $B3 $B11
            end
            block $B12
              i32.const 0
              i32.load offset=1003032
              i32.eqz
              br_if $B12
              local.get $p0
              i32.const -23
              i32.add
              br_table $B3 $B12 $B3 $B12
            end
            block $B13
              i32.const 0
              i32.load offset=1002988
              i32.eqz
              br_if $B13
              local.get $p0
              i32.const 3
              i32.eq
              br_if $B3
            end
            block $B14
              i32.const 0
              i32.load offset=1003040
              i32.eqz
              br_if $B14
              local.get $l4
              br_if $B14
              local.get $p0
              i32.const 16
              i32.eq
              br_if $B3
              local.get $p0
              i32.const 2147483643
              i32.and
              i32.const 11
              i32.eq
              br_if $B3
              local.get $p0
              i32.const -22
              i32.add
              i32.const 22
              i32.lt_u
              br_if $B3
              local.get $p0
              i32.const -49
              i32.add
              i32.const 2
              i32.lt_u
              br_if $B3
            end
            block $B15
              i32.const 0
              i32.load offset=1003044
              i32.eqz
              br_if $B15
              local.get $p0
              i32.const 18
              i32.ne
              local.get $p0
              i32.const 54
              i32.ne
              i32.and
              br_if $B15
              local.get $l4
              i32.const 1
              i32.eq
              br_if $B3
            end
            i32.const 125
            i32.const 100
            local.get $p0
            i32.const 46
            i32.eq
            select
            i32.const 100
            i32.const 0
            i32.load offset=1003060
            select
            local.set $l2
          end
          block $B16
            i32.const 0
            i32.load offset=1003056
            i32.eqz
            br_if $B16
            block $B17
              block $B18
                local.get $p0
                br_table $B17 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B17 $B18
              end
              local.get $p0
              i32.const 44
              i32.ne
              br_if $B16
            end
            local.get $l4
            br_if $B16
            i32.const 0
            i32.load offset=1000576
            local.set $p0
            i32.const 0
            i32.const 0
            i32.store offset=1000576
            local.get $p0
            i32.const 10
            i32.mul
            local.get $l2
            i32.add
            local.set $l2
          end
          block $B19
            i32.const 0
            i32.load offset=1003092
            i32.const 11
            i32.ne
            br_if $B19
            local.get $l4
            i32.const 1
            i32.gt_s
            br_if $B19
            i32.const 0
            i32.load offset=1000572
            i32.const 5
            i32.mul
            local.set $l4
            i32.const 0
            local.set $p0
            block $B20
              i32.const 0
              i32.load offset=1003000
              i32.eqz
              br_if $B20
              i32.const 0
              i32.load offset=1000580
              i32.const 500
              i32.div_s
              i32.const 3
              i32.mul
              local.set $p0
            end
            local.get $l4
            local.get $l2
            i32.add
            local.get $p0
            i32.add
            i32.const 50
            i32.const 0
            i32.const 0
            i32.load8_u offset=1000604
            select
            i32.add
            local.set $l2
          end
          local.get $l3
          local.get $l2
          call $f185
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f185 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      block $B1
        local.get $p0
        i32.const 56
        i32.add
        local.tee $p0
        local.get $l2
        i32.const 12
        i32.add
        i32.const 2
        call $rm.rm_guest_read_bytes
        br_if $B1
        block $B2
          local.get $p1
          i32.const 100
          i32.eq
          br_if $B2
          local.get $l2
          i32.load16_s offset=12
          local.tee $l3
          i32.const 1
          i32.lt_s
          br_if $B2
          local.get $l2
          local.get $p1
          local.get $l3
          i32.mul
          i32.const 100
          i32.div_s
          local.tee $p1
          i32.const 1
          local.get $p1
          i32.const 1
          i32.gt_s
          select
          local.tee $p1
          i32.const 32767
          local.get $p1
          i32.const 32767
          i32.lt_s
          select
          i32.store16 offset=14
          local.get $p0
          local.get $l2
          i32.const 14
          i32.add
          i32.const 2
          call $rm.rm_guest_write_bytes
          br_if $B0
        end
        local.get $l2
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $stance_meter (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 f32)
    (local $l4 f32)
    (local $l5 f32)
    (local $l6 f32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=1002928
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load offset=1003092
            i32.const 17
            i32.ne
            br_if $B3
            i32.const 0
            i32.load offset=1000496
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 0
            call $rm.rm_call_arg
            local.set $l2
            local.get $p0
            i32.const 1
            call $rm.rm_call_arg
            local.set $p0
            local.get $l2
            i32.eqz
            br_if $B3
            local.get $p0
            i32.eqz
            br_if $B3
            local.get $l2
            i32.const 256
            i32.add
            local.get $l1
            i32.const 4
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load offset=4
            i32.const 1180324934
            i32.ne
            br_if $B3
            local.get $p0
            local.get $l1
            i32.const 8
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            f32.load offset=8
            local.set $l3
            local.get $p0
            i32.const 4
            i32.add
            local.get $l1
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l3
            f32.const 0x0p+0 (;=0;)
            f32.ge
            i32.eqz
            br_if $B3
            local.get $l3
            f32.const 0x1.2p+12 (;=4608;)
            f32.lt
            i32.eqz
            br_if $B3
            local.get $l1
            f32.load offset=12
            local.tee $l4
            f32.const 0x0p+0 (;=0;)
            f32.ge
            i32.eqz
            br_if $B3
            local.get $l4
            f32.const 0x1.f8p+9 (;=1008;)
            f32.lt
            i32.eqz
            br_if $B3
            local.get $l3
            local.get $l3
            f32.const 0x1.2p+7 (;=144;)
            f32.div
            local.tee $l5
            i32.trunc_sat_f32_s
            i32.const 144
            i32.mul
            f32.convert_i32_s
            f32.ne
            br_if $B3
            local.get $l4
            local.get $l4
            f32.const 0x1.2p+6 (;=72;)
            f32.div
            local.tee $l6
            i32.trunc_sat_f32_s
            i32.const 72
            i32.mul
            f32.convert_i32_s
            f32.ne
            br_if $B3
            local.get $p0
            i32.const 8
            i32.add
            call $f61
            local.get $l3
            f32.const 0x1.2p+7 (;=144;)
            f32.add
            f32.ne
            br_if $B3
            local.get $p0
            i32.const 12
            i32.add
            call $f61
            local.get $l4
            f32.const 0x1.2p+6 (;=72;)
            f32.add
            f32.ne
            br_if $B3
            block $B4
              local.get $l6
              f32.const 0x1p+5 (;=32;)
              f32.mul
              local.get $l5
              f32.add
              i32.trunc_sat_f32_s
              local.tee $p0
              i32.const 129
              i32.gt_s
              br_if $B4
              i32.const 0
              local.get $p0
              i32.const 65
              i32.rem_s
              i32.store offset=1000588
              i32.const 0
              i32.const 0
              f64.load offset=1000512
              f64.store offset=1000544
              i32.const 0
              i32.const 1
              i32.const 2
              local.get $p0
              i32.const 65
              i32.lt_s
              select
              i32.store offset=1000592
              i32.const 0
              i32.const 0
              i32.store offset=1000596
              br $B3
            end
            local.get $p0
            i32.const 130
            i32.eq
            br_if $B3
            local.get $p0
            i32.const 135
            i32.gt_u
            br_if $B3
            i32.const 0
            i32.load offset=1000588
            i32.eqz
            br_if $B3
            i32.const 0
            local.get $p0
            i32.const -130
            i32.add
            i32.store offset=1000596
          end
          local.get $l1
          i32.const 16
          i32.add
          global.set $stack_pointer
          return
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $capture_hit (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 f64)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=1002928
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load offset=1003008
            i32.const 0
            i32.load offset=1003000
            i32.or
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 1
            call $rm.rm_call_arg
            local.set $l2
            local.get $p0
            i32.const 2
            call $rm.rm_call_arg
            local.set $l3
            local.get $p0
            i32.const 6
            call $rm.rm_call_arg
            local.set $p0
            local.get $l2
            i32.eqz
            br_if $B3
            local.get $l3
            i32.eqz
            br_if $B3
            local.get $p0
            i32.eqz
            br_if $B3
            local.get $l2
            i32.const 109
            i32.add
            local.get $l1
            i32.const 10
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load8_u offset=10
            i32.const 1
            i32.ne
            br_if $B3
            local.get $l2
            i32.const 16
            i32.add
            local.get $l1
            i32.const 11
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            i32.load8_u offset=11
            br_if $B3
            local.get $l2
            i32.const 12
            i32.add
            local.get $l1
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l1
            i32.load offset=12
            local.tee $l4
            call $f178
            i32.eqz
            br_if $B3
            local.get $l4
            call $f179
            local.tee $l5
            i32.const 0
            i32.lt_s
            br_if $B3
            block $B4
              block $B5
                i32.const 0
                i32.load offset=1003092
                i32.const 17
                i32.ne
                br_if $B5
                local.get $l2
                local.get $l4
                i32.const 12320
                i32.add
                i32.eq
                br_if $B4
                local.get $l2
                local.get $l4
                i32.const 12504
                i32.add
                i32.eq
                br_if $B4
                br $B3
              end
              local.get $l2
              i32.const 132
              i32.add
              call $f65
              local.get $l4
              i32.const 12700
              i32.add
              call $f65
              i32.ne
              br_if $B3
            end
            local.get $l4
            local.get $l5
            call $f180
            i32.const 0
            f64.load offset=1000512
            i32.const 0
            f64.load offset=1000544
            f64.sub
            local.set $l6
            block $B6
              local.get $l3
              call $f188
              local.tee $l4
              br_if $B6
              i32.const 0
              i32.const 0
              i32.load offset=1001376
              local.tee $l4
              i32.const 1
              i32.add
              i32.store offset=1001376
              local.get $l4
              i32.const 16
              i32.rem_s
              i32.const 48
              i32.mul
              i32.const 1000608
              i32.add
              local.set $l4
            end
            local.get $l2
            i32.const 52
            i32.add
            call $f67
            local.set $l7
            local.get $p0
            i32.const 6
            i32.add
            call $f66
            local.set $l8
            i32.const 0
            i32.load offset=1000592
            i32.const 0
            local.get $l6
            f64.const 0x1p+2 (;=4;)
            f64.le
            local.tee $p0
            select
            local.set $l9
            i32.const 0
            i32.load offset=1000596
            i32.const 0
            local.get $p0
            select
            local.set $l10
            i32.const 0
            f64.load offset=1000512
            local.set $l6
            block $B7
              block $B8
                i32.const 0
                i32.load offset=1003092
                i32.const 11
                i32.ne
                br_if $B8
                local.get $l5
                i32.const 18
                i32.eq
                local.set $p0
                br $B7
              end
              i32.const 1
              local.set $p0
              local.get $l5
              i32.const -57
              i32.add
              i32.const 2
              i32.lt_u
              br_if $B7
              local.get $l5
              i32.const -118
              i32.add
              i32.const 9
              i32.lt_u
              local.get $l5
              i32.const -137
              i32.add
              i32.const 2
              i32.lt_u
              i32.or
              local.set $p0
            end
            local.get $l4
            local.get $l6
            f64.store offset=32
            local.get $l4
            local.get $l9
            i32.store offset=24
            local.get $l4
            local.get $l10
            i32.store offset=20
            local.get $l4
            local.get $l8
            i32.store offset=16
            local.get $l4
            i32.const 0
            i32.store offset=12
            local.get $l4
            local.get $l7
            i32.store offset=8
            local.get $l4
            local.get $l2
            i32.store offset=4
            local.get $l4
            local.get $l3
            i32.store
            i32.const 0
            i32.load8_u offset=1000604
            local.set $l2
            local.get $l4
            i32.const 0
            i32.store offset=43 align=1
            local.get $l4
            i32.const 0
            i32.store8 offset=42
            local.get $l4
            local.get $l2
            i32.store8 offset=41
            local.get $l4
            local.get $p0
            i32.store8 offset=40
            local.get $l4
            i32.const 0
            i32.store offset=28
            local.get $l4
            i32.const 0
            i32.store8 offset=47
          end
          local.get $l1
          i32.const 16
          i32.add
          global.set $stack_pointer
          return
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f188 (type $t3) (param $p0 i32) (result i32)
    block $B0
      i32.const 0
      i32.load offset=1000608
      local.get $p0
      i32.ne
      br_if $B0
      i32.const 1000608
      return
    end
    block $B1
      i32.const 0
      i32.load offset=1000656
      local.get $p0
      i32.ne
      br_if $B1
      i32.const 1000656
      return
    end
    block $B2
      i32.const 0
      i32.load offset=1000704
      local.get $p0
      i32.ne
      br_if $B2
      i32.const 1000704
      return
    end
    block $B3
      i32.const 0
      i32.load offset=1000752
      local.get $p0
      i32.ne
      br_if $B3
      i32.const 1000752
      return
    end
    block $B4
      i32.const 0
      i32.load offset=1000800
      local.get $p0
      i32.ne
      br_if $B4
      i32.const 1000800
      return
    end
    block $B5
      i32.const 0
      i32.load offset=1000848
      local.get $p0
      i32.ne
      br_if $B5
      i32.const 1000848
      return
    end
    block $B6
      i32.const 0
      i32.load offset=1000896
      local.get $p0
      i32.ne
      br_if $B6
      i32.const 1000896
      return
    end
    block $B7
      i32.const 0
      i32.load offset=1000944
      local.get $p0
      i32.ne
      br_if $B7
      i32.const 1000944
      return
    end
    block $B8
      i32.const 0
      i32.load offset=1000992
      local.get $p0
      i32.ne
      br_if $B8
      i32.const 1000992
      return
    end
    block $B9
      i32.const 0
      i32.load offset=1001040
      local.get $p0
      i32.ne
      br_if $B9
      i32.const 1001040
      return
    end
    block $B10
      i32.const 0
      i32.load offset=1001088
      local.get $p0
      i32.ne
      br_if $B10
      i32.const 1001088
      return
    end
    block $B11
      i32.const 0
      i32.load offset=1001136
      local.get $p0
      i32.ne
      br_if $B11
      i32.const 1001136
      return
    end
    block $B12
      i32.const 0
      i32.load offset=1001184
      local.get $p0
      i32.ne
      br_if $B12
      i32.const 1001184
      return
    end
    block $B13
      i32.const 0
      i32.load offset=1001232
      local.get $p0
      i32.ne
      br_if $B13
      i32.const 1001232
      return
    end
    block $B14
      i32.const 0
      i32.load offset=1001280
      local.get $p0
      i32.ne
      br_if $B14
      i32.const 1001280
      return
    end
    i32.const 1001328
    i32.const 0
    i32.const 0
    i32.load offset=1001328
    local.get $p0
    i32.eq
    select)

  (func $hit_damage (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 0
    call $f190)

  (func $f190 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 272
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      i32.const 0
      i32.load offset=1002928
      i32.eqz
      br_if $B0
      i32.const 0
      i32.load offset=1003008
      i32.const 0
      i32.load offset=1003000
      i32.or
      i32.eqz
      br_if $B0
      local.get $p0
      local.get $l2
      i32.const 144
      i32.add
      call $rm.rm_hit_context
      i32.const 1
      i32.ne
      br_if $B0
      local.get $l2
      i32.load offset=156
      local.tee $l3
      i32.eqz
      br_if $B0
      block $B1
        block $B2
          i32.const 0
          i32.load offset=1000608
          local.get $l3
          i32.ne
          br_if $B2
          i32.const 1000608
          local.set $l3
          br $B1
        end
        block $B3
          i32.const 0
          i32.load offset=1000656
          local.get $l3
          i32.ne
          br_if $B3
          i32.const 1000656
          local.set $l3
          br $B1
        end
        block $B4
          i32.const 0
          i32.load offset=1000704
          local.get $l3
          i32.ne
          br_if $B4
          i32.const 1000704
          local.set $l3
          br $B1
        end
        block $B5
          i32.const 0
          i32.load offset=1000752
          local.get $l3
          i32.ne
          br_if $B5
          i32.const 1000752
          local.set $l3
          br $B1
        end
        block $B6
          i32.const 0
          i32.load offset=1000800
          local.get $l3
          i32.ne
          br_if $B6
          i32.const 1000800
          local.set $l3
          br $B1
        end
        block $B7
          i32.const 0
          i32.load offset=1000848
          local.get $l3
          i32.ne
          br_if $B7
          i32.const 1000848
          local.set $l3
          br $B1
        end
        block $B8
          i32.const 0
          i32.load offset=1000896
          local.get $l3
          i32.ne
          br_if $B8
          i32.const 1000896
          local.set $l3
          br $B1
        end
        block $B9
          i32.const 0
          i32.load offset=1000944
          local.get $l3
          i32.ne
          br_if $B9
          i32.const 1000944
          local.set $l3
          br $B1
        end
        block $B10
          i32.const 0
          i32.load offset=1000992
          local.get $l3
          i32.ne
          br_if $B10
          i32.const 1000992
          local.set $l3
          br $B1
        end
        block $B11
          i32.const 0
          i32.load offset=1001040
          local.get $l3
          i32.ne
          br_if $B11
          i32.const 1001040
          local.set $l3
          br $B1
        end
        block $B12
          i32.const 0
          i32.load offset=1001088
          local.get $l3
          i32.ne
          br_if $B12
          i32.const 1001088
          local.set $l3
          br $B1
        end
        block $B13
          i32.const 0
          i32.load offset=1001136
          local.get $l3
          i32.ne
          br_if $B13
          i32.const 1001136
          local.set $l3
          br $B1
        end
        block $B14
          i32.const 0
          i32.load offset=1001184
          local.get $l3
          i32.ne
          br_if $B14
          i32.const 1001184
          local.set $l3
          br $B1
        end
        block $B15
          i32.const 0
          i32.load offset=1001232
          local.get $l3
          i32.ne
          br_if $B15
          i32.const 1001232
          local.set $l3
          br $B1
        end
        block $B16
          i32.const 0
          i32.load offset=1001280
          local.get $l3
          i32.ne
          br_if $B16
          i32.const 1001280
          local.set $l3
          br $B1
        end
        i32.const 0
        i32.load offset=1001328
        local.get $l3
        i32.ne
        br_if $B0
        i32.const 1001328
        local.set $l3
      end
      local.get $l2
      local.get $l3
      i64.load offset=40
      i64.store offset=136
      local.get $l2
      local.get $l3
      i64.load offset=32
      i64.store offset=128
      local.get $l2
      local.get $l3
      i64.load offset=24
      i64.store offset=120
      local.get $l2
      local.get $l3
      i64.load offset=16
      i64.store offset=112
      local.get $l2
      local.get $l3
      i64.load offset=8
      i64.store offset=104
      local.get $l2
      local.get $l3
      i64.load
      i64.store offset=96
      block $B17
        local.get $p1
        i32.eqz
        br_if $B17
        local.get $l3
        i32.const 0
        i32.store
      end
      local.get $l2
      i32.load offset=152
      i32.eqz
      br_if $B0
      local.get $l2
      i32.load offset=240
      i32.const 1
      i32.ne
      br_if $B0
      local.get $l2
      i32.load offset=256
      br_if $B0
      local.get $l2
      i32.load offset=192
      local.get $l2
      i32.load offset=100
      i32.ne
      br_if $B0
      local.get $l2
      i32.load offset=196
      local.get $l2
      i32.load offset=104
      i32.ne
      br_if $B0
      local.get $l2
      i32.load offset=144
      local.tee $l4
      i32.const 0
      i32.load offset=1000496
      i32.ne
      br_if $B0
      i32.const 0
      f64.load offset=1000512
      local.get $l2
      f64.load offset=128
      f64.sub
      f64.const 0x1p+2 (;=4;)
      f64.gt
      br_if $B0
      local.get $l4
      call $f178
      i32.eqz
      br_if $B0
      block $B18
        local.get $p1
        i32.eqz
        br_if $B18
        local.get $l2
        i32.load8_u offset=138
        i32.const 1
        i32.ne
        br_if $B0
        local.get $l2
        i32.load offset=248
        i32.eqz
        br_if $B0
        local.get $l2
        i32.load offset=252
        i32.eqz
        br_if $B0
        local.get $l2
        i32.load offset=244
        i32.eqz
        br_if $B0
        local.get $l2
        i32.load offset=260
        i32.const 1
        i32.ne
        br_if $B0
        local.get $l2
        i32.load offset=216
        local.get $l2
        i32.load offset=108
        i32.ne
        br_if $B0
        local.get $l2
        local.get $l2
        i64.load offset=136
        i64.store offset=40
        local.get $l2
        local.get $l2
        i64.load offset=128
        i64.store offset=32
        local.get $l2
        local.get $l2
        i64.load offset=120
        i64.store offset=24
        local.get $l2
        local.get $l2
        i64.load offset=112
        i64.store offset=16
        local.get $l2
        local.get $l2
        i64.load offset=104
        i64.store offset=8
        local.get $l2
        local.get $l2
        i64.load offset=96
        i64.store
        local.get $l2
        call $f191
        br $B0
      end
      local.get $l3
      i32.const 1
      i32.store8 offset=42
      local.get $l3
      local.get $l2
      i32.load offset=216
      i32.store offset=12
      local.get $l2
      local.get $l2
      i64.load offset=136
      i64.store offset=88
      local.get $l2
      local.get $l2
      i64.load offset=128
      i64.store offset=80
      local.get $l2
      local.get $l2
      i64.load offset=120
      i64.store offset=72
      local.get $l2
      local.get $l2
      i64.load offset=112
      i64.store offset=64
      local.get $l2
      local.get $l2
      i64.load offset=104
      i64.store offset=56
      local.get $l2
      local.get $l2
      i64.load offset=96
      i64.store offset=48
      local.get $p0
      local.get $l2
      i32.const 48
      i32.add
      call $f192
    end
    local.get $l2
    i32.const 272
    i32.add
    global.set $stack_pointer)

  (func $f191 (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              local.get $p0
              i32.load
              i32.const 5160
              i32.add
              local.get $l1
              i32.const 28
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B4
              local.get $l1
              i32.load offset=28
              local.tee $l2
              i32.eqz
              br_if $B0
              i32.const 100
              i32.const 0
              local.get $p0
              i32.load offset=16
              local.tee $l3
              i32.const 7
              i32.gt_s
              select
              local.set $l4
              local.get $l2
              i32.const 1048
              i32.add
              local.set $l2
              i32.const 0
              local.set $l5
              i32.const 0
              local.set $l6
              i32.const 0
              local.set $l7
              loop $L5
                local.get $l2
                local.get $l1
                i32.const 28
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B3
                block $B6
                  block $B7
                    local.get $l1
                    i32.load offset=28
                    local.tee $l8
                    br_if $B7
                    i32.const 0
                    local.set $l8
                    br $B6
                  end
                  local.get $l8
                  i32.const 1
                  i32.add
                  local.get $l1
                  i32.const 28
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  local.get $l5
                  local.get $l1
                  i32.load8_u offset=28
                  local.tee $l8
                  i32.add
                  local.set $l5
                  local.get $l6
                  local.get $l8
                  i32.const 0
                  i32.ne
                  i32.add
                  local.set $l6
                end
                local.get $l8
                local.get $l4
                local.get $l3
                local.get $l7
                i32.eq
                select
                local.set $l4
                local.get $l2
                i32.const 4
                i32.add
                local.set $l2
                local.get $l7
                i32.const 1
                i32.add
                local.tee $l7
                i32.const 8
                i32.eq
                br_if $B1
                br $L5
              end
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      local.get $l5
      i32.eqz
      br_if $B0
      local.get $l4
      i32.eqz
      br_if $B0
      i32.const 40
      local.set $l2
      block $B8
        local.get $l3
        i32.const 7
        i32.gt_s
        br_if $B8
        local.get $l4
        local.get $l6
        i32.mul
        i32.const 100
        i32.mul
        local.get $l5
        i32.div_s
        i32.const 1
        i32.shl
        i32.const 4
        i32.add
        i32.const 5
        i32.div_s
        local.set $l2
      end
      block $B9
        local.get $p0
        i32.load offset=24
        local.tee $l8
        i32.const 1
        i32.ne
        br_if $B9
        local.get $l2
        i32.const 12
        i32.mul
        i32.const 10
        i32.div_s
        local.set $l2
      end
      local.get $l2
      i32.eqz
      br_if $B0
      i32.const 0
      i32.const 0
      i32.load offset=1000580
      local.tee $l7
      i32.const 500
      i32.div_s
      local.tee $l5
      local.get $p0
      i32.load offset=20
      local.tee $l4
      local.get $l5
      local.get $l4
      i32.gt_s
      select
      local.tee $l6
      i32.const -18
      i32.mul
      i32.const 300
      i32.add
      i32.const 3
      i32.const 2
      i32.const 0
      i32.load offset=1003000
      select
      i32.mul
      local.tee $l5
      i32.store offset=1000584
      i32.const 0
      local.get $l5
      f64.convert_i32_s
      f64.store offset=1000520
      i32.const 0
      local.get $l7
      local.get $l6
      i32.const 500
      i32.mul
      local.tee $l6
      local.get $l7
      local.get $l6
      i32.gt_s
      select
      local.get $l2
      i32.add
      local.tee $l7
      i32.const 2500
      local.get $l7
      i32.const 2500
      i32.lt_s
      select
      local.tee $l7
      i32.store offset=1000580
      block $B10
        i32.const 0
        i32.load offset=1003008
        i32.eqz
        br_if $B10
        local.get $p0
        i32.load8_u offset=40
        i32.const 1
        i32.and
        br_if $B10
        i32.const 0
        local.get $l7
        i32.const 500
        i32.div_s
        i32.const 2
        i32.shl
        i32.const 299344
        i32.add
        i32.load
        local.get $l2
        i32.mul
        i32.const 1000
        i32.div_s
        i32.const 3
        i32.mul
        i32.const 2
        i32.div_s
        i32.const 0
        i32.load offset=1000564
        i32.add
        local.tee $l7
        i32.const 2500
        local.get $l7
        i32.const 2500
        i32.lt_s
        select
        i32.store offset=1000564
      end
      i32.const 0
      i32.load8_u offset=1000606
      br_if $B0
      local.get $l1
      i32.const 16
      i32.add
      i32.const 0
      i32.load offset=1000564
      i32.store
      local.get $l1
      i32.const 20
      i32.add
      local.get $l5
      i32.store
      local.get $l1
      i32.const 24
      i32.add
      i32.const 267594
      i32.const 269597
      i32.const 271181
      local.get $l8
      i32.const 2
      i32.eq
      select
      local.get $l8
      i32.const 1
      i32.eq
      select
      i32.store
      local.get $l1
      local.get $l4
      i32.store offset=4
      local.get $l1
      local.get $l3
      i32.store offset=8
      local.get $l1
      local.get $l2
      i32.store offset=12
      local.get $l1
      i32.const 0
      i32.load offset=1003092
      i32.store
      i32.const 273824
      local.get $l1
      call $f52
      i32.const 0
      i32.const 1
      i32.store8 offset=1000606
    end
    local.get $l1
    i32.const 32
    i32.add
    global.set $stack_pointer)

  (func $f192 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 f64)
    (local $l4 i32)
    i32.const 0
    local.set $l2
    block $B0
      i32.const 0
      i32.load offset=1003092
      i32.const 17
      i32.ne
      br_if $B0
      block $B1
        i32.const 0
        i32.load offset=1003000
        i32.eqz
        br_if $B1
        i32.const 0
        f64.load offset=1000520
        local.tee $l3
        f64.const 0x0p+0 (;=0;)
        f64.gt
        i32.eqz
        br_if $B1
        i32.const 0
        local.set $l2
        local.get $l3
        i32.const 0
        i32.load offset=1000584
        i32.const 3
        i32.div_s
        f64.convert_i32_s
        f64.le
        i32.eqz
        br_if $B1
        i32.const 0
        i32.load offset=1000580
        i32.const 500
        i32.div_s
        local.get $p1
        i32.load offset=20
        i32.sub
        local.tee $l2
        i32.const 0
        local.get $l2
        i32.const 0
        i32.gt_s
        select
        i32.const 3
        i32.mul
        local.set $l2
      end
      local.get $p1
      i32.load8_u offset=41
      local.set $l4
      local.get $p0
      i32.const 2
      call $rm.rm_call_arg
      local.set $p1
      local.get $l2
      i32.const 50
      i32.add
      local.get $l2
      local.get $l4
      select
      local.tee $l2
      i32.eqz
      br_if $B0
      local.get $p1
      i32.const -1
      i32.add
      i32.const 32766
      i32.gt_u
      br_if $B0
      local.get $p0
      i32.const 2
      local.get $l2
      i32.const 100
      i32.add
      local.get $p1
      i32.mul
      i32.const 100
      i32.div_u
      local.tee $l2
      i32.const 32767
      local.get $l2
      i32.const 32767
      i32.lt_u
      select
      call $rm.rm_call_set_arg
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 271942
      i32.const 38
      call $rm.rm_log
      unreachable
    end)

  (func $hit_settle (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 1
    call $f190)

  (func $pierce (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              i32.const 0
              i32.load offset=1002928
              i32.eqz
              br_if $B4
              i32.const 0
              i32.load offset=1003036
              i32.eqz
              br_if $B4
              i32.const 0
              local.set $l2
              i32.const 1001404
              local.set $l3
              local.get $p0
              i32.const 0
              call $rm.rm_call_arg
              local.set $l4
              local.get $p0
              i32.const 1
              call $rm.rm_call_arg
              local.set $p0
              block $B5
                block $B6
                  block $B7
                    block $B8
                      loop $L9
                        local.get $l3
                        i32.const -24
                        i32.add
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B5
                        local.get $l3
                        i32.const -16
                        i32.add
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B8
                        local.get $l3
                        i32.const -8
                        i32.add
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B7
                        local.get $l3
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B6
                        local.get $l3
                        i32.const 32
                        i32.add
                        local.set $l3
                        local.get $l2
                        i32.const 4
                        i32.add
                        local.tee $l2
                        i32.const 64
                        i32.ne
                        br_if $L9
                      end
                      i32.const 0
                      i32.const 0
                      i32.load offset=1002916
                      local.tee $l2
                      i32.const 1
                      i32.add
                      i32.const 64
                      i32.rem_s
                      i32.store offset=1002916
                      local.get $l2
                      i32.const 3
                      i32.shl
                      local.tee $l3
                      i32.const 1001384
                      i32.add
                      i32.const -1
                      i32.store
                      local.get $l3
                      i32.const 1001380
                      i32.add
                      local.get $l4
                      i32.store
                      br $B5
                    end
                    local.get $l2
                    i32.const 1
                    i32.add
                    local.set $l2
                    br $B5
                  end
                  local.get $l2
                  i32.const 2
                  i32.add
                  local.set $l2
                  br $B5
                end
                local.get $l2
                i32.const 3
                i32.add
                local.set $l2
              end
              local.get $l2
              i32.const 3
              i32.shl
              i32.const 1001384
              i32.add
              i32.const 0
              i32.store
              local.get $p0
              i32.eqz
              br_if $B4
              local.get $p0
              local.get $l1
              i32.const 4
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B3
              local.get $l1
              i32.load offset=4
              i32.const 0
              i32.load offset=342204
              i32.const 24517096
              i32.add
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 4
              i32.add
              local.get $l1
              i32.const 8
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B2
              local.get $l1
              i32.load offset=8
              i32.const 52
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 33
              i32.add
              local.get $l1
              i32.const 13
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l1
              i32.load8_u offset=13
              i32.eqz
              br_if $B4
              local.get $p0
              i32.const 20
              i32.add
              local.get $l1
              i32.const 14
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B0
              local.get $l1
              i32.load16_u offset=14
              br_if $B4
              local.get $p0
              i32.const 34
              i32.add
              local.tee $l5
              call $f66
              local.set $l3
              local.get $p0
              i32.const 12
              i32.add
              call $f65
              local.set $l2
              local.get $l3
              i32.const -1
              i32.add
              local.tee $l3
              i32.const 255
              i32.and
              i32.const 14
              i32.gt_u
              br_if $B4
              local.get $l2
              call $f178
              i32.eqz
              br_if $B4
              local.get $l2
              call $f179
              i32.const 37
              i32.ne
              br_if $B4
              local.get $l5
              local.get $l3
              i32.const 255
              i32.and
              i32.const 5
              i32.rem_u
              i32.const 11
              i32.add
              call $f129
              i32.const 0
              local.set $l2
              i32.const 1001404
              local.set $l3
              block $B10
                block $B11
                  block $B12
                    block $B13
                      loop $L14
                        local.get $l3
                        i32.const -24
                        i32.add
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B10
                        local.get $l3
                        i32.const -16
                        i32.add
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B13
                        local.get $l3
                        i32.const -8
                        i32.add
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B12
                        local.get $l3
                        i32.load
                        local.get $l4
                        i32.eq
                        br_if $B11
                        local.get $l3
                        i32.const 32
                        i32.add
                        local.set $l3
                        local.get $l2
                        i32.const 4
                        i32.add
                        local.tee $l2
                        i32.const 64
                        i32.ne
                        br_if $L14
                      end
                      i32.const 0
                      i32.const 0
                      i32.load offset=1002916
                      local.tee $l2
                      i32.const 1
                      i32.add
                      i32.const 64
                      i32.rem_s
                      i32.store offset=1002916
                      local.get $l2
                      i32.const 3
                      i32.shl
                      local.tee $l3
                      i32.const 1001384
                      i32.add
                      i32.const -1
                      i32.store
                      local.get $l3
                      i32.const 1001380
                      i32.add
                      local.get $l4
                      i32.store
                      br $B10
                    end
                    local.get $l2
                    i32.const 1
                    i32.add
                    local.set $l2
                    br $B10
                  end
                  local.get $l2
                  i32.const 2
                  i32.add
                  local.set $l2
                  br $B10
                end
                local.get $l2
                i32.const 3
                i32.add
                local.set $l2
              end
              local.get $l2
              i32.const 3
              i32.shl
              i32.const 1001384
              i32.add
              local.get $p0
              i32.store
            end
            local.get $l1
            i32.const 16
            i32.add
            global.set $stack_pointer
            return
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $expand_hit (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 f64)
    (local $l11 i32)
    (local $l12 i32)
    (local $l13 i32)
    (local $l14 i32)
    (local $l15 i32)
    (local $l16 i32)
    (local $l17 i32)
    (local $l18 f32)
    (local $l19 f32)
    (local $l20 f32)
    (local $l21 f64)
    (local $l22 f32)
    (local $l23 f64)
    global.get $stack_pointer
    i32.const 160
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  block $B15
                                    block $B16
                                      block $B17
                                        block $B18
                                          block $B19
                                            block $B20
                                              block $B21
                                                block $B22
                                                  block $B23
                                                    block $B24
                                                      block $B25
                                                        block $B26
                                                          i32.const 0
                                                          i32.load offset=1002928
                                                          i32.const 0
                                                          i32.load offset=1003096
                                                          i32.or
                                                          i32.eqz
                                                          br_if $B26
                                                          local.get $p0
                                                          i32.const 0
                                                          call $rm.rm_call_arg
                                                          local.set $l2
                                                          local.get $p0
                                                          call $rm.rm_call_result
                                                          local.set $l3
                                                          local.get $l2
                                                          i32.eqz
                                                          br_if $B26
                                                          block $B27
                                                            local.get $l3
                                                            i32.const -65
                                                            i32.add
                                                            i32.const -64
                                                            i32.lt_u
                                                            br_if $B27
                                                            i32.const 0
                                                            i32.load offset=1002928
                                                            i32.eqz
                                                            br_if $B27
                                                            i32.const 0
                                                            i32.load offset=1003092
                                                            i32.const 17
                                                            i32.eq
                                                            br_if $B27
                                                            i32.const 0
                                                            i32.load offset=342204
                                                            i32.const 25524272
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 64
                                                            i32.add
                                                            i32.const 4
                                                            call $rm.rm_guest_read_bytes
                                                            br_if $B25
                                                            local.get $l1
                                                            i32.load offset=64
                                                            local.set $p0
                                                            local.get $l2
                                                            i32.const 28
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 64
                                                            i32.add
                                                            i32.const 4
                                                            call $rm.rm_guest_read_bytes
                                                            br_if $B24
                                                            local.get $p0
                                                            i32.eqz
                                                            br_if $B27
                                                            local.get $l1
                                                            i32.load offset=64
                                                            local.tee $l4
                                                            i32.const 63
                                                            i32.gt_u
                                                            br_if $B27
                                                            local.get $p0
                                                            i32.const 10288
                                                            i32.add
                                                            local.tee $l5
                                                            local.get $l1
                                                            i32.const 64
                                                            i32.add
                                                            i32.const 4
                                                            call $rm.rm_guest_read_bytes
                                                            br_if $B23
                                                            local.get $l4
                                                            local.get $l3
                                                            i32.add
                                                            local.get $l1
                                                            i32.load offset=64
                                                            i32.gt_u
                                                            br_if $B27
                                                            local.get $l5
                                                            local.get $l1
                                                            i32.const 64
                                                            i32.add
                                                            i32.const 4
                                                            call $rm.rm_guest_read_bytes
                                                            br_if $B22
                                                            local.get $l1
                                                            i32.load offset=64
                                                            i32.const 64
                                                            i32.gt_u
                                                            br_if $B27
                                                            local.get $l2
                                                            i32.const 16
                                                            i32.add
                                                            local.tee $l5
                                                            local.get $l1
                                                            i32.const 64
                                                            i32.add
                                                            i32.const 1
                                                            call $rm.rm_guest_read_bytes
                                                            br_if $B21
                                                            block $B28
                                                              block $B29
                                                                local.get $l1
                                                                i32.load8_u offset=64
                                                                i32.const 2
                                                                i32.ne
                                                                br_if $B29
                                                                local.get $l2
                                                                i32.const 110
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 64
                                                                i32.add
                                                                i32.const 1
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B20
                                                                local.get $l1
                                                                i32.load8_u offset=64
                                                                br_if $B29
                                                                local.get $l2
                                                                i32.const 112
                                                                i32.add
                                                                call $f65
                                                                local.tee $l5
                                                                call $f178
                                                                i32.eqz
                                                                br_if $B27
                                                                local.get $l2
                                                                local.set $l6
                                                                local.get $l5
                                                                local.get $l2
                                                                call $f196
                                                                local.tee $l5
                                                                br_if $B28
                                                                br $B27
                                                              end
                                                              local.get $l5
                                                              local.get $l1
                                                              i32.const 64
                                                              i32.add
                                                              i32.const 1
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B19
                                                              local.get $l1
                                                              i32.load8_u offset=64
                                                              br_if $B27
                                                              local.get $l2
                                                              i32.const 12
                                                              i32.add
                                                              call $f65
                                                              local.tee $l6
                                                              call $f178
                                                              i32.eqz
                                                              br_if $B27
                                                              local.get $l2
                                                              i32.const 132
                                                              i32.add
                                                              call $f65
                                                              local.get $l6
                                                              i32.const 12700
                                                              i32.add
                                                              call $f65
                                                              i32.ne
                                                              br_if $B27
                                                              local.get $l6
                                                              call $f179
                                                              local.set $l7
                                                              local.get $l2
                                                              i32.const 136
                                                              i32.add
                                                              call $f65
                                                              local.set $l8
                                                              local.get $l7
                                                              i32.const 0
                                                              i32.lt_s
                                                              br_if $B27
                                                              block $B30
                                                                i32.const 0
                                                                i32.load offset=1003004
                                                                i32.eqz
                                                                br_if $B30
                                                                local.get $l7
                                                                i32.const 4
                                                                i32.ne
                                                                br_if $B30
                                                                local.get $l8
                                                                br_if $B30
                                                                block $B31
                                                                  local.get $l2
                                                                  i32.const 52
                                                                  i32.add
                                                                  local.tee $l9
                                                                  call $f67
                                                                  local.tee $l5
                                                                  i32.const 0
                                                                  i32.load offset=1000600
                                                                  i32.eq
                                                                  br_if $B31
                                                                  i32.const 0
                                                                  local.get $l5
                                                                  i32.store offset=1000600
                                                                  i32.const 0
                                                                  i32.const 0
                                                                  f64.load offset=1000512
                                                                  f64.const 0x1.ap+3 (;=13;)
                                                                  f64.add
                                                                  f64.store offset=1000552
                                                                  br $B30
                                                                end
                                                                i32.const 0
                                                                f64.load offset=1000552
                                                                local.tee $l10
                                                                f64.const 0x0p+0 (;=0;)
                                                                f64.eq
                                                                br_if $B30
                                                                i32.const 0
                                                                f64.load offset=1000512
                                                                local.get $l10
                                                                f64.ge
                                                                i32.eqz
                                                                br_if $B30
                                                                i32.const 0
                                                                i64.const 0
                                                                i64.store offset=1000552
                                                                local.get $l1
                                                                local.get $p0
                                                                i32.store offset=152
                                                                i32.const 0
                                                                i32.const 1489184
                                                                local.get $l1
                                                                i32.const 152
                                                                i32.add
                                                                i32.const 1
                                                                call $f57
                                                                local.tee $l5
                                                                i32.store offset=1000600
                                                                local.get $l9
                                                                local.get $l5
                                                                i32.const 65535
                                                                i32.and
                                                                call $f73
                                                                local.get $l2
                                                                i32.const 50
                                                                call $f185
                                                              end
                                                              block $B32
                                                                i32.const 0
                                                                i32.load offset=1003052
                                                                i32.eqz
                                                                br_if $B32
                                                                i32.const 17
                                                                local.set $l5
                                                                block $B33
                                                                  i32.const 0
                                                                  i32.load offset=1003092
                                                                  local.tee $l9
                                                                  i32.const 1
                                                                  i32.gt_u
                                                                  local.get $l9
                                                                  i32.const -5
                                                                  i32.and
                                                                  i32.const 3
                                                                  i32.ne
                                                                  i32.and
                                                                  br_if $B33
                                                                  local.get $l8
                                                                  i32.eqz
                                                                  br_if $B28
                                                                end
                                                                block $B34
                                                                  local.get $l9
                                                                  i32.const 11
                                                                  i32.ne
                                                                  br_if $B34
                                                                  local.get $l8
                                                                  i32.const 2
                                                                  i32.lt_u
                                                                  br_if $B28
                                                                end
                                                                local.get $l9
                                                                i32.const 2
                                                                i32.ne
                                                                br_if $B32
                                                                local.get $l8
                                                                i32.const 5
                                                                i32.lt_u
                                                                br_if $B28
                                                              end
                                                              block $B35
                                                                i32.const 0
                                                                i32.load offset=1003060
                                                                i32.eqz
                                                                br_if $B35
                                                                local.get $l7
                                                                i32.const 46
                                                                i32.ne
                                                                br_if $B35
                                                                i32.const 19
                                                                local.set $l5
                                                                br $B28
                                                              end
                                                              i32.const 0
                                                              i32.load offset=1002988
                                                              i32.eqz
                                                              br_if $B27
                                                              local.get $l7
                                                              i32.const 3
                                                              i32.ne
                                                              br_if $B27
                                                              i32.const 1
                                                              local.set $l5
                                                            end
                                                            local.get $l6
                                                            i32.const 12
                                                            i32.add
                                                            local.set $l11
                                                            local.get $l6
                                                            i32.const 72
                                                            i32.add
                                                            local.set $l12
                                                            local.get $l6
                                                            i32.const 64
                                                            i32.add
                                                            local.set $l13
                                                            local.get $p0
                                                            i32.const 8240
                                                            i32.add
                                                            local.set $l14
                                                            local.get $p0
                                                            local.get $l4
                                                            i32.const 5
                                                            i32.shl
                                                            i32.add
                                                            local.set $l8
                                                            local.get $l5
                                                            i32.const -1
                                                            i32.add
                                                            local.set $l15
                                                            i32.const 0
                                                            local.set $l16
                                                            loop $L36
                                                              local.get $l14
                                                              local.get $l16
                                                              local.get $l4
                                                              i32.add
                                                              i32.const 5
                                                              i32.shl
                                                              i32.add
                                                              local.tee $l17
                                                              local.get $l1
                                                              i32.const 64
                                                              i32.add
                                                              i32.const 1
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B18
                                                              block $B37
                                                                local.get $l1
                                                                i32.load8_u offset=64
                                                                local.tee $p0
                                                                i32.const -3
                                                                i32.add
                                                                i32.const 255
                                                                i32.and
                                                                i32.const 254
                                                                i32.lt_u
                                                                br_if $B37
                                                                local.get $l17
                                                                i32.const 8
                                                                i32.add
                                                                local.tee $l7
                                                                local.get $l1
                                                                i32.const 64
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B17
                                                                local.get $l1
                                                                f32.load offset=64
                                                                local.set $l18
                                                                local.get $l17
                                                                i32.const 12
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 64
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B16
                                                                local.get $l1
                                                                f32.load offset=64
                                                                local.set $l19
                                                                local.get $l17
                                                                i32.const 16
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 64
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B15
                                                                local.get $l1
                                                                f32.load offset=64
                                                                local.set $l20
                                                                f64.const 0x1.ep+6 (;=120;)
                                                                local.set $l21
                                                                local.get $l6
                                                                local.set $l5
                                                                block $B38
                                                                  block $B39
                                                                    block $B40
                                                                      block $B41
                                                                        local.get $l15
                                                                        br_table $B38 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B39 $B41 $B39 $B40 $B39
                                                                      end
                                                                      local.get $l13
                                                                      local.get $l1
                                                                      i32.const 64
                                                                      i32.add
                                                                      i32.const 4
                                                                      call $rm.rm_guest_read_bytes
                                                                      br_if $B14
                                                                      local.get $l1
                                                                      f32.load offset=64
                                                                      local.set $l20
                                                                      local.get $l12
                                                                      local.get $l1
                                                                      i32.const 64
                                                                      i32.add
                                                                      i32.const 4
                                                                      call $rm.rm_guest_read_bytes
                                                                      br_if $B13
                                                                      local.get $p0
                                                                      i32.const 12
                                                                      i32.mul
                                                                      i32.const 252
                                                                      i32.and
                                                                      local.set $l9
                                                                      local.get $l1
                                                                      f32.load offset=64
                                                                      local.set $l22
                                                                      i32.const 8256
                                                                      local.set $p0
                                                                      loop $L42
                                                                        local.get $l8
                                                                        local.get $p0
                                                                        i32.add
                                                                        local.tee $l5
                                                                        i32.const -8
                                                                        i32.add
                                                                        local.tee $l7
                                                                        local.get $l1
                                                                        i32.const 64
                                                                        i32.add
                                                                        i32.const 4
                                                                        call $rm.rm_guest_read_bytes
                                                                        br_if $B11
                                                                        local.get $l1
                                                                        f32.load offset=64
                                                                        local.set $l19
                                                                        local.get $l5
                                                                        local.get $l1
                                                                        i32.const 64
                                                                        i32.add
                                                                        i32.const 4
                                                                        call $rm.rm_guest_read_bytes
                                                                        br_if $B10
                                                                        local.get $l1
                                                                        f32.load offset=64
                                                                        local.set $l18
                                                                        local.get $l1
                                                                        local.get $l19
                                                                        local.get $l20
                                                                        f32.sub
                                                                        f64.promote_f32
                                                                        f64.const 0x1.999999999999ap-3 (;=0.2;)
                                                                        f64.mul
                                                                        local.get $l19
                                                                        f64.promote_f32
                                                                        f64.add
                                                                        f32.demote_f64
                                                                        f32.store offset=64
                                                                        local.get $l7
                                                                        local.get $l1
                                                                        i32.const 64
                                                                        i32.add
                                                                        i32.const 4
                                                                        call $rm.rm_guest_write_bytes
                                                                        br_if $B9
                                                                        local.get $l1
                                                                        local.get $l18
                                                                        local.get $l22
                                                                        f32.sub
                                                                        f64.promote_f32
                                                                        f64.const 0x1.999999999999ap-3 (;=0.2;)
                                                                        f64.mul
                                                                        local.get $l18
                                                                        f64.promote_f32
                                                                        f64.add
                                                                        f32.demote_f64
                                                                        f32.store offset=64
                                                                        local.get $l5
                                                                        local.get $l1
                                                                        i32.const 64
                                                                        i32.add
                                                                        i32.const 4
                                                                        call $rm.rm_guest_write_bytes
                                                                        br_if $B8
                                                                        local.get $p0
                                                                        i32.const -8236
                                                                        i32.add
                                                                        local.set $l5
                                                                        local.get $p0
                                                                        i32.const 12
                                                                        i32.add
                                                                        local.set $p0
                                                                        local.get $l5
                                                                        local.get $l9
                                                                        i32.lt_u
                                                                        br_if $L42
                                                                      end
                                                                      local.get $l17
                                                                      i32.const 4
                                                                      i32.add
                                                                      local.tee $p0
                                                                      local.get $l1
                                                                      i32.const 64
                                                                      i32.add
                                                                      i32.const 4
                                                                      call $rm.rm_guest_read_bytes
                                                                      br_if $B12
                                                                      local.get $l1
                                                                      local.get $l1
                                                                      f32.load offset=64
                                                                      f64.promote_f32
                                                                      f64.const 0x1.3333333333333p+0 (;=1.2;)
                                                                      f64.mul
                                                                      f32.demote_f64
                                                                      f32.store offset=64
                                                                      local.get $p0
                                                                      local.get $l1
                                                                      i32.const 64
                                                                      i32.add
                                                                      i32.const 4
                                                                      call $rm.rm_guest_write_bytes
                                                                      i32.eqz
                                                                      br_if $B37
                                                                      i32.const 2
                                                                      i32.const 272147
                                                                      i32.const 49
                                                                      call $rm.rm_log
                                                                      unreachable
                                                                    end
                                                                    local.get $l1
                                                                    i32.const 2
                                                                    i32.store8 offset=159
                                                                    local.get $l17
                                                                    local.get $l1
                                                                    i32.const 159
                                                                    i32.add
                                                                    i32.const 1
                                                                    call $rm.rm_guest_write_bytes
                                                                    br_if $B7
                                                                    local.get $l1
                                                                    local.get $l20
                                                                    f32.store offset=72
                                                                    local.get $l1
                                                                    local.get $l18
                                                                    f32.store offset=64
                                                                    local.get $l1
                                                                    local.get $l19
                                                                    f32.const 0x1.4p+7 (;=160;)
                                                                    f32.add
                                                                    f32.store offset=68
                                                                    local.get $l17
                                                                    i32.const 20
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 64
                                                                    i32.add
                                                                    i32.const 12
                                                                    call $rm.rm_guest_write_bytes
                                                                    i32.eqz
                                                                    br_if $B37
                                                                    i32.const 2
                                                                    i32.const 272147
                                                                    i32.const 49
                                                                    call $rm.rm_log
                                                                    unreachable
                                                                  end
                                                                  local.get $l11
                                                                  local.get $l1
                                                                  i32.const 64
                                                                  i32.add
                                                                  i32.const 4
                                                                  call $rm.rm_guest_read_bytes
                                                                  br_if $B6
                                                                  local.get $l1
                                                                  i32.load offset=64
                                                                  local.set $l5
                                                                  f64.const 0x1.68p+5 (;=45;)
                                                                  local.set $l21
                                                                end
                                                                local.get $l5
                                                                i32.const 4076
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 64
                                                                i32.add
                                                                i32.const 2
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B5
                                                                local.get $l1
                                                                i32.load16_s offset=64
                                                                local.set $p0
                                                                local.get $l1
                                                                i32.const 2
                                                                i32.store8 offset=159
                                                                local.get $l17
                                                                local.get $l1
                                                                i32.const 159
                                                                i32.add
                                                                i32.const 1
                                                                call $rm.rm_guest_write_bytes
                                                                br_if $B4
                                                                local.get $l1
                                                                local.get $l19
                                                                f32.store offset=80
                                                                local.get $l1
                                                                local.get $l19
                                                                f32.store offset=68
                                                                local.get $l1
                                                                local.get $l21
                                                                local.get $p0
                                                                i32.const 32767
                                                                i32.and
                                                                local.tee $l5
                                                                i32.const 32768
                                                                local.get $l5
                                                                i32.sub
                                                                local.tee $l9
                                                                local.get $l5
                                                                local.get $l9
                                                                i32.lt_u
                                                                select
                                                                f64.convert_i32_u
                                                                f64.const 0x1.921fb54442d18p-14 (;=9.58738e-05;)
                                                                f64.mul
                                                                local.tee $l10
                                                                local.get $l10
                                                                local.get $l10
                                                                f64.mul
                                                                local.tee $l10
                                                                f64.const -0x1.8p+2 (;=-6;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.4p+4 (;=-20;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.5p+5 (;=-42;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.2p+6 (;=-72;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.b8p+6 (;=-110;)
                                                                f64.div
                                                                f64.const 0x1p+0 (;=1;)
                                                                local.get $l10
                                                                f64.const 0x1.38p+7 (;=156;)
                                                                f64.div
                                                                f64.sub
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                local.tee $l10
                                                                local.get $l10
                                                                f64.neg
                                                                local.get $p0
                                                                i32.const 0
                                                                i32.lt_s
                                                                select
                                                                f64.mul
                                                                local.tee $l10
                                                                local.get $l20
                                                                f64.promote_f32
                                                                local.tee $l23
                                                                f64.add
                                                                f32.demote_f64
                                                                f32.store offset=84
                                                                local.get $l1
                                                                local.get $l23
                                                                local.get $l10
                                                                f64.sub
                                                                f32.demote_f64
                                                                f32.store offset=72
                                                                local.get $l1
                                                                local.get $l21
                                                                local.get $p0
                                                                i32.const 16384
                                                                i32.add
                                                                local.tee $l5
                                                                i32.const 32767
                                                                i32.and
                                                                local.tee $p0
                                                                i32.const 32768
                                                                local.get $p0
                                                                i32.sub
                                                                local.tee $l9
                                                                local.get $p0
                                                                local.get $l9
                                                                i32.lt_u
                                                                select
                                                                f64.convert_i32_u
                                                                f64.const 0x1.921fb54442d18p-14 (;=9.58738e-05;)
                                                                f64.mul
                                                                local.tee $l10
                                                                local.get $l10
                                                                local.get $l10
                                                                f64.mul
                                                                local.tee $l10
                                                                f64.const -0x1.8p+2 (;=-6;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.4p+4 (;=-20;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.5p+5 (;=-42;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.2p+6 (;=-72;)
                                                                f64.div
                                                                local.get $l10
                                                                f64.const -0x1.b8p+6 (;=-110;)
                                                                f64.div
                                                                f64.const 0x1p+0 (;=1;)
                                                                local.get $l10
                                                                f64.const 0x1.38p+7 (;=156;)
                                                                f64.div
                                                                f64.sub
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                f64.const 0x1p+0 (;=1;)
                                                                f64.add
                                                                f64.mul
                                                                local.tee $l10
                                                                f64.neg
                                                                local.get $l10
                                                                local.get $l5
                                                                i32.extend16_s
                                                                i32.const 0
                                                                i32.lt_s
                                                                select
                                                                f64.mul
                                                                local.tee $l10
                                                                local.get $l18
                                                                f64.promote_f32
                                                                local.tee $l21
                                                                f64.add
                                                                f32.demote_f64
                                                                f32.store offset=76
                                                                local.get $l1
                                                                local.get $l21
                                                                local.get $l10
                                                                f64.sub
                                                                f32.demote_f64
                                                                f32.store offset=64
                                                                local.get $l7
                                                                local.get $l1
                                                                i32.const 64
                                                                i32.add
                                                                i32.const 24
                                                                call $rm.rm_guest_write_bytes
                                                                br_if $B3
                                                              end
                                                              local.get $l8
                                                              i32.const 32
                                                              i32.add
                                                              local.set $l8
                                                              local.get $l16
                                                              i32.const 1
                                                              i32.add
                                                              local.tee $l16
                                                              local.get $l3
                                                              i32.ne
                                                              br_if $L36
                                                            end
                                                          end
                                                          i32.const 0
                                                          i32.load offset=1003096
                                                          i32.eqz
                                                          br_if $B26
                                                          local.get $l2
                                                          i32.const 16
                                                          i32.add
                                                          local.get $l1
                                                          i32.const 64
                                                          i32.add
                                                          i32.const 1
                                                          call $rm.rm_guest_read_bytes
                                                          br_if $B2
                                                          local.get $l1
                                                          i32.load8_u offset=64
                                                          br_if $B26
                                                          local.get $l2
                                                          i32.const 136
                                                          i32.add
                                                          local.get $l1
                                                          i32.const 64
                                                          i32.add
                                                          i32.const 4
                                                          call $rm.rm_guest_read_bytes
                                                          br_if $B1
                                                          block $B43
                                                            block $B44
                                                              local.get $l1
                                                              i32.load offset=64
                                                              local.tee $p0
                                                              i32.eqz
                                                              local.get $l3
                                                              i32.const 1
                                                              i32.eq
                                                              i32.and
                                                              local.tee $l5
                                                              i32.eqz
                                                              br_if $B44
                                                              i32.const 1003104
                                                              local.set $l3
                                                              br $B43
                                                            end
                                                            local.get $p0
                                                            i32.const -10
                                                            i32.add
                                                            i32.const 2
                                                            i32.gt_u
                                                            br_if $B26
                                                            local.get $l3
                                                            i32.const 4
                                                            i32.ne
                                                            br_if $B26
                                                            i32.const 1003176
                                                            local.set $l3
                                                          end
                                                          local.get $l3
                                                          i32.load offset=4
                                                          br_if $B26
                                                          call $f197
                                                          local.tee $l7
                                                          i32.eqz
                                                          br_if $B26
                                                          local.get $l2
                                                          i32.const 12
                                                          i32.add
                                                          call $f65
                                                          local.get $l7
                                                          i32.ne
                                                          br_if $B26
                                                          local.get $l7
                                                          i32.const 9478
                                                          i32.add
                                                          call $f67
                                                          i32.const 16
                                                          i32.ne
                                                          br_if $B26
                                                          local.get $l7
                                                          i32.const 9482
                                                          i32.add
                                                          call $f67
                                                          local.set $l8
                                                          block $B45
                                                            block $B46
                                                              local.get $l5
                                                              i32.eqz
                                                              br_if $B46
                                                              local.get $l8
                                                              i32.const 15
                                                              i32.ne
                                                              br_if $B26
                                                              local.get $l7
                                                              i32.const 1204
                                                              i32.add
                                                              call $f67
                                                              i32.const 1385
                                                              i32.eq
                                                              br_if $B45
                                                              br $B26
                                                            end
                                                            local.get $p0
                                                            i32.const 33
                                                            i32.add
                                                            local.get $l8
                                                            i32.ne
                                                            br_if $B26
                                                            local.get $l7
                                                            i32.const 12716
                                                            i32.add
                                                            call $f65
                                                            i32.const 1
                                                            i32.ne
                                                            br_if $B26
                                                            local.get $l1
                                                            i32.const 300
                                                            i32.store offset=148
                                                            local.get $l1
                                                            i64.const 858993459375
                                                            i64.store offset=140 align=4
                                                            local.get $l3
                                                            local.get $l1
                                                            i32.const 140
                                                            i32.add
                                                            local.get $p0
                                                            i32.const 2
                                                            i32.shl
                                                            i32.add
                                                            i32.const -40
                                                            i32.add
                                                            i32.load
                                                            f64.convert_i32_s
                                                            f64.const 0x1.6a09e667f3bcdp+0 (;=1.41421;)
                                                            f64.mul
                                                            f64.const 0x1.f4p+6 (;=125;)
                                                            f64.add
                                                            f64.const 0x1.2666666666666p+0 (;=1.15;)
                                                            f64.mul
                                                            f64.store offset=56
                                                          end
                                                          local.get $l2
                                                          i32.const 132
                                                          i32.add
                                                          call $f65
                                                          local.tee $l8
                                                          i32.eqz
                                                          br_if $B26
                                                          local.get $l8
                                                          local.get $l7
                                                          i32.const 12700
                                                          i32.add
                                                          call $f65
                                                          i32.ne
                                                          br_if $B26
                                                          local.get $l1
                                                          i32.const 1
                                                          i32.store offset=136
                                                          local.get $l1
                                                          local.get $l7
                                                          i32.store offset=132
                                                          i32.const 2787976
                                                          local.get $l1
                                                          i32.const 132
                                                          i32.add
                                                          i32.const 2
                                                          call $f57
                                                          local.tee $l9
                                                          i32.eqz
                                                          br_if $B26
                                                          block $B47
                                                            local.get $l3
                                                            i32.load
                                                            local.tee $l2
                                                            br_if $B47
                                                            local.get $l3
                                                            i32.const 256
                                                            i32.const 448
                                                            local.get $l5
                                                            select
                                                            call $rm.rm_guest_alloc
                                                            local.tee $l2
                                                            i32.store
                                                            local.get $l2
                                                            i32.eqz
                                                            br_if $B0
                                                          end
                                                          local.get $l9
                                                          local.get $l1
                                                          i32.const 64
                                                          i32.add
                                                          i32.const 56
                                                          call $f83
                                                          local.get $l2
                                                          i32.const 192
                                                          i32.add
                                                          local.tee $l9
                                                          local.get $l1
                                                          i32.const 64
                                                          i32.add
                                                          i32.const 56
                                                          call $f123
                                                          local.get $l9
                                                          i32.const 2228224
                                                          call $f74
                                                          local.get $l2
                                                          i32.const 196
                                                          i32.add
                                                          i32.const 16
                                                          call $f73
                                                          local.get $l2
                                                          i32.const 224
                                                          i32.add
                                                          i32.const 0
                                                          call $f129
                                                          local.get $l2
                                                          i32.const 229
                                                          i32.add
                                                          i32.const 0
                                                          call $f129
                                                          local.get $l1
                                                          local.get $l2
                                                          i32.store offset=60
                                                          i32.const 1476520
                                                          local.get $l1
                                                          i32.const 60
                                                          i32.add
                                                          i32.const 1
                                                          call $f57
                                                          drop
                                                          local.get $l1
                                                          i64.const 4294967311
                                                          i64.store offset=52 align=4
                                                          local.get $l1
                                                          local.get $p0
                                                          i32.store offset=48
                                                          local.get $l1
                                                          local.get $l8
                                                          i32.store offset=44
                                                          local.get $l1
                                                          local.get $l9
                                                          i32.store offset=40
                                                          local.get $l1
                                                          local.get $l7
                                                          i32.store offset=36
                                                          local.get $l1
                                                          i32.const 0
                                                          i32.store offset=32
                                                          local.get $l1
                                                          local.get $l2
                                                          i32.store offset=28
                                                          i32.const 1476960
                                                          local.get $l1
                                                          i32.const 28
                                                          i32.add
                                                          i32.const 8
                                                          call $f57
                                                          drop
                                                          local.get $l3
                                                          local.get $l7
                                                          i32.store offset=4
                                                          local.get $l7
                                                          i32.const 4180
                                                          i32.add
                                                          call $f66
                                                          local.set $p0
                                                          local.get $l3
                                                          i64.const 0
                                                          i64.store offset=64
                                                          local.get $l3
                                                          local.get $p0
                                                          i32.store offset=8
                                                          local.get $l2
                                                          i32.const 48
                                                          i32.add
                                                          i32.const 167775272
                                                          call $f74
                                                          local.get $l1
                                                          local.get $l9
                                                          i32.store offset=20
                                                          local.get $l1
                                                          local.get $l2
                                                          i32.store offset=16
                                                          local.get $l1
                                                          local.get $l7
                                                          i32.store offset=12
                                                          local.get $l1
                                                          i32.const 23
                                                          i32.const 7
                                                          local.get $l7
                                                          i32.const 10057
                                                          i32.add
                                                          call $f66
                                                          i32.const 8
                                                          i32.and
                                                          select
                                                          i32.store offset=24
                                                          i32.const 2848460
                                                          local.get $l1
                                                          i32.const 12
                                                          i32.add
                                                          i32.const 4
                                                          call $f57
                                                          drop
                                                          local.get $l2
                                                          i32.const 80
                                                          i32.add
                                                          local.set $p0
                                                          local.get $p0
                                                          local.get $p0
                                                          call $f67
                                                          i32.const 1
                                                          i32.shr_u
                                                          call $f73
                                                          local.get $l2
                                                          i32.const 86
                                                          i32.add
                                                          local.set $p0
                                                          local.get $p0
                                                          local.get $p0
                                                          call $f66
                                                          i32.const 1
                                                          i32.shr_u
                                                          call $f129
                                                          local.get $l2
                                                          i32.const 89
                                                          i32.add
                                                          local.set $p0
                                                          local.get $p0
                                                          local.get $p0
                                                          call $f66
                                                          i32.const 1
                                                          i32.shr_u
                                                          call $f129
                                                          local.get $l3
                                                          local.get $l7
                                                          i32.const 64
                                                          i32.add
                                                          call $f61
                                                          f64.promote_f32
                                                          f64.store offset=16
                                                          local.get $l3
                                                          local.get $l7
                                                          i32.const 68
                                                          i32.add
                                                          call $f61
                                                          f32.const 0x1.9p+6 (;=100;)
                                                          f32.add
                                                          f64.promote_f32
                                                          f64.store offset=24
                                                          local.get $l3
                                                          local.get $l7
                                                          i32.const 72
                                                          i32.add
                                                          call $f61
                                                          f64.promote_f32
                                                          f64.store offset=32
                                                          local.get $l5
                                                          i32.eqz
                                                          br_if $B26
                                                          i32.const 0
                                                          local.get $l7
                                                          i32.const 4076
                                                          i32.add
                                                          call $f67
                                                          local.tee $p0
                                                          call $f198
                                                          f64.store offset=1003144
                                                          i32.const 0
                                                          local.get $p0
                                                          i32.const 16384
                                                          i32.add
                                                          i32.const 65535
                                                          i32.and
                                                          call $f198
                                                          f64.store offset=1003152
                                                          local.get $l7
                                                          local.get $p0
                                                          call $f199
                                                        end
                                                        local.get $l1
                                                        i32.const 160
                                                        i32.add
                                                        global.set $stack_pointer
                                                        return
                                                      end
                                                      i32.const 2
                                                      i32.const 272099
                                                      i32.const 47
                                                      call $rm.rm_log
                                                      unreachable
                                                    end
                                                    i32.const 2
                                                    i32.const 272099
                                                    i32.const 47
                                                    call $rm.rm_log
                                                    unreachable
                                                  end
                                                  i32.const 2
                                                  i32.const 272099
                                                  i32.const 47
                                                  call $rm.rm_log
                                                  unreachable
                                                end
                                                i32.const 2
                                                i32.const 272099
                                                i32.const 47
                                                call $rm.rm_log
                                                unreachable
                                              end
                                              i32.const 2
                                              i32.const 272099
                                              i32.const 47
                                              call $rm.rm_log
                                              unreachable
                                            end
                                            i32.const 2
                                            i32.const 272099
                                            i32.const 47
                                            call $rm.rm_log
                                            unreachable
                                          end
                                          i32.const 2
                                          i32.const 272099
                                          i32.const 47
                                          call $rm.rm_log
                                          unreachable
                                        end
                                        i32.const 2
                                        i32.const 272099
                                        i32.const 47
                                        call $rm.rm_log
                                        unreachable
                                      end
                                      i32.const 2
                                      i32.const 272099
                                      i32.const 47
                                      call $rm.rm_log
                                      unreachable
                                    end
                                    i32.const 2
                                    i32.const 272099
                                    i32.const 47
                                    call $rm.rm_log
                                    unreachable
                                  end
                                  i32.const 2
                                  i32.const 272099
                                  i32.const 47
                                  call $rm.rm_log
                                  unreachable
                                end
                                i32.const 2
                                i32.const 272099
                                i32.const 47
                                call $rm.rm_log
                                unreachable
                              end
                              i32.const 2
                              i32.const 272099
                              i32.const 47
                              call $rm.rm_log
                              unreachable
                            end
                            i32.const 2
                            i32.const 272099
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272099
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272099
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272147
                      i32.const 49
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272147
                    i32.const 49
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272147
                  i32.const 49
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272147
            i32.const 49
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272147
          i32.const 49
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 267750
    i32.const 21
    call $rm.rm_log
    unreachable)

  (func $f196 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 f64)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  local.get $p1
                  i32.const 12
                  i32.add
                  local.get $l2
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B6
                  i32.const 0
                  local.set $l3
                  block $B7
                    local.get $l2
                    i32.load offset=12
                    local.tee $l4
                    i32.eqz
                    br_if $B7
                    local.get $l4
                    i32.const 4972
                    i32.add
                    local.get $l2
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B5
                    local.get $l2
                    i32.load offset=12
                    local.tee $l5
                    i32.eqz
                    br_if $B7
                    local.get $l5
                    i32.const 12
                    i32.add
                    local.get $l2
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l2
                    i32.load offset=12
                    local.get $p0
                    i32.ne
                    br_if $B7
                    local.get $l5
                    i32.const 4
                    i32.add
                    local.get $l2
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l2
                    i32.load offset=12
                    local.set $l6
                    local.get $l5
                    i32.const 8
                    i32.add
                    local.get $l2
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B2
                    local.get $l2
                    i32.load offset=12
                    local.set $l7
                    i32.const 0
                    local.set $p0
                    block $B8
                      i32.const 0
                      i32.load offset=1003036
                      i32.eqz
                      br_if $B8
                      local.get $l6
                      i32.const 52
                      i32.ne
                      br_if $B8
                      local.get $l7
                      i32.const -10
                      i32.add
                      i32.const 4
                      i32.gt_u
                      br_if $B8
                      i32.const -512
                      local.set $l3
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  block $B15
                                    loop $L16
                                      local.get $l3
                                      i32.const 1001892
                                      i32.add
                                      i32.load
                                      local.get $l4
                                      i32.eq
                                      br_if $B15
                                      local.get $l3
                                      i32.const 1001900
                                      i32.add
                                      i32.load
                                      local.get $l4
                                      i32.eq
                                      br_if $B11
                                      local.get $l3
                                      i32.const 1001908
                                      i32.add
                                      i32.load
                                      local.get $l4
                                      i32.eq
                                      br_if $B12
                                      local.get $l3
                                      i32.const 1001916
                                      i32.add
                                      i32.load
                                      local.get $l4
                                      i32.eq
                                      br_if $B13
                                      local.get $l3
                                      i32.const 32
                                      i32.add
                                      local.tee $l3
                                      i32.eqz
                                      br_if $B14
                                      br $L16
                                    end
                                  end
                                  local.get $l3
                                  i32.const 1001892
                                  i32.add
                                  local.set $l4
                                  br $B10
                                end
                                i32.const 0
                                i32.const 0
                                i32.load offset=1002916
                                local.tee $l8
                                i32.const 1
                                i32.add
                                i32.const 64
                                i32.rem_s
                                i32.store offset=1002916
                                i32.const -1
                                local.set $l3
                                local.get $l8
                                i32.const 3
                                i32.shl
                                local.tee $l8
                                i32.const 1001384
                                i32.add
                                i32.const -1
                                i32.store
                                local.get $l8
                                i32.const 1001380
                                i32.add
                                local.get $l4
                                i32.store
                                br $B9
                              end
                              local.get $l3
                              i32.const 1001916
                              i32.add
                              local.set $l4
                              br $B10
                            end
                            local.get $l3
                            i32.const 1001908
                            i32.add
                            local.set $l4
                            br $B10
                          end
                          local.get $l3
                          i32.const 1001900
                          i32.add
                          local.set $l4
                        end
                        local.get $l4
                        i32.load offset=4
                        local.set $l3
                      end
                      local.get $l3
                      local.get $l5
                      i32.ne
                      br_if $B8
                      i32.const 13
                      local.set $l3
                      br $B7
                    end
                    i32.const 1001916
                    local.set $l4
                    block $B17
                      block $B18
                        block $B19
                          block $B20
                            loop $L21
                              local.get $l4
                              i32.const -24
                              i32.add
                              i32.load
                              local.get $p1
                              i32.eq
                              br_if $B17
                              local.get $l4
                              i32.const -16
                              i32.add
                              i32.load
                              local.get $p1
                              i32.eq
                              br_if $B20
                              local.get $l4
                              i32.const -8
                              i32.add
                              i32.load
                              local.get $p1
                              i32.eq
                              br_if $B19
                              local.get $l4
                              i32.load
                              local.get $p1
                              i32.eq
                              br_if $B18
                              local.get $l4
                              i32.const 32
                              i32.add
                              local.set $l4
                              local.get $p0
                              i32.const 4
                              i32.add
                              local.tee $p0
                              i32.const 128
                              i32.ne
                              br_if $L21
                            end
                            i32.const 0
                            i32.const 0
                            i32.load offset=1002920
                            local.tee $p0
                            i32.const 1
                            i32.add
                            i32.const 128
                            i32.rem_s
                            i32.store offset=1002920
                            local.get $p0
                            i32.const 3
                            i32.shl
                            local.tee $l4
                            i32.const 1001892
                            i32.add
                            local.get $p1
                            i32.store
                            local.get $l4
                            i32.const 1001896
                            i32.add
                            i32.const -1
                            i32.store
                            br $B17
                          end
                          local.get $p0
                          i32.const 1
                          i32.add
                          local.set $p0
                          br $B17
                        end
                        local.get $p0
                        i32.const 2
                        i32.add
                        local.set $p0
                        br $B17
                      end
                      local.get $p0
                      i32.const 3
                      i32.add
                      local.set $p0
                    end
                    local.get $p1
                    i32.const 52
                    i32.add
                    local.get $l2
                    i32.const 12
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    block $B22
                      local.get $p0
                      i32.const 3
                      i32.shl
                      local.tee $l4
                      i32.const 1001896
                      i32.add
                      i32.load
                      local.get $l2
                      i32.load16_u offset=12
                      local.tee $l3
                      i32.ne
                      br_if $B22
                      i32.const 0
                      local.set $l3
                      br $B7
                    end
                    local.get $l4
                    i32.const 1001892
                    i32.add
                    local.get $l3
                    i32.store offset=4
                    i32.const 0
                    local.set $l3
                    block $B23
                      i32.const 0
                      i32.load offset=1003076
                      i32.eqz
                      br_if $B23
                      local.get $l6
                      i32.const 46
                      i32.ne
                      br_if $B23
                      local.get $l7
                      i32.const 1
                      i32.gt_u
                      br_if $B23
                      local.get $p1
                      i32.const 86
                      i32.add
                      local.tee $l4
                      local.get $l2
                      i32.const 12
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_read_bytes
                      br_if $B0
                      i32.const 0
                      local.set $l3
                      local.get $l2
                      i32.load8_s offset=12
                      local.tee $p1
                      i32.const 0
                      i32.lt_s
                      br_if $B7
                      local.get $l2
                      local.get $p1
                      i32.const 97
                      local.get $p1
                      i32.const 97
                      i32.lt_u
                      select
                      i32.const 30
                      i32.add
                      i32.store8 offset=12
                      local.get $l4
                      local.get $l2
                      i32.const 12
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_write_bytes
                      i32.eqz
                      br_if $B7
                      i32.const 2
                      i32.const 272147
                      i32.const 49
                      call $rm.rm_log
                      unreachable
                    end
                    local.get $l6
                    i32.const 42
                    i32.ne
                    br_if $B7
                    i32.const 0
                    local.set $l3
                    i32.const 0
                    i32.load offset=1003028
                    local.tee $p0
                    i32.const 0
                    i32.load offset=1003024
                    local.tee $l4
                    i32.or
                    i32.eqz
                    br_if $B7
                    block $B24
                      local.get $p0
                      i32.eqz
                      br_if $B24
                      i32.const 0
                      f64.load offset=1000512
                      i32.const 0
                      f64.load offset=1000536
                      f64.sub
                      local.tee $l9
                      f64.const 0x1.5p+5 (;=42;)
                      f64.ge
                      i32.eqz
                      br_if $B24
                      local.get $l9
                      f64.const 0x1.38p+6 (;=78;)
                      f64.le
                      i32.eqz
                      br_if $B24
                      local.get $p1
                      i32.const 130
                      call $f185
                      i32.const 0
                      i32.load offset=1003024
                      local.set $l4
                    end
                    block $B25
                      local.get $l4
                      i32.eqz
                      br_if $B25
                      block $B26
                        i32.const 0
                        i32.load offset=1000568
                        local.tee $l4
                        i32.const 100
                        i32.ne
                        br_if $B26
                        i32.const 0
                        i32.const 0
                        i32.store offset=1000568
                        local.get $p1
                        i32.const 150
                        call $f185
                        br $B25
                      end
                      i32.const 0
                      local.get $l4
                      i32.const 25
                      i32.add
                      i32.store offset=1000568
                    end
                    i32.const 0
                    local.set $l3
                    i32.const 0
                    i32.const 0
                    f64.load offset=1000512
                    f64.store offset=1000536
                  end
                  local.get $l2
                  i32.const 16
                  i32.add
                  global.set $stack_pointer
                  local.get $l3
                  return
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f197 (type $t8) (result i32)
    (local $l0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    local.get $l0
    i32.const 4
    i32.add
    call $f42
    block $B0
      block $B1
        local.get $l0
        i32.load offset=8
        local.tee $l1
        br_if $B1
        i32.const 0
        local.set $l2
        br $B0
      end
      i32.const 0
      local.set $l2
      local.get $l1
      call $f43
      i32.const 0
      i32.load offset=1003096
      i32.ne
      br_if $B0
      local.get $l0
      i32.load offset=4
      local.set $l2
      local.get $l2
      i32.const 0
      local.get $l2
      i32.const 24421204
      call $f55
      select
      local.set $l2
    end
    local.get $l0
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $l2)

  (func $f198 (type $t24) (param $p0 i32) (result f64)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 f64)
    local.get $p0
    i32.const 32767
    i32.and
    local.tee $l1
    i32.const 32768
    local.get $l1
    i32.sub
    local.tee $l2
    local.get $l1
    local.get $l2
    i32.lt_u
    select
    f64.convert_i32_u
    f64.const 0x1.921fb54442d18p-14 (;=9.58738e-05;)
    f64.mul
    local.tee $l3
    local.get $l3
    local.get $l3
    f64.mul
    local.tee $l3
    f64.const -0x1.8p+2 (;=-6;)
    f64.div
    local.get $l3
    f64.const -0x1.4p+4 (;=-20;)
    f64.div
    local.get $l3
    f64.const -0x1.5p+5 (;=-42;)
    f64.div
    local.get $l3
    f64.const -0x1.2p+6 (;=-72;)
    f64.div
    local.get $l3
    f64.const -0x1.b8p+6 (;=-110;)
    f64.div
    local.get $l3
    f64.const -0x1.38p+7 (;=-156;)
    f64.div
    f64.const 0x1p+0 (;=1;)
    f64.add
    f64.mul
    f64.const 0x1p+0 (;=1;)
    f64.add
    f64.mul
    f64.const 0x1p+0 (;=1;)
    f64.add
    f64.mul
    f64.const 0x1p+0 (;=1;)
    f64.add
    f64.mul
    f64.const 0x1p+0 (;=1;)
    f64.add
    f64.mul
    f64.const 0x1p+0 (;=1;)
    f64.add
    f64.mul
    local.tee $l3
    f64.neg
    local.get $l3
    local.get $p0
    i32.extend16_s
    i32.const 0
    i32.lt_s
    select)

  (func $f199 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 96
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  block $B15
                                    block $B16
                                      i32.const 0
                                      i32.load offset=342204
                                      i32.const 25731284
                                      i32.add
                                      local.get $l2
                                      i32.const 80
                                      i32.add
                                      i32.const 4
                                      call $rm.rm_guest_read_bytes
                                      br_if $B16
                                      local.get $l2
                                      i32.load offset=80
                                      local.set $l3
                                      local.get $p0
                                      i32.const 13068
                                      i32.add
                                      local.get $l2
                                      i32.const 80
                                      i32.add
                                      i32.const 4
                                      call $rm.rm_guest_read_bytes
                                      br_if $B15
                                      block $B17
                                        local.get $l3
                                        i32.eqz
                                        br_if $B17
                                        local.get $l2
                                        i32.load offset=80
                                        local.tee $p0
                                        i32.eqz
                                        br_if $B17
                                        i32.const 0
                                        i32.load offset=342204
                                        i32.const 34762568
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B14
                                        local.get $l2
                                        i32.load offset=80
                                        i32.eqz
                                        br_if $B17
                                        local.get $p0
                                        i32.const 4
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B13
                                        local.get $l2
                                        i32.load offset=80
                                        local.set $l4
                                        local.get $l3
                                        i32.const 92
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B12
                                        local.get $l4
                                        local.get $l2
                                        i32.load offset=80
                                        i32.ge_u
                                        br_if $B17
                                        local.get $l2
                                        i64.const 68719477152
                                        i64.store offset=68 align=4
                                        i32.const 0
                                        i32.load offset=342204
                                        i32.const 3311812
                                        i32.add
                                        local.get $l2
                                        i32.const 68
                                        i32.add
                                        i32.const 2
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        local.get $l2
                                        i32.const 76
                                        i32.add
                                        local.get $l2
                                        i32.const 92
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        call $rm.rm_guest_call_fp
                                        i32.const 1
                                        i32.ne
                                        br_if $B11
                                        local.get $l2
                                        i32.load offset=76
                                        local.tee $p0
                                        i32.eqz
                                        br_if $B17
                                        local.get $l2
                                        local.get $p0
                                        i32.store offset=64
                                        i32.const 0
                                        i32.load offset=342204
                                        i32.const 3311872
                                        i32.add
                                        local.get $l2
                                        i32.const 64
                                        i32.add
                                        i32.const 1
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        local.get $l2
                                        i32.const 76
                                        i32.add
                                        local.get $l2
                                        i32.const 92
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        call $rm.rm_guest_call_fp
                                        i32.const 1
                                        i32.ne
                                        br_if $B10
                                        local.get $l2
                                        i32.const 1073741850
                                        i32.store offset=80
                                        local.get $p0
                                        i32.const 132
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_write_bytes
                                        br_if $B9
                                        local.get $l2
                                        i32.const 1
                                        i32.store offset=80
                                        local.get $p0
                                        i32.const 140
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_write_bytes
                                        br_if $B8
                                        local.get $l2
                                        i32.const 1027
                                        i32.store16 offset=80
                                        local.get $p0
                                        i32.const 198
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 2
                                        call $rm.rm_guest_write_bytes
                                        br_if $B7
                                        local.get $l2
                                        i32.const 0
                                        i32.store offset=60
                                        local.get $l2
                                        i32.const 0
                                        i32.store offset=52
                                        local.get $l2
                                        local.get $p1
                                        f32.convert_i32_u
                                        f32.const 0x1.68p-8 (;=0.00549316;)
                                        f32.mul
                                        f32.store offset=56
                                        local.get $p0
                                        i32.const 160
                                        i32.add
                                        local.get $l2
                                        i32.const 52
                                        i32.add
                                        i32.const 12
                                        call $rm.rm_guest_write_bytes
                                        br_if $B6
                                        local.get $l2
                                        i32.const 1058642330
                                        i32.store offset=48
                                        local.get $l2
                                        i64.const 4546834186569882010
                                        i64.store offset=40 align=4
                                        local.get $p0
                                        i32.const 176
                                        i32.add
                                        local.get $l2
                                        i32.const 40
                                        i32.add
                                        i32.const 12
                                        call $rm.rm_guest_write_bytes
                                        br_if $B5
                                        local.get $l2
                                        i32.const 0
                                        f64.load offset=1003128
                                        f32.demote_f64
                                        f32.store offset=32
                                        local.get $l2
                                        i32.const 0
                                        f64.load offset=1003144
                                        f64.const 0x1.9p+6 (;=100;)
                                        f64.mul
                                        i32.const 0
                                        f64.load offset=1003120
                                        f64.add
                                        f32.demote_f64
                                        f32.store offset=28
                                        local.get $l2
                                        i32.const 0
                                        f64.load offset=1003152
                                        f64.const 0x1.9p+6 (;=100;)
                                        f64.mul
                                        i32.const 0
                                        f64.load offset=1003136
                                        f64.add
                                        f32.demote_f64
                                        f32.store offset=36
                                        local.get $p0
                                        i32.const 304
                                        i32.add
                                        local.get $l2
                                        i32.const 28
                                        i32.add
                                        i32.const 12
                                        call $rm.rm_guest_write_bytes
                                        br_if $B4
                                        local.get $l2
                                        i32.const 0
                                        i32.store offset=24
                                        local.get $l2
                                        i64.const 3607772528641
                                        i64.store offset=16 align=4
                                        local.get $l2
                                        local.get $l4
                                        i32.store offset=12
                                        local.get $l2
                                        local.get $p0
                                        i32.store offset=8
                                        local.get $l2
                                        local.get $l3
                                        i32.store offset=4
                                        i32.const 0
                                        i32.load offset=342204
                                        i32.const 3303376
                                        i32.add
                                        local.get $l2
                                        i32.const 4
                                        i32.add
                                        i32.const 6
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        local.get $l2
                                        i32.const 76
                                        i32.add
                                        local.get $l2
                                        i32.const 92
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        call $rm.rm_guest_call_fp
                                        i32.const 1
                                        i32.ne
                                        br_if $B3
                                        local.get $l2
                                        i32.load offset=76
                                        br_if $B17
                                        local.get $p0
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B2
                                        local.get $l2
                                        i32.load offset=80
                                        i32.const 4
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B1
                                        local.get $l2
                                        local.get $p0
                                        i32.store
                                        local.get $l2
                                        i32.load offset=80
                                        local.get $l2
                                        i32.const 1
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        local.get $l2
                                        i32.const 76
                                        i32.add
                                        local.get $l2
                                        i32.const 92
                                        i32.add
                                        local.get $l2
                                        i32.const 80
                                        i32.add
                                        call $rm.rm_guest_call_fp
                                        i32.const 1
                                        i32.ne
                                        br_if $B0
                                      end
                                      local.get $l2
                                      i32.const 96
                                      i32.add
                                      global.set $stack_pointer
                                      return
                                    end
                                    i32.const 2
                                    i32.const 272099
                                    i32.const 47
                                    call $rm.rm_log
                                    unreachable
                                  end
                                  i32.const 2
                                  i32.const 272099
                                  i32.const 47
                                  call $rm.rm_log
                                  unreachable
                                end
                                i32.const 2
                                i32.const 272099
                                i32.const 47
                                call $rm.rm_log
                                unreachable
                              end
                              i32.const 2
                              i32.const 272099
                              i32.const 47
                              call $rm.rm_log
                              unreachable
                            end
                            i32.const 2
                            i32.const 272099
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272055
                          i32.const 43
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272055
                        i32.const 43
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272147
                      i32.const 49
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272147
                    i32.const 49
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272147
                  i32.const 49
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272147
                i32.const 49
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272147
              i32.const 49
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272147
            i32.const 49
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272055
          i32.const 43
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $waves (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 f32)
    (local $l6 f64)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                i32.const 0
                i32.load offset=1003108
                i32.const 0
                i32.load offset=1003180
                i32.or
                i32.eqz
                br_if $B5
                local.get $p0
                i32.const 0
                call $rm.rm_call_arg
                local.set $p0
                i32.const 0
                i32.load offset=342204
                i32.const 34760548
                i32.add
                local.get $l1
                i32.const 4
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B4
                local.get $l1
                i32.load offset=4
                local.tee $l2
                i32.eqz
                br_if $B5
                i32.const 0
                i32.load offset=342204
                i32.const 25524272
                i32.add
                local.get $l1
                i32.const 4
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B3
                local.get $p0
                local.get $l1
                i32.load offset=4
                i32.ne
                br_if $B5
                local.get $l1
                i32.const 4
                i32.add
                call $f42
                block $B6
                  block $B7
                    local.get $l1
                    i32.load offset=8
                    local.tee $l3
                    br_if $B7
                    i32.const 0
                    local.set $l4
                    br $B6
                  end
                  i32.const 0
                  local.set $l4
                  local.get $l3
                  call $f43
                  i32.const 0
                  i32.load offset=1003096
                  i32.ne
                  br_if $B6
                  local.get $l1
                  i32.load offset=4
                  local.set $l4
                  local.get $l4
                  i32.const 0
                  local.get $l4
                  i32.const 24421204
                  call $f55
                  select
                  local.set $l4
                end
                local.get $l2
                i32.const 104
                i32.add
                local.get $l1
                i32.const 4
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l1
                f32.load offset=4
                local.set $l5
                local.get $p0
                i32.const 8224
                i32.add
                local.tee $l2
                local.get $l1
                i32.const 4
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B1
                i32.const 0
                local.get $l1
                i32.load offset=4
                i32.store offset=1003248
                i32.const 1003104
                local.get $l4
                local.get $p0
                local.get $l5
                f64.promote_f32
                local.tee $l6
                call $f201
                i32.const 1003176
                local.get $l4
                local.get $p0
                local.get $l6
                call $f201
                local.get $l2
                local.get $l1
                i32.const 4
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B0
                i32.const 0
                local.get $l1
                i32.load offset=4
                i32.store offset=1003252
              end
              local.get $l1
              i32.const 16
              i32.add
              global.set $stack_pointer
              return
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f201 (type $t25) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 f64)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 f64)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 f64)
    (local $l11 f32)
    (local $l12 i32)
    (local $l13 i32)
    global.get $stack_pointer
    i32.const 304
    i32.sub
    local.tee $l4
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              local.get $p0
              i32.load offset=4
              local.tee $l5
              i32.eqz
              br_if $B4
              block $B5
                block $B6
                  local.get $p1
                  local.get $l5
                  i32.ne
                  br_if $B6
                  local.get $p1
                  i32.const 4180
                  i32.add
                  local.get $l4
                  i32.const 16
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $p0
                  i32.load offset=8
                  local.get $l4
                  i32.load8_u offset=16
                  i32.ne
                  br_if $B6
                  local.get $p0
                  f64.load offset=64
                  local.tee $l6
                  f64.const 0x1.1p+5 (;=34;)
                  f64.ge
                  i32.eqz
                  br_if $B5
                end
                local.get $p0
                call $f54
                br $B4
              end
              local.get $p3
              f64.const 0x0p+0 (;=0;)
              f64.gt
              i32.eqz
              br_if $B4
              local.get $p0
              local.get $p3
              local.get $l6
              f64.add
              f64.store offset=64
              local.get $p0
              i32.load
              local.set $l7
              local.get $p2
              i32.const 10288
              i32.add
              local.get $l4
              i32.const 16
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B2
              local.get $l4
              i32.load offset=16
              local.tee $l8
              i32.const 63
              i32.const 56
              local.get $p0
              i32.const 1003104
              i32.eq
              select
              i32.gt_u
              br_if $B4
              local.get $l7
              i32.const 192
              i32.add
              local.set $l9
              local.get $l7
              i32.const 28
              i32.add
              local.get $l8
              call $f74
              block $B7
                block $B8
                  local.get $p0
                  i32.const 1003104
                  i32.ne
                  br_if $B8
                  local.get $l4
                  i64.const 4848124998864338944
                  i64.store offset=288 align=4
                  local.get $l4
                  i64.const 0
                  i64.store offset=280 align=4
                  local.get $l4
                  i64.const 0
                  i64.store offset=272 align=4
                  local.get $l4
                  i32.const 0
                  f64.load offset=1003128
                  f32.demote_f64
                  f32.store offset=264
                  local.get $l4
                  local.get $l6
                  f64.const 0x1p-1 (;=0.5;)
                  f64.mul
                  i32.trunc_sat_f64_s
                  i32.const 10
                  i32.mul
                  f64.convert_i32_s
                  local.tee $p3
                  i32.const 0
                  f64.load offset=1003144
                  f64.mul
                  i32.const 0
                  f64.load offset=1003120
                  f64.add
                  f32.demote_f64
                  f32.store offset=260
                  local.get $l4
                  local.get $p3
                  i32.const 0
                  f64.load offset=1003152
                  f64.mul
                  i32.const 0
                  f64.load offset=1003136
                  f64.add
                  f32.demote_f64
                  f32.store offset=268
                  local.get $l9
                  local.get $l4
                  i32.const 260
                  i32.add
                  i32.const 36
                  call $f123
                  local.get $l4
                  local.get $l9
                  i32.store offset=256
                  local.get $l4
                  i32.const 1
                  i32.store offset=252
                  local.get $l4
                  local.get $p2
                  i32.store offset=248
                  i32.const 1509032
                  local.get $l4
                  i32.const 248
                  i32.add
                  i32.const 3
                  call $f57
                  drop
                  br $B7
                end
                local.get $p0
                f64.load offset=56
                local.set $l10
                f64.const 0x1.c28f5c28f5c29p-1 (;=0.88;)
                local.set $p3
                block $B9
                  local.get $l6
                  f64.const 0x1.ep+4 (;=30;)
                  f64.lt
                  i32.eqz
                  br_if $B9
                  local.get $l6
                  f64.const 0x1.ep+4 (;=30;)
                  f64.div
                  f64.const 0x1.8f5c28f5c28f6p-1 (;=0.78;)
                  f64.mul
                  f64.const 0x1.999999999999ap-4 (;=0.1;)
                  f64.add
                  local.set $p3
                end
                local.get $l10
                local.get $p3
                f64.mul
                local.tee $l6
                local.get $p0
                f64.load offset=32
                f64.add
                local.set $p3
                local.get $p0
                f64.load offset=16
                local.set $l10
                i32.const 1
                local.set $p1
                loop $L10
                  local.get $l4
                  i32.const 0
                  i32.store offset=240
                  local.get $l4
                  i32.const 0
                  i32.store offset=224
                  local.get $l4
                  local.get $l10
                  f32.demote_f64
                  f32.store offset=212
                  local.get $l4
                  local.get $p3
                  f32.demote_f64
                  f32.store offset=220
                  local.get $l4
                  local.get $p0
                  f64.load offset=24
                  f32.demote_f64
                  local.tee $l11
                  f32.store offset=232
                  local.get $l4
                  local.get $l11
                  f32.store offset=216
                  local.get $l4
                  local.get $p0
                  f64.load offset=56
                  f64.const 0x1.eb851eb851eb8p-4 (;=0.12;)
                  f64.mul
                  f32.demote_f64
                  f32.store offset=244
                  local.get $l4
                  local.get $l6
                  local.get $p1
                  i32.const 13
                  i32.shl
                  local.tee $l5
                  i32.const 24576
                  i32.and
                  local.tee $l12
                  i32.const 32768
                  local.get $l12
                  i32.sub
                  local.tee $l13
                  local.get $l12
                  local.get $l13
                  i32.lt_u
                  select
                  f64.convert_i32_u
                  f64.const 0x1.921fb54442d18p-14 (;=9.58738e-05;)
                  f64.mul
                  local.tee $p3
                  local.get $p3
                  local.get $p3
                  f64.mul
                  local.tee $p3
                  f64.const -0x1.8p+2 (;=-6;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.4p+4 (;=-20;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.5p+5 (;=-42;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.2p+6 (;=-72;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.b8p+6 (;=-110;)
                  f64.div
                  f64.const 0x1p+0 (;=1;)
                  local.get $p3
                  f64.const 0x1.38p+7 (;=156;)
                  f64.div
                  f64.sub
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  local.tee $p3
                  f64.neg
                  local.get $p3
                  local.get $l5
                  i32.extend16_s
                  i32.const 0
                  i32.lt_s
                  select
                  f64.mul
                  local.get $p0
                  f64.load offset=16
                  f64.add
                  local.tee $l10
                  f32.demote_f64
                  f32.store offset=228
                  local.get $l4
                  local.get $l6
                  local.get $l5
                  i32.const 16384
                  i32.add
                  local.tee $l12
                  i32.const 24576
                  i32.and
                  local.tee $l5
                  i32.const 32768
                  local.get $l5
                  i32.sub
                  local.tee $l13
                  local.get $l5
                  local.get $l13
                  i32.lt_u
                  select
                  f64.convert_i32_u
                  f64.const 0x1.921fb54442d18p-14 (;=9.58738e-05;)
                  f64.mul
                  local.tee $p3
                  local.get $p3
                  local.get $p3
                  f64.mul
                  local.tee $p3
                  f64.const -0x1.8p+2 (;=-6;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.4p+4 (;=-20;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.5p+5 (;=-42;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.2p+6 (;=-72;)
                  f64.div
                  local.get $p3
                  f64.const -0x1.b8p+6 (;=-110;)
                  f64.div
                  f64.const 0x1p+0 (;=1;)
                  local.get $p3
                  f64.const 0x1.38p+7 (;=156;)
                  f64.div
                  f64.sub
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  f64.const 0x1p+0 (;=1;)
                  f64.add
                  f64.mul
                  local.tee $p3
                  f64.neg
                  local.get $p3
                  local.get $l12
                  i32.extend16_s
                  i32.const 0
                  i32.lt_s
                  select
                  f64.mul
                  local.get $p0
                  f64.load offset=32
                  f64.add
                  local.tee $p3
                  f32.demote_f64
                  f32.store offset=236
                  local.get $l9
                  local.get $l4
                  i32.const 212
                  i32.add
                  i32.const 36
                  call $rm.rm_guest_write_bytes
                  br_if $B1
                  local.get $l4
                  local.get $l9
                  i32.store offset=208
                  local.get $l4
                  i32.const 2
                  i32.store offset=204
                  local.get $l4
                  local.get $p2
                  i32.store offset=200
                  i32.const 0
                  i32.load offset=342204
                  i32.const 1509032
                  i32.add
                  local.get $l4
                  i32.const 200
                  i32.add
                  i32.const 3
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  local.get $l4
                  i32.const 296
                  i32.add
                  local.get $l4
                  i32.const 300
                  i32.add
                  local.get $l4
                  i32.const 16
                  i32.add
                  call $rm.rm_guest_call_fp
                  i32.const 1
                  i32.ne
                  br_if $B0
                  local.get $p1
                  i32.const 1
                  i32.add
                  local.tee $p1
                  i32.const 9
                  i32.ne
                  br_if $L10
                end
                local.get $l7
                local.get $l4
                i32.const 16
                i32.add
                i32.const 184
                call $f83
                local.get $l7
                i32.const 256
                i32.add
                local.tee $p0
                local.get $l4
                i32.const 16
                i32.add
                i32.const 184
                call $f123
                local.get $l7
                i32.const 284
                i32.add
                local.get $l8
                i32.const 4
                i32.add
                call $f74
                local.get $l4
                local.get $p0
                i32.store offset=12
                i32.const 1480420
                local.get $l4
                i32.const 12
                i32.add
                i32.const 1
                call $f57
                drop
              end
              local.get $l4
              local.get $l7
              i32.store offset=8
              i32.const 1480420
              local.get $l4
              i32.const 8
              i32.add
              i32.const 1
              call $f57
              drop
            end
            local.get $l4
            i32.const 304
            i32.add
            global.set $stack_pointer
            return
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $unlink_waves (type $t15) (param $p0 i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          i32.const 0
          i32.load offset=1003252
          i32.eqz
          br_if $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.set $p0
          block $B3
            i32.const 0
            i32.load offset=1003252
            i32.const 0
            i32.load offset=1003248
            i32.eq
            br_if $B3
            local.get $p0
            i32.const 8224
            i32.add
            local.tee $p0
            local.get $l1
            i32.const 8
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            i32.load offset=8
            i32.const 0
            i32.load offset=1003252
            i32.ne
            br_if $B3
            local.get $l1
            i32.const 0
            i32.load offset=1003248
            i32.store offset=12
            local.get $p0
            local.get $l1
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_write_bytes
            br_if $B0
          end
          i32.const 0
          i32.const 0
          i32.store offset=1003252
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)
