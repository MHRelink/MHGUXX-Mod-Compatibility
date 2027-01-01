;; 点数制-允许免素材 · 工房下单、制作与物品管理
  (func $orders (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    global.get $stack_pointer
    i32.const 2496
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
                local.tee $l2
                i32.const 7960
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B5
                block $B6
                  local.get $l1
                  i32.load offset=16
                  local.tee $p0
                  i32.eqz
                  br_if $B6
                  local.get $p0
                  i32.const 100
                  i32.add
                  local.get $l1
                  i32.const 16
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B4
                  local.get $l1
                  i32.load offset=16
                  i32.const 644
                  i32.ne
                  br_if $B6
                  local.get $l2
                  i32.const 98
                  i32.add
                  local.tee $l3
                  local.get $l1
                  i32.const 16
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $l1
                  i32.load16_u offset=16
                  local.tee $l4
                  i32.const 644
                  i32.gt_u
                  br_if $B6
                  i32.const 0
                  local.set $p0
                  i32.const 0
                  local.set $l5
                  block $B7
                    local.get $l4
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 204
                    i32.add
                    local.set $l6
                    i32.const 0
                    local.set $l5
                    block $B8
                      loop $L9
                        local.get $l6
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 2
                        call $rm.rm_guest_read_bytes
                        br_if $B2
                        local.get $l1
                        i32.load16_u offset=16
                        i32.const 241
                        i32.gt_u
                        br_if $B8
                        local.get $l6
                        i32.const 6
                        i32.add
                        local.set $l6
                        local.get $l4
                        local.get $l5
                        i32.const 1
                        i32.add
                        local.tee $l5
                        i32.ne
                        br_if $L9
                      end
                      local.get $l4
                      local.set $l5
                    end
                    local.get $l5
                    i32.const 242
                    i32.gt_u
                    br_if $B6
                  end
                  local.get $l1
                  i32.const 0
                  i32.store offset=2480
                  local.get $l1
                  i64.const 0
                  i64.store offset=2472
                  local.get $l1
                  i64.const 0
                  i64.store offset=2464
                  local.get $l1
                  i64.const 0
                  i64.store offset=2456
                  local.get $l1
                  i64.const 0
                  i64.store offset=2448
                  local.get $l1
                  i64.const 0
                  i64.store offset=2440
                  local.get $l1
                  i64.const 0
                  i64.store offset=2432
                  i32.const 0
                  local.set $l4
                  loop $L10
                    block $B11
                      local.get $l1
                      i32.const 2432
                      i32.add
                      local.get $p0
                      i32.const 283632
                      i32.add
                      i32.load8_u
                      local.tee $l7
                      i32.const 2
                      i32.shl
                      i32.add
                      local.tee $l8
                      i32.load
                      local.tee $l6
                      br_if $B11
                      local.get $l8
                      i32.const 1
                      i32.const -1
                      local.get $l7
                      call $f156
                      select
                      local.tee $l6
                      i32.store
                    end
                    block $B12
                      local.get $l6
                      i32.const 1
                      i32.lt_s
                      br_if $B12
                      local.get $l1
                      i32.const 16
                      i32.add
                      local.get $l4
                      i32.const 1
                      i32.shl
                      i32.add
                      local.tee $l6
                      local.get $p0
                      i32.const 242
                      i32.add
                      i32.store16
                      local.get $l6
                      i32.const 2
                      i32.add
                      i32.const 65280
                      i32.store align=2
                      local.get $l4
                      i32.const 3
                      i32.add
                      local.set $l4
                    end
                    local.get $p0
                    i32.const 1
                    i32.add
                    local.tee $p0
                    i32.const 402
                    i32.ne
                    br_if $L10
                  end
                  block $B13
                    local.get $l4
                    i32.eqz
                    br_if $B13
                    local.get $l2
                    local.get $l5
                    i32.const 6
                    i32.mul
                    i32.add
                    i32.const 204
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    local.get $l4
                    i32.const 1
                    i32.shl
                    call $rm.rm_guest_write_bytes
                    br_if $B1
                  end
                  local.get $l1
                  local.get $l4
                  i32.const 3
                  i32.div_s
                  local.tee $p0
                  local.get $l5
                  i32.add
                  i32.store16 offset=2494
                  local.get $l3
                  local.get $l1
                  i32.const 2494
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_write_bytes
                  br_if $B0
                  local.get $l1
                  local.get $l5
                  i32.store
                  local.get $l1
                  local.get $p0
                  i32.store offset=4
                  local.get $l1
                  i32.const 402
                  i32.store offset=8
                  i32.const 273132
                  local.get $l1
                  call $f52
                end
                local.get $l1
                i32.const 2496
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

  (func $f156 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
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
              br_if $B4
              i32.const 1
              local.set $l2
              br $B3
            end
            i32.const 0
            local.set $l2
            i32.const 0
            i32.load offset=342204
            i32.const 25788280
            i32.add
            local.get $l1
            i32.const 16
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load offset=16
            local.tee $l3
            i32.eqz
            br_if $B3
            i32.const 0
            local.set $l2
            i32.const 0
            i32.load offset=342204
            i32.const 25734544
            i32.add
            local.get $l1
            i32.const 16
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            i32.load offset=16
            i32.eqz
            br_if $B3
            local.get $l3
            i32.const 1068
            i32.add
            local.set $l4
            local.get $p0
            i32.const 1164
            i32.mul
            local.tee $p0
            i32.const 284052
            i32.add
            local.set $l3
            local.get $p0
            i32.load offset=284048
            local.set $p0
            loop $L5
              local.get $l1
              local.get $p0
              i32.store offset=8
              local.get $l1
              local.get $l4
              i32.store offset=4
              i32.const 0
              i32.load offset=342204
              i32.const 5389732
              i32.add
              local.get $l1
              i32.const 4
              i32.add
              i32.const 2
              i32.const 0
              i32.const 0
              i32.const 0
              i32.const 0
              local.get $l1
              i32.const 12
              i32.add
              local.get $l1
              i32.const 28
              i32.add
              local.get $l1
              i32.const 16
              i32.add
              call $rm.rm_guest_call_fp
              i32.const 1
              i32.ne
              br_if $B0
              local.get $l1
              i32.load offset=12
              local.tee $p0
              i32.const 1
              i32.eq
              local.set $l2
              local.get $p0
              i32.const 1
              i32.eq
              br_if $B3
              local.get $l3
              i32.load
              local.set $p0
              local.get $l3
              i32.const 4
              i32.add
              local.set $l3
              local.get $p0
              br_if $L5
            end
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
      unreachable
    end
    i32.const 2
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $confirm (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            local.get $p0
            i32.const 0
            call $rm.rm_call_arg
            local.tee $l2
            i32.const 5
            i32.add
            local.get $l1
            i32.const 20
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B3
            block $B4
              block $B5
                local.get $l1
                i32.load8_u offset=20
                br_if $B5
                local.get $l2
                i32.const 108
                i32.add
                local.get $l1
                i32.const 20
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l1
                i32.load offset=20
                i32.const 24576
                i32.and
                i32.const 8192
                i32.ne
                br_if $B5
                local.get $l2
                i32.const 8049
                local.get $l1
                i32.const 20
                i32.add
                call $f158
                i32.const -1
                i32.gt_s
                br_if $B5
                local.get $l1
                i64.const 12884901888
                i64.store offset=12 align=4
                i32.const 0
                i32.load offset=342204
                i32.const 5567072
                i32.add
                local.get $l1
                i32.const 12
                i32.add
                i32.const 2
                i32.const 0
                i32.const 0
                i32.const 0
                i32.const 0
                local.get $l1
                i32.const 44
                i32.add
                local.get $l1
                i32.const 60
                i32.add
                local.get $l1
                i32.const 48
                i32.add
                call $rm.rm_guest_call_fp
                i32.const 1
                i32.ne
                br_if $B1
                local.get $p0
                i32.const 0
                call $rm.rm_call_skip
                i32.eqz
                br_if $B4
                i32.const 2
                i32.const 272021
                i32.const 33
                call $rm.rm_log
                unreachable
              end
              local.get $p0
              call $rm.rm_call_next
              br_if $B0
            end
            local.get $l1
            i32.const 64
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
      i32.const 272055
      i32.const 43
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272197
    i32.const 31
    call $rm.rm_log
    unreachable)

  (func $f158 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              local.get $p1
              local.get $p0
              i32.add
              local.get $l3
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B4
              block $B5
                block $B6
                  local.get $l3
                  i32.load8_u
                  local.tee $p1
                  i32.const 7
                  i32.le_u
                  br_if $B6
                  i32.const -1
                  local.set $p0
                  br $B5
                end
                local.get $p0
                local.get $p1
                i32.const 48
                i32.mul
                i32.add
                local.tee $p0
                i32.const 10454
                i32.add
                local.get $l3
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B3
                local.get $l3
                i32.load16_u
                local.set $p1
                local.get $p0
                i32.const 10452
                i32.add
                local.tee $l4
                i32.const 4
                i32.add
                local.get $l3
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l3
                i32.load16_u
                local.set $l5
                block $B7
                  local.get $p1
                  i32.const -2991
                  i32.add
                  i32.const 65535
                  i32.and
                  i32.const 518
                  i32.lt_u
                  br_if $B7
                  i32.const 0
                  local.set $p0
                  local.get $p1
                  i32.const -10044
                  i32.add
                  i32.const 65535
                  i32.and
                  i32.const 106
                  i32.gt_u
                  br_if $B5
                end
                block $B8
                  local.get $l5
                  i32.const -644
                  i32.add
                  i32.const 65535
                  i32.and
                  i32.const 65134
                  i32.ge_u
                  br_if $B8
                  i32.const -1
                  local.set $p0
                  br $B5
                end
                local.get $l4
                local.get $l3
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B1
                i32.const -1
                local.set $p0
                local.get $l3
                i32.load16_u
                br_if $B5
                local.get $p2
                local.get $l5
                i32.const -242
                i32.add
                local.tee $l6
                i32.const 24
                i32.mul
                local.tee $p0
                i64.load offset=1003536
                i64.store offset=16 align=4
                local.get $p2
                local.get $p0
                i64.load offset=1003528
                i64.store offset=8 align=4
                local.get $p2
                local.get $p0
                i64.load offset=1003520
                i64.store align=4
                local.get $l4
                i32.const 16
                i32.add
                local.get $l3
                i32.const 20
                call $rm.rm_guest_read_bytes
                br_if $B0
                i32.const -1
                local.set $p0
                local.get $p2
                i32.load16_u
                local.get $p1
                i32.const 65535
                i32.and
                i32.ne
                br_if $B5
                local.get $p2
                i32.load16_u offset=2
                local.get $l5
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u
                local.get $p2
                i32.load8_u offset=4
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=1
                local.get $p2
                i32.load8_u offset=5
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=2
                local.get $p2
                i32.load8_u offset=6
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=3
                local.get $p2
                i32.load8_u offset=7
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=4
                local.get $p2
                i32.load8_u offset=8
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=5
                local.get $p2
                i32.load8_u offset=9
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=6
                local.get $p2
                i32.load8_u offset=10
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=7
                local.get $p2
                i32.load8_u offset=11
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=8
                local.get $p2
                i32.load8_u offset=12
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=9
                local.get $p2
                i32.load8_u offset=13
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=10
                local.get $p2
                i32.load8_u offset=14
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=11
                local.get $p2
                i32.load8_u offset=15
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=12
                local.get $p2
                i32.load8_u offset=16
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=13
                local.get $p2
                i32.load8_u offset=17
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=14
                local.get $p2
                i32.load8_u offset=18
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=15
                local.get $p2
                i32.load8_u offset=19
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=16
                local.get $p2
                i32.load8_u offset=20
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=17
                local.get $p2
                i32.load8_u offset=21
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=18
                local.get $p2
                i32.load8_u offset=22
                i32.ne
                br_if $B5
                local.get $l3
                i32.load8_u offset=19
                local.get $p2
                i32.load8_u offset=23
                i32.ne
                br_if $B5
                local.get $l6
                i32.load8_u offset=283632
                call $f156
                i32.eqz
                br_if $B5
                i32.const 1
                local.set $p0
                call $f45
                i32.eqz
                br_if $B5
                block $B9
                  local.get $p1
                  i32.const -3501
                  i32.add
                  i32.const 65535
                  i32.and
                  i32.const 65366
                  i32.lt_u
                  br_if $B9
                  call $f151
                  i32.eqz
                  br_if $B5
                end
                local.get $p2
                i64.const 0
                i64.store offset=16 align=4
                local.get $p2
                i64.const 0
                i64.store offset=8 align=4
              end
              local.get $l3
              i32.const 32
              i32.add
              global.set $stack_pointer
              local.get $p0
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

  (func $craft (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 144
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
                      local.get $p0
                      i32.const 0
                      call $rm.rm_call_arg
                      i32.const 68
                      local.get $l1
                      i32.const 24
                      i32.add
                      call $f158
                      local.tee $l2
                      br_if $B8
                      local.get $p0
                      call $rm.rm_call_next
                      i32.eqz
                      br_if $B7
                      i32.const 2
                      i32.const 272197
                      i32.const 31
                      call $rm.rm_log
                      unreachable
                    end
                    block $B9
                      block $B10
                        local.get $l2
                        i32.const 0
                        i32.gt_s
                        br_if $B10
                        local.get $l1
                        i32.const 0
                        i32.store offset=16
                        i32.const 3
                        local.set $l2
                        br $B9
                      end
                      i32.const 0
                      i32.load offset=342204
                      i32.const 25788280
                      i32.add
                      local.get $l1
                      i32.const 64
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B6
                      local.get $l1
                      i32.load offset=64
                      local.set $l3
                      i32.const 0
                      i32.load offset=342204
                      i32.const 25527352
                      i32.add
                      local.get $l1
                      i32.const 64
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B5
                      i32.const 0
                      local.set $l2
                      block $B11
                        local.get $l3
                        i32.eqz
                        br_if $B11
                        local.get $l1
                        i32.load offset=64
                        local.tee $l4
                        i32.eqz
                        br_if $B11
                        i32.const 0
                        local.set $l2
                        i32.const 0
                        i32.load offset=342204
                        i32.const 25527480
                        i32.add
                        local.get $l1
                        i32.const 64
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B4
                        local.get $l1
                        i32.load offset=64
                        i32.eqz
                        br_if $B11
                        local.get $l3
                        i32.const 36
                        i32.add
                        local.get $l1
                        i32.const 64
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B3
                        local.get $l1
                        i32.load offset=64
                        local.get $l1
                        i32.load offset=28
                        local.tee $l3
                        i32.lt_u
                        br_if $B11
                        local.get $l1
                        local.get $l4
                        i32.store offset=132
                        local.get $l1
                        local.get $l1
                        i32.load16_u offset=24
                        local.tee $l4
                        i32.store offset=136
                        i32.const 0
                        local.set $l2
                        i32.const 0
                        i32.load offset=342204
                        i32.const 1677360
                        i32.add
                        local.get $l1
                        i32.const 132
                        i32.add
                        i32.const 2
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        local.get $l1
                        i32.const 140
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        local.get $l1
                        i32.const 64
                        i32.add
                        call $rm.rm_guest_call_fp
                        i32.const 1
                        i32.ne
                        br_if $B2
                        local.get $l1
                        i32.load offset=140
                        i32.eqz
                        br_if $B11
                        block $B12
                          block $B13
                            block $B14
                              local.get $l1
                              i32.load16_u offset=32
                              local.tee $l2
                              br_if $B14
                              i32.const 0
                              local.set $l2
                              local.get $l1
                              i32.const 64
                              i32.add
                              local.set $l5
                              br $B13
                            end
                            local.get $l1
                            i32.const 48
                            i32.add
                            local.get $l2
                            local.get $l1
                            i32.load16_u offset=34
                            call $f46
                            local.get $l1
                            i32.load offset=60
                            local.get $l1
                            i32.load offset=56
                            i32.add
                            local.get $l1
                            i32.load offset=52
                            i32.lt_s
                            br_if $B12
                            local.get $l1
                            i32.const 80
                            i32.add
                            local.set $l5
                            local.get $l1
                            local.get $l1
                            i64.load offset=56 align=4
                            i64.store offset=72
                            local.get $l1
                            local.get $l1
                            i64.load offset=48 align=4
                            i64.store offset=64
                            i32.const 1
                            local.set $l2
                          end
                          block $B15
                            local.get $l1
                            i32.load16_u offset=36
                            local.tee $l6
                            i32.eqz
                            br_if $B15
                            local.get $l1
                            i32.const 48
                            i32.add
                            local.get $l6
                            local.get $l1
                            i32.load16_u offset=38
                            call $f46
                            local.get $l1
                            i32.load offset=60
                            local.get $l1
                            i32.load offset=56
                            i32.add
                            local.get $l1
                            i32.load offset=52
                            i32.lt_s
                            br_if $B12
                            local.get $l5
                            local.get $l1
                            i64.load offset=56 align=4
                            i64.store offset=8
                            local.get $l5
                            local.get $l1
                            i64.load offset=48 align=4
                            i64.store
                            local.get $l2
                            i32.const 1
                            i32.add
                            local.set $l2
                          end
                          block $B16
                            local.get $l1
                            i32.load16_u offset=40
                            local.tee $l5
                            i32.eqz
                            br_if $B16
                            local.get $l1
                            i32.const 48
                            i32.add
                            local.get $l5
                            local.get $l1
                            i32.load16_u offset=42
                            call $f46
                            local.get $l1
                            i32.load offset=60
                            local.get $l1
                            i32.load offset=56
                            i32.add
                            local.get $l1
                            i32.load offset=52
                            i32.lt_s
                            br_if $B12
                            local.get $l1
                            i32.const 64
                            i32.add
                            local.get $l2
                            i32.const 4
                            i32.shl
                            i32.add
                            local.tee $l5
                            local.get $l1
                            i64.load offset=56 align=4
                            i64.store offset=8
                            local.get $l5
                            local.get $l1
                            i64.load offset=48 align=4
                            i64.store
                            local.get $l2
                            i32.const 1
                            i32.add
                            local.set $l2
                          end
                          block $B17
                            local.get $l1
                            i32.load16_u offset=44
                            local.tee $l5
                            i32.eqz
                            br_if $B17
                            local.get $l1
                            i32.const 48
                            i32.add
                            local.get $l5
                            local.get $l1
                            i32.load16_u offset=46
                            call $f46
                            local.get $l1
                            i32.load offset=60
                            local.get $l1
                            i32.load offset=56
                            i32.add
                            local.get $l1
                            i32.load offset=52
                            i32.lt_s
                            br_if $B12
                            local.get $l1
                            i32.const 64
                            i32.add
                            local.get $l2
                            i32.const 4
                            i32.shl
                            i32.add
                            local.tee $l5
                            local.get $l1
                            i64.load offset=56 align=4
                            i64.store offset=8
                            local.get $l5
                            local.get $l1
                            i64.load offset=48 align=4
                            i64.store
                            local.get $l2
                            i32.const 1
                            i32.add
                            local.set $l2
                          end
                          local.get $l1
                          i32.const 64
                          i32.add
                          local.get $l2
                          local.get $l4
                          i32.const 2
                          local.get $l3
                          call $f47
                          local.set $l2
                          br $B11
                        end
                        i32.const 0
                        local.set $l2
                      end
                      block $B18
                        block $B19
                          local.get $l1
                          i32.load16_u offset=24
                          local.tee $l3
                          i32.const -3331
                          i32.add
                          i32.const 65535
                          i32.and
                          i32.const 169
                          i32.gt_u
                          br_if $B19
                          local.get $l1
                          local.get $l3
                          i32.store
                          local.get $l1
                          local.get $l1
                          i32.load16_u offset=34
                          i32.store offset=4
                          local.get $l1
                          local.get $l2
                          i32.const 1
                          i32.and
                          local.tee $l2
                          i32.store offset=8
                          i32.const 272793
                          local.get $l1
                          call $f52
                          local.get $l1
                          i32.const 0
                          i32.store offset=16
                          local.get $l2
                          br_if $B18
                          i32.const 3
                          local.set $l2
                          br $B9
                        end
                        local.get $l1
                        i32.const 0
                        i32.store offset=16
                        local.get $l2
                        i32.const 1
                        i32.and
                        br_if $B18
                        i32.const 3
                        local.set $l2
                        br $B9
                      end
                      i32.const 10
                      local.set $l2
                    end
                    local.get $l1
                    local.get $l2
                    i32.store offset=20
                    i32.const 0
                    i32.load offset=342204
                    i32.const 5567072
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 2
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    local.get $l1
                    i32.const 132
                    i32.add
                    local.get $l1
                    i32.const 48
                    i32.add
                    local.get $l1
                    i32.const 64
                    i32.add
                    call $rm.rm_guest_call_fp
                    i32.const 1
                    i32.ne
                    br_if $B1
                    local.get $p0
                    i32.const 0
                    call $rm.rm_call_skip
                    br_if $B0
                  end
                  local.get $l1
                  i32.const 144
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
    i32.const 272021
    i32.const 33
    call $rm.rm_log
    unreachable)

  (func $detach_items (type $t15) (param $p0 i32)
    (local $l1 i32)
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
            i32.load offset=342272
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 0
            call $rm.rm_call_arg
            local.tee $p0
            i32.const 0
            i32.load offset=342272
            i32.ne
            br_if $B3
            local.get $p0
            i32.const 108
            i32.add
            local.get $l1
            i32.const 4
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load offset=4
            i32.const 0
            i32.load offset=342276
            i32.ne
            br_if $B3
            i32.const 0
            i32.load offset=342272
            local.set $p0
            local.get $l1
            i32.const 0
            i32.load offset=342280
            i32.store offset=8
            local.get $p0
            i32.const 108
            i32.add
            local.get $l1
            i32.const 8
            i32.add
            i32.const 4
            call $rm.rm_guest_write_bytes
            br_if $B1
            i32.const 0
            i32.load offset=342272
            local.set $p0
            local.get $l1
            i32.const 2991
            i32.store offset=12
            local.get $p0
            i32.const 100
            i32.add
            local.get $l1
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_write_bytes
            br_if $B0
            i32.const 0
            i32.const 0
            i32.store offset=342272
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
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $item_name (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $l2
    local.get $p0
    i32.const 1
    call $rm.rm_call_arg
    local.set $l3
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  local.get $l2
                  i32.eqz
                  br_if $B6
                  i32.const 0
                  i32.load offset=342204
                  i32.const 25527212
                  i32.add
                  local.get $l1
                  i32.const 4
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $l2
                  local.get $l1
                  i32.load offset=4
                  i32.ne
                  br_if $B6
                  local.get $l3
                  i32.const 100355
                  i32.gt_u
                  br_if $B6
                  local.get $l3
                  i32.const 1
                  i32.shl
                  i32.const -4
                  i32.and
                  local.tee $l2
                  i32.load offset=342288
                  br_if $B5
                end
                local.get $p0
                call $rm.rm_call_next
                i32.eqz
                br_if $B4
                i32.const 2
                i32.const 272197
                i32.const 31
                call $rm.rm_log
                unreachable
              end
              i32.const 0
              i32.load offset=342204
              i32.const 25741896
              i32.add
              local.get $l1
              i32.const 8
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B2
              local.get $l3
              i32.const 1
              i32.and
              local.set $l4
              local.get $l2
              i32.const 342288
              i32.add
              i32.load
              local.set $l2
              block $B7
                local.get $l1
                i32.load offset=8
                local.tee $l3
                i32.eqz
                br_if $B7
                local.get $l3
                i32.const 165
                i32.add
                local.get $l1
                i32.const 15
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B1
                i32.const 2
                i32.const 0
                local.get $l1
                i32.load8_u offset=15
                i32.const 7
                i32.eq
                select
                local.get $l4
                i32.or
                local.set $l4
              end
              local.get $l2
              i32.const 52
              i32.add
              local.set $l2
              block $B8
                local.get $l4
                i32.eqz
                br_if $B8
                loop $L9
                  local.get $l2
                  local.tee $l3
                  i32.const 1
                  i32.add
                  local.set $l2
                  local.get $l3
                  i32.const 543008
                  i32.add
                  i32.load8_u
                  br_if $L9
                end
                local.get $l4
                i32.const 1
                i32.eq
                br_if $B8
                loop $L10
                  local.get $l2
                  local.tee $l3
                  i32.const 1
                  i32.add
                  local.set $l2
                  local.get $l3
                  i32.const 543008
                  i32.add
                  i32.load8_u
                  br_if $L10
                end
                local.get $l4
                i32.const 2
                i32.eq
                br_if $B8
                loop $L11
                  local.get $l2
                  local.tee $l3
                  i32.const 1
                  i32.add
                  local.set $l2
                  local.get $l3
                  i32.const 543008
                  i32.add
                  i32.load8_u
                  br_if $L11
                end
              end
              local.get $p0
              i32.const 0
              i32.load offset=658612
              local.get $l2
              i32.add
              call $rm.rm_call_skip
              br_if $B0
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
    i32.const 272021
    i32.const 33
    call $rm.rm_log
    unreachable)

  (func $discover (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 1
    call $f163)

  (func $f163 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    block $B0
      block $B1
        local.get $p0
        i32.const 1
        call $rm.rm_call_arg
        local.tee $l2
        i32.const 2990
        i32.gt_u
        br_if $B1
        local.get $p0
        call $rm.rm_call_next
        i32.eqz
        br_if $B0
        i32.const 2
        i32.const 272197
        i32.const 31
        call $rm.rm_log
        unreachable
      end
      block $B2
        block $B3
          block $B4
            block $B5
              block $B6
                local.get $l2
                i32.const 50177
                i32.gt_u
                br_if $B6
                local.get $l2
                i32.const 2
                i32.shl
                i32.load offset=342288
                local.set $l3
                local.get $p1
                i32.const 2
                i32.eq
                local.tee $l4
                br_if $B5
                local.get $l3
                i32.eqz
                br_if $B5
                local.get $l2
                local.get $p1
                i32.store8 offset=658624
                br $B4
              end
              local.get $p1
              i32.const 2
              i32.ne
              br_if $B4
              i32.const 0
              local.set $l2
              br $B2
            end
            local.get $l4
            br_if $B3
          end
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.set $l2
          br $B2
        end
        block $B7
          local.get $l3
          br_if $B7
          i32.const 0
          local.set $l2
          br $B2
        end
        local.get $l2
        i32.load8_u offset=658624
        i32.const 0
        i32.ne
        local.set $l2
      end
      local.get $p0
      local.get $l2
      call $rm.rm_call_skip
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272021
      i32.const 33
      call $rm.rm_log
      unreachable
    end)

  (func $forget (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 0
    call $f163)

  (func $found (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 2
    call $f163)

  (func $reset_found (type $t15) (param $p0 i32)
    i32.const 658624
    i32.const 0
    i32.const 50178
    memory.fill)

  (func $sort_box (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 i32)
    (local $l11 i32)
    (local $l12 i32)
    (local $l13 i32)
    (local $l14 i64)
    (local $l15 i64)
    (local $l16 i64)
    (local $l17 i64)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $l2
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  i32.const 0
                  i32.load offset=342204
                  i32.const 1675012
                  i32.add
                  local.get $l1
                  i32.const 28
                  i32.add
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  local.get $l1
                  i32.const 12
                  i32.add
                  local.get $l1
                  i32.const 24
                  i32.add
                  local.get $l1
                  i32.const 16
                  i32.add
                  call $rm.rm_guest_call_fp
                  i32.const 1
                  i32.ne
                  br_if $B6
                  block $B7
                    local.get $l1
                    i32.load offset=12
                    local.tee $l3
                    i32.const -2301
                    i32.add
                    i32.const -2301
                    i32.gt_u
                    br_if $B7
                    local.get $p0
                    i32.const 0
                    call $rm.rm_call_skip
                    i32.eqz
                    br_if $B0
                    i32.const 2
                    i32.const 272021
                    i32.const 33
                    call $rm.rm_log
                    unreachable
                  end
                  local.get $l2
                  i32.const 26
                  i32.add
                  local.set $l4
                  i32.const 0
                  local.set $l5
                  local.get $l3
                  i32.const 2
                  i32.shl
                  local.tee $l6
                  local.set $l7
                  loop $L8
                    local.get $l4
                    local.get $l5
                    i32.add
                    local.get $l5
                    i32.const 970960
                    i32.add
                    local.get $l7
                    i32.const 4096
                    local.get $l7
                    i32.const 4096
                    i32.lt_s
                    select
                    call $rm.rm_guest_read_bytes
                    br_if $B5
                    local.get $l7
                    i32.const -4096
                    i32.add
                    local.set $l7
                    local.get $l5
                    i32.const 4096
                    i32.add
                    local.tee $l5
                    local.get $l6
                    i32.lt_u
                    br_if $L8
                  end
                  i32.const 0
                  local.set $l4
                  i32.const 708816
                  i32.const 0
                  i32.const 262144
                  memory.fill
                  local.get $l3
                  i32.const 1
                  i32.lt_s
                  br_if $B1
                  block $B9
                    local.get $l3
                    i32.const -1
                    i32.add
                    local.tee $l8
                    br_if $B9
                    i32.const 0
                    local.set $l9
                    br $B3
                  end
                  local.get $l3
                  i32.const 1
                  i32.and
                  local.set $l10
                  local.get $l3
                  i32.const 4094
                  i32.and
                  local.set $l11
                  i32.const 0
                  local.set $l4
                  i32.const 970960
                  local.set $l5
                  i32.const 0
                  local.set $l9
                  loop $L10
                    local.get $l5
                    i32.load
                    local.tee $l12
                    i32.const 65535
                    i32.and
                    local.tee $l7
                    i32.const 2990
                    i32.gt_u
                    local.set $l13
                    block $B11
                      local.get $l7
                      i32.eqz
                      br_if $B11
                      local.get $l7
                      i32.const 2
                      i32.shl
                      local.tee $l7
                      local.get $l7
                      i32.load offset=708816
                      local.get $l12
                      i32.const 16
                      i32.shr_u
                      i32.add
                      i32.store offset=708816
                    end
                    local.get $l4
                    local.get $l13
                    i32.or
                    local.set $l4
                    local.get $l5
                    i32.const 4
                    i32.add
                    i32.load
                    local.tee $l12
                    i32.const 65535
                    i32.and
                    local.tee $l7
                    i32.const 2990
                    i32.gt_u
                    local.set $l13
                    block $B12
                      local.get $l7
                      i32.eqz
                      br_if $B12
                      local.get $l7
                      i32.const 2
                      i32.shl
                      local.tee $l7
                      local.get $l7
                      i32.load offset=708816
                      local.get $l12
                      i32.const 16
                      i32.shr_u
                      i32.add
                      i32.store offset=708816
                    end
                    local.get $l4
                    local.get $l13
                    i32.or
                    local.set $l4
                    local.get $l5
                    i32.const 8
                    i32.add
                    local.set $l5
                    local.get $l11
                    local.get $l9
                    i32.const 2
                    i32.add
                    local.tee $l9
                    i32.eq
                    br_if $B4
                    br $L10
                  end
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
            local.get $l10
            i32.eqz
            br_if $B2
          end
          local.get $l4
          local.get $l9
          i32.const 2
          i32.shl
          i32.load offset=970960
          local.tee $l7
          i32.const 65535
          i32.and
          local.tee $l5
          i32.const 2990
          i32.gt_u
          i32.or
          local.set $l4
          local.get $l5
          i32.eqz
          br_if $B2
          local.get $l5
          i32.const 2
          i32.shl
          local.tee $l5
          local.get $l5
          i32.load offset=708816
          local.get $l7
          i32.const 16
          i32.shr_u
          i32.add
          i32.store offset=708816
        end
        local.get $l4
        i32.const 1
        i32.and
        i32.eqz
        br_if $B1
        i64.const 1
        local.set $l14
        i32.const 0
        local.set $l9
        block $B13
          block $B14
            block $B15
              loop $L16
                block $B17
                  local.get $l14
                  i32.wrap_i64
                  local.tee $l7
                  i32.const 2
                  i32.shl
                  local.tee $l4
                  i32.load offset=708816
                  local.tee $l5
                  i32.eqz
                  br_if $B17
                  i64.const 281470681743360
                  local.set $l15
                  block $B18
                    local.get $l14
                    i64.const 50177
                    i64.gt_u
                    br_if $B18
                    local.get $l7
                    i32.const 56
                    i32.mul
                    i32.const 0
                    i32.load offset=342276
                    i32.add
                    i32.const 16
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_read_bytes
                    br_if $B15
                    local.get $l1
                    i64.load16_u offset=16
                    i64.const 32
                    i64.shl
                    local.set $l15
                    local.get $l4
                    i32.const 708816
                    i32.add
                    i32.load
                    local.set $l5
                  end
                  local.get $l5
                  i32.const 1
                  i32.lt_s
                  br_if $B17
                  local.get $l15
                  local.get $l14
                  i64.or
                  local.set $l16
                  local.get $l9
                  i32.const 3
                  i32.shl
                  i32.const 980152
                  i32.add
                  local.set $l13
                  loop $L19
                    local.get $l5
                    local.set $l4
                    local.get $l9
                    local.get $l3
                    i32.eq
                    br_if $B13
                    i32.const 6488064
                    local.get $l4
                    i32.const 99
                    local.get $l4
                    i32.const 99
                    i32.lt_u
                    select
                    i32.const 16
                    i32.shl
                    i32.sub
                    i64.extend_i32_u
                    local.get $l16
                    i64.or
                    local.set $l17
                    i32.const 0
                    local.set $l12
                    block $B20
                      local.get $l9
                      i32.eqz
                      br_if $B20
                      local.get $l13
                      local.set $l5
                      local.get $l9
                      local.set $l7
                      loop $L21
                        block $B22
                          local.get $l5
                          i64.load
                          local.tee $l15
                          local.get $l17
                          i64.gt_u
                          br_if $B22
                          local.get $l7
                          local.set $l12
                          br $B20
                        end
                        local.get $l5
                        i32.const 8
                        i32.add
                        local.get $l15
                        i64.store
                        local.get $l5
                        i32.const -8
                        i32.add
                        local.set $l5
                        local.get $l7
                        i32.const -1
                        i32.add
                        local.tee $l7
                        br_if $L21
                      end
                    end
                    local.get $l9
                    i32.const 1
                    i32.add
                    local.set $l9
                    local.get $l12
                    i32.const 3
                    i32.shl
                    i32.const 980160
                    i32.add
                    local.get $l17
                    i64.store
                    local.get $l13
                    i32.const 8
                    i32.add
                    local.set $l13
                    local.get $l4
                    i32.const -99
                    i32.add
                    local.set $l5
                    local.get $l4
                    i32.const 99
                    i32.gt_s
                    br_if $L19
                  end
                end
                local.get $l14
                i64.const 65534
                i64.gt_u
                br_if $B14
                local.get $l14
                i64.const 1
                i64.add
                local.set $l14
                local.get $l9
                local.get $l3
                i32.le_s
                br_if $L16
                br $B14
              end
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          local.get $l9
          local.get $l3
          i32.gt_s
          br_if $B13
          i32.const 0
          local.set $l10
          i32.const 0
          local.set $l5
          block $B23
            local.get $l8
            i32.eqz
            br_if $B23
            local.get $l3
            i32.const 1
            i32.and
            local.set $l8
            local.get $l3
            i32.const 4094
            i32.and
            local.set $l11
            i32.const 0
            local.set $l13
            i32.const 980160
            local.set $l7
            i32.const 970960
            local.set $l5
            loop $L24
              i32.const 0
              local.set $l4
              block $B25
                local.get $l13
                local.tee $l12
                local.get $l9
                i32.ge_s
                br_if $B25
                local.get $l7
                i32.load
                local.tee $l4
                i32.const 65535
                i32.and
                local.get $l4
                i32.const -65536
                i32.and
                i32.sub
                i32.const 6488064
                i32.add
                local.set $l4
              end
              local.get $l5
              local.get $l4
              i32.store
              i32.const 0
              local.set $l4
              block $B26
                local.get $l12
                i32.const 1
                i32.add
                local.tee $l13
                local.get $l9
                i32.ge_s
                br_if $B26
                local.get $l7
                i32.const 8
                i32.add
                i32.load
                local.tee $l4
                i32.const 65535
                i32.and
                local.get $l4
                i32.const -65536
                i32.and
                i32.sub
                i32.const 6488064
                i32.add
                local.set $l4
              end
              local.get $l5
              i32.const 4
              i32.add
              local.get $l4
              i32.store
              local.get $l5
              i32.const 8
              i32.add
              local.set $l5
              local.get $l7
              i32.const 16
              i32.add
              local.set $l7
              local.get $l13
              i32.const 1
              i32.add
              local.tee $l13
              local.get $l11
              i32.ne
              br_if $L24
            end
            local.get $l8
            i32.eqz
            br_if $B13
            local.get $l12
            i32.const 2
            i32.add
            local.set $l5
          end
          block $B27
            local.get $l5
            local.get $l9
            i32.ge_s
            br_if $B27
            local.get $l5
            i32.const 3
            i32.shl
            i32.load offset=980160
            local.tee $l7
            i32.const 65535
            i32.and
            local.get $l7
            i32.const -65536
            i32.and
            i32.sub
            i32.const 6488064
            i32.add
            local.set $l10
          end
          local.get $l5
          i32.const 2
          i32.shl
          local.get $l10
          i32.store offset=970960
        end
        local.get $l2
        i32.const 9226
        i32.add
        local.set $l4
        i32.const 0
        local.set $l5
        local.get $l6
        local.set $l7
        block $B28
          block $B29
            block $B30
              loop $L31
                local.get $l4
                local.get $l5
                i32.add
                local.get $l5
                i32.const 970960
                i32.add
                local.get $l7
                i32.const 4096
                local.get $l7
                i32.const 4096
                i32.lt_s
                select
                call $rm.rm_guest_write_bytes
                br_if $B30
                local.get $l7
                i32.const -4096
                i32.add
                local.set $l7
                local.get $l5
                i32.const 4096
                i32.add
                local.tee $l5
                local.get $l6
                i32.lt_u
                br_if $L31
              end
              block $B32
                local.get $l3
                i32.const 1
                i32.shl
                local.tee $l6
                i32.eqz
                br_if $B32
                i32.const 970960
                i32.const 255
                local.get $l6
                memory.fill
              end
              local.get $l2
              i32.const 18426
              i32.add
              local.set $l4
              i32.const 0
              local.set $l5
              local.get $l6
              local.set $l7
              loop $L33
                local.get $l4
                local.get $l5
                i32.add
                local.get $l5
                i32.const 970960
                i32.add
                local.get $l7
                i32.const 4096
                local.get $l7
                i32.const 4096
                i32.lt_s
                select
                call $rm.rm_guest_write_bytes
                br_if $B29
                local.get $l7
                i32.const -4096
                i32.add
                local.set $l7
                local.get $l5
                i32.const 4096
                i32.add
                local.tee $l5
                local.get $l6
                i32.lt_u
                br_if $L33
              end
              local.get $p0
              i32.const 0
              call $rm.rm_call_skip
              br_if $B28
              br $B0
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
        i32.const 272021
        i32.const 33
        call $rm.rm_log
        unreachable
      end
      local.get $p0
      call $rm.rm_call_next
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272197
      i32.const 31
      call $rm.rm_log
      unreachable
    end
    local.get $l1
    i32.const 32
    i32.add
    global.set $stack_pointer)

  (func $f168 (type $t10) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    block $B0
      block $B1
        local.get $p2
        i32.eqz
        br_if $B1
        i32.const 0
        local.set $l4
        local.get $p2
        local.set $l5
        loop $L2
          local.get $l5
          i32.const 4096
          local.get $l5
          i32.const 4096
          i32.lt_s
          select
          local.set $l6
          local.get $p1
          local.get $l4
          i32.add
          local.set $l7
          local.get $p0
          local.get $l4
          i32.add
          local.set $l8
          block $B3
            block $B4
              local.get $p3
              i32.eqz
              br_if $B4
              local.get $l8
              local.get $l7
              local.get $l6
              call $rm.rm_guest_write_bytes
              i32.eqz
              br_if $B3
              i32.const 2
              i32.const 272147
              i32.const 49
              call $rm.rm_log
              unreachable
            end
            local.get $l8
            local.get $l7
            local.get $l6
            call $rm.rm_guest_read_bytes
            br_if $B0
          end
          local.get $l5
          i32.const -4096
          i32.add
          local.set $l5
          local.get $l4
          i32.const 4096
          i32.add
          local.tee $l4
          local.get $p2
          i32.lt_u
          br_if $L2
        end
      end
      return
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $extract_clear (type $t15) (param $p0 i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      i32.const 0
      i32.load offset=998560
      i32.eqz
      br_if $B0
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      local.tee $p0
      i32.const 0
      i32.load offset=998560
      i32.ne
      br_if $B0
      local.get $l1
      i32.const 1065353216
      i32.store offset=12
      local.get $l1
      i64.const 4575657222473777152
      i64.store offset=4 align=4
      local.get $p0
      i32.const 13096
      i32.add
      local.get $l1
      i32.const 4
      i32.add
      i32.const 12
      call $rm.rm_guest_write_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer)

  (func $extract (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 f32)
    global.get $stack_pointer
    i32.const 192
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $l1
    i32.const 32
    i32.add
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.tee $l2
    i32.const 13
    call $f114
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      local.get $l1
                      i32.load offset=64
                      local.tee $l3
                      local.get $l1
                      i32.load offset=72
                      local.tee $l4
                      i32.or
                      br_if $B8
                      local.get $p0
                      call $rm.rm_call_next
                      i32.eqz
                      br_if $B7
                      i32.const 2
                      i32.const 272197
                      i32.const 31
                      call $rm.rm_log
                      unreachable
                    end
                    local.get $l2
                    i32.const 13136
                    i32.add
                    local.tee $l5
                    local.get $l1
                    i32.const 20
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B6
                    block $B9
                      local.get $l1
                      i32.load8_u offset=20
                      local.tee $l6
                      i32.const -8
                      i32.add
                      i32.const 255
                      i32.and
                      i32.const 248
                      i32.gt_u
                      br_if $B9
                      local.get $p0
                      call $rm.rm_call_next
                      i32.eqz
                      br_if $B7
                      i32.const 2
                      i32.const 272197
                      i32.const 31
                      call $rm.rm_log
                      unreachable
                    end
                    block $B10
                      local.get $l6
                      i32.const 255
                      i32.and
                      i32.const 4
                      i32.gt_u
                      br_if $B10
                      local.get $l2
                      call $f56
                      i32.eqz
                      br_if $B10
                      local.get $l2
                      i32.const 13096
                      i32.add
                      local.tee $l3
                      local.get $l1
                      i32.const 20
                      i32.add
                      i32.const 12
                      call $rm.rm_guest_read_bytes
                      br_if $B5
                      local.get $p0
                      call $rm.rm_call_next
                      br_if $B4
                      local.get $l4
                      i32.eqz
                      br_if $B7
                      local.get $l2
                      call $f56
                      i32.eqz
                      br_if $B7
                      local.get $l3
                      local.get $l1
                      i32.const 20
                      i32.add
                      i32.const 12
                      call $f123
                      br $B7
                    end
                    i32.const 0
                    i32.load offset=998560
                    local.set $l7
                    i32.const 0
                    local.get $l2
                    i32.const 0
                    local.get $l6
                    i32.const 255
                    i32.and
                    i32.const 5
                    i32.lt_u
                    select
                    i32.const 0
                    local.get $l3
                    select
                    i32.store offset=998560
                    local.get $p0
                    call $rm.rm_call_next
                    local.set $p0
                    i32.const 0
                    local.get $l7
                    i32.store offset=998560
                    local.get $p0
                    br_if $B3
                    local.get $l4
                    i32.eqz
                    br_if $B7
                    local.get $l5
                    local.get $l1
                    i32.const 20
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B2
                    local.get $l1
                    i32.load8_u offset=20
                    br_if $B7
                    local.get $l2
                    call $f56
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 13096
                    i32.add
                    local.tee $p0
                    local.get $l1
                    i32.const 20
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    local.get $l1
                    local.get $l1
                    f32.load offset=20
                    f32.const 0x1.8p+0 (;=1.5;)
                    f32.mul
                    local.tee $l8
                    f32.store offset=16
                    local.get $l1
                    local.get $l8
                    f32.store offset=12
                    local.get $l1
                    local.get $l8
                    f32.store offset=8
                    local.get $p0
                    local.get $l1
                    i32.const 8
                    i32.add
                    i32.const 12
                    call $rm.rm_guest_write_bytes
                    br_if $B0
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
            i32.const 272197
            i32.const 31
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 270568
          i32.const 18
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
    unreachable)

  (func $f171 (type $t3) (param $p0 i32) (result i32)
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
          block $B3
            local.get $p0
            i32.load offset=4
            local.tee $l2
            br_if $B3
            i32.const 0
            local.set $l3
            br $B2
          end
          i32.const 0
          local.set $l3
          local.get $l2
          call $f43
          local.set $l4
          block $B4
            i32.const 0
            i32.load offset=3233864
            br_if $B4
            local.get $l4
            local.set $l3
            br $B2
          end
          i32.const 0
          i32.load offset=3233888
          local.get $p0
          i32.load
          i32.ne
          br_if $B2
          i32.const 0
          local.set $l3
          i32.const 0
          i32.load offset=3233892
          local.get $l2
          i32.ne
          br_if $B2
          i32.const 0
          i32.load offset=3233904
          local.get $l4
          i32.ne
          br_if $B2
          i32.const 0
          i32.load offset=3233896
          local.set $l3
          i32.const 0
          i32.load offset=342204
          i32.const 25741896
          i32.add
          local.get $l1
          i32.const 8
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load offset=8
          i32.const 28
          i32.add
          local.get $l1
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B0
          i32.const 0
          i32.load offset=3233900
          i32.const 0
          local.get $l3
          local.get $l1
          i32.load offset=12
          i32.eq
          select
          local.set $l3
        end
        local.get $l1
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
    unreachable)

  (func $shell (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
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
                  local.get $p0
                  i32.const 0
                  call $rm.rm_call_arg
                  local.tee $l2
                  i32.const 4972
                  i32.add
                  local.get $l1
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B6
                  block $B7
                    local.get $l1
                    i32.load
                    local.tee $p0
                    i32.eqz
                    br_if $B7
                    local.get $p0
                    i32.const 4
                    i32.add
                    local.get $l1
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B5
                    local.get $l1
                    i32.load
                    i32.const 67
                    i32.ne
                    br_if $B7
                    local.get $p0
                    i32.const 17
                    i32.add
                    local.get $l1
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l1
                    i32.load8_u
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 5037
                    i32.add
                    local.get $l1
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l1
                    i32.load8_u
                    i32.const 1
                    i32.ne
                    br_if $B7
                    local.get $l2
                    i32.const 5044
                    i32.add
                    local.get $l1
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B2
                    local.get $l1
                    i32.load
                    local.get $l2
                    i32.ne
                    br_if $B7
                    local.get $l2
                    i32.const 5048
                    i32.add
                    local.get $l1
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    local.get $l1
                    i32.load8_u
                    i32.const 2
                    i32.ne
                    br_if $B7
                    local.get $l2
                    i32.const 5142
                    i32.add
                    local.get $l1
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B0
                    local.get $l1
                    i32.load8_u
                    br_if $B7
                    local.get $p0
                    i32.const 8
                    i32.add
                    call $f65
                    local.set $l3
                    local.get $p0
                    i32.const 12
                    i32.add
                    call $f65
                    local.set $p0
                    local.get $l3
                    i32.const 27
                    i32.gt_u
                    br_if $B7
                    local.get $l2
                    i32.const 5144
                    i32.add
                    call $f65
                    local.get $p0
                    i32.ne
                    br_if $B7
                    local.get $l1
                    local.get $p0
                    i32.const 14
                    call $f114
                    block $B8
                      local.get $l1
                      i32.load offset=44
                      i32.eqz
                      br_if $B8
                      local.get $l2
                      i32.const 5052
                      i32.add
                      local.set $p0
                      local.get $p0
                      local.get $p0
                      call $f61
                      f32.const 0x1.8p+0 (;=1.5;)
                      f32.mul
                      call $f62
                    end
                    local.get $l1
                    i32.load offset=48
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 5032
                    i32.add
                    i32.const 56
                    i32.const 80
                    local.get $l3
                    i32.const 4
                    i32.lt_u
                    select
                    i32.add
                    local.tee $p0
                    call $f95
                    i32.const 1
                    i32.lt_s
                    br_if $B7
                    local.get $p0
                    local.get $p0
                    call $f95
                    i32.const 13
                    i32.mul
                    i32.const 10
                    i32.div_s
                    local.tee $l2
                    i32.const 32767
                    local.get $l2
                    i32.const 32767
                    i32.lt_s
                    select
                    i32.const 65535
                    i32.and
                    call $f73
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
    unreachable)
