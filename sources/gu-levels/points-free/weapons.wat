;; 点数制-允许免素材 · 斩味、弹药、弓蓄力和瓶
  (func $sharpness (type $t15) (param $p0 i32)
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
    i32.const 0
    i32.load offset=342216
    local.set $l2
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $l3
    block $B0
      block $B1
        block $B2
          block $B3
            local.get $l2
            i32.eqz
            br_if $B3
            local.get $l2
            i32.load8_u offset=16
            br_if $B3
            local.get $l2
            i32.load8_u offset=18
            br_if $B3
            local.get $l2
            i32.load
            local.get $l3
            i32.ne
            br_if $B3
            local.get $p0
            i32.const 1
            call $rm.rm_call_arg
            i32.const -1
            i32.gt_s
            br_if $B3
            i32.const 0
            i32.load offset=341964
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load offset=341960
            i32.const 1031
            i32.add
            local.get $l1
            i32.const 15
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l1
            i32.load8_u offset=15
            i32.const 8
            i32.and
            br_if $B2
          end
          local.get $p0
          call $rm.rm_call_next
          i32.eqz
          br_if $B1
          i32.const 2
          i32.const 272197
          i32.const 31
          call $rm.rm_log
          unreachable
        end
        block $B4
          i32.const 0
          i32.load offset=341956
          call $f59
          i32.const 255
          i32.and
          i32.load8_u offset=277488
          local.tee $l4
          br_if $B4
          local.get $p0
          call $f72
          br $B1
        end
        local.get $l2
        i32.const 1
        i32.store8 offset=18
        local.get $l3
        i32.const 10100
        i32.add
        local.tee $l2
        call $f65
        local.set $l5
        local.get $p0
        call $f72
        block $B5
          local.get $l2
          call $f65
          local.get $l5
          i32.lt_u
          br_if $B5
          local.get $p0
          i32.const 2
          call $rm.rm_call_arg
          br_if $B1
          i32.const 85
          call $f89
          br_if $B5
          i32.const 268
          call $f89
          br_if $B5
          i32.const 286
          call $f89
          br_if $B5
          i32.const 303
          call $f89
          br_if $B5
          i32.const 278
          call $f89
          br_if $B5
          i32.const 296
          call $f89
          i32.eqz
          br_if $B1
        end
        local.get $l1
        i32.const 1
        i32.store offset=8
        local.get $l1
        local.get $l3
        i32.store
        local.get $l1
        i32.const 0
        local.get $l4
        i32.sub
        i32.store offset=4
        i32.const 2806408
        local.get $l1
        i32.const 3
        call $f57
        drop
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
    unreachable)

  (func $reload (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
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
            i32.const 0
            call $rm.rm_call_arg
            local.tee $p0
            call $f127
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load offset=341956
            i32.const 1236
            i32.add
            local.get $l1
            i32.const 13
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load8_u offset=13
            i32.const 253
            i32.and
            i32.const 4
            i32.ne
            br_if $B3
            local.get $p0
            call $f128
            i32.const 1
            i32.and
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 11140
            i32.add
            local.tee $p0
            local.get $l1
            i32.const 14
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            i32.load8_u offset=14
            local.tee $l2
            i32.const -1
            i32.add
            i32.const 255
            i32.and
            i32.const 12
            i32.gt_u
            br_if $B3
            local.get $l1
            local.get $l2
            i32.const 1
            i32.shl
            i32.store8 offset=15
            local.get $p0
            local.get $l1
            i32.const 15
            i32.add
            i32.const 1
            call $rm.rm_guest_write_bytes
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
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f127 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    local.set $l2
    block $B0
      block $B1
        block $B2
          local.get $p0
          call $f98
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=341964
          i32.eqz
          br_if $B2
          i32.const 1
          local.set $l2
          i32.const 0
          i32.load offset=341960
          i32.const 1031
          i32.add
          local.get $l1
          i32.const 13
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load8_u offset=13
          i32.const 32
          i32.and
          br_if $B2
          i32.const 0
          local.set $l2
          i32.const 0
          i32.load offset=341964
          i32.eqz
          br_if $B2
          i32.const 928
          local.set $p0
          loop $L3
            local.get $p0
            i32.const 0
            i32.load offset=341960
            i32.add
            local.get $l1
            i32.const 14
            i32.add
            i32.const 2
            call $rm.rm_guest_read_bytes
            br_if $B0
            i32.const 0
            local.set $l2
            local.get $l1
            i32.load16_u offset=14
            local.tee $l3
            i32.eqz
            br_if $B2
            block $B4
              local.get $l3
              i32.const 354
              i32.eq
              br_if $B4
              local.get $p0
              i32.const 2
              i32.add
              local.tee $p0
              i32.const 988
              i32.eq
              br_if $B2
              br $L3
            end
          end
          i32.const 1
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

  (func $f128 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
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
            i32.load offset=341956
            i32.const 1060
            i32.add
            local.get $l1
            i32.const 4
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B3
            local.get $l1
            i32.load offset=4
            local.set $l2
            local.get $p0
            i32.const 11128
            i32.add
            local.get $l1
            i32.const 8
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load offset=8
            local.set $l3
            local.get $p0
            i32.const 11136
            i32.add
            local.get $l1
            i32.const 14
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B1
            i32.const 0
            local.set $p0
            block $B4
              local.get $l1
              i32.load8_u offset=14
              i32.const 49
              i32.gt_u
              br_if $B4
              local.get $l3
              i32.const 73
              i32.gt_u
              br_if $B4
              local.get $l2
              i32.eqz
              br_if $B4
              local.get $l2
              local.get $l3
              i32.const 12
              i32.mul
              i32.add
              i32.const 4
              i32.add
              local.get $l1
              i32.const 15
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B0
              local.get $l1
              i32.load8_u offset=15
              local.set $p0
            end
            local.get $l1
            i32.const 16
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
    unreachable)

  (func $f129 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    local.get $l2
    local.get $p1
    i32.store8 offset=15
    block $B0
      local.get $p0
      local.get $l2
      i32.const 15
      i32.add
      i32.const 1
      call $rm.rm_guest_write_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    local.get $l2
    i32.const 16
    i32.add
    global.set $stack_pointer)

  (func $siege (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    i32.load offset=342224
    local.set $l2
    i32.const 0
    local.set $l3
    block $B0
      block $B1
        block $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.tee $l4
          call $f127
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=341956
          i32.const 1236
          i32.add
          local.get $l1
          i32.const 15
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l4
          i32.const 0
          local.get $l1
          i32.load8_u offset=15
          i32.const 4
          i32.eq
          select
          local.set $l3
        end
        i32.const 0
        local.get $l3
        i32.store offset=342224
        local.get $p0
        call $rm.rm_call_next
        local.set $p0
        i32.const 0
        local.get $l2
        i32.store offset=342224
        local.get $p0
        br_if $B0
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
    i32.const 270568
    i32.const 18
    call $rm.rm_log
    unreachable)

  (func $siege_count (type $t15) (param $p0 i32)
    (local $l1 i32)
    block $B0
      i32.const 0
      i32.load offset=342224
      local.tee $l1
      i32.eqz
      br_if $B0
      local.get $l1
      call $f128
      i32.const 5
      i32.and
      i32.const 5
      i32.ne
      br_if $B0
      local.get $p0
      i32.const 32767
      local.get $p0
      call $rm.rm_call_result
      local.tee $l1
      i32.const 1
      i32.shl
      local.get $l1
      i32.const 16383
      i32.gt_u
      select
      call $rm.rm_call_set_result
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 271981
      i32.const 39
      call $rm.rm_log
      unreachable
    end)

  (func $kneel (type $t15) (param $p0 i32)
    (local $l1 i32)
    i32.const 0
    i32.load offset=342228
    local.set $l1
    i32.const 0
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    i32.store offset=342228
    local.get $p0
    call $rm.rm_call_next
    local.set $p0
    i32.const 0
    local.get $l1
    i32.store offset=342228
    block $B0
      local.get $p0
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 270568
      i32.const 18
      call $rm.rm_log
      unreachable
    end)

  (func $magazine (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 48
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
                  block $B7
                    local.get $p0
                    i32.const 1
                    call $rm.rm_call_arg
                    i32.const -1
                    i32.ne
                    br_if $B7
                    local.get $l2
                    call $f134
                    i32.eqz
                    br_if $B7
                    i32.const 0
                    i32.load offset=341956
                    i32.const 1236
                    i32.add
                    local.get $l1
                    i32.const 32
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l1
                    i32.load8_u offset=32
                    i32.const 253
                    i32.and
                    i32.const 4
                    i32.ne
                    br_if $B7
                    i32.const 0
                    i32.load offset=342204
                    i32.const 25734544
                    i32.add
                    local.get $l1
                    i32.const 32
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l1
                    i64.const 4294967301
                    i64.store offset=20 align=4
                    local.get $l1
                    local.get $l1
                    i32.load offset=32
                    i32.store offset=16
                    i32.const 0
                    i32.load offset=342204
                    i32.const 3825360
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 3
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    local.get $l1
                    i32.const 28
                    i32.add
                    local.get $l1
                    i32.const 44
                    i32.add
                    local.get $l1
                    i32.const 32
                    i32.add
                    call $rm.rm_guest_call_fp
                    i32.const 1
                    i32.ne
                    br_if $B2
                    local.get $l1
                    i32.load offset=28
                    br_if $B7
                    local.get $l1
                    local.get $l2
                    i32.store offset=8
                    local.get $l2
                    i32.const 11136
                    i32.add
                    local.tee $l3
                    local.get $l1
                    i32.const 32
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    local.get $l1
                    local.get $l1
                    i32.load8_u offset=32
                    i32.store offset=12
                    i32.const 0
                    i32.load offset=342204
                    i32.const 3141448
                    i32.add
                    local.get $l1
                    i32.const 8
                    i32.add
                    i32.const 2
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    local.get $l1
                    i32.const 28
                    i32.add
                    local.get $l1
                    i32.const 44
                    i32.add
                    local.get $l1
                    i32.const 32
                    i32.add
                    call $rm.rm_guest_call_fp
                    i32.const 1
                    i32.ne
                    br_if $B0
                    local.get $l1
                    i32.load offset=28
                    i32.const 100
                    i32.ne
                    br_if $B6
                  end
                  local.get $p0
                  call $rm.rm_call_next
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 272197
                  i32.const 31
                  call $rm.rm_log
                  unreachable
                end
                block $B8
                  i32.const 0
                  i32.load offset=342228
                  local.get $l2
                  i32.ne
                  br_if $B8
                  local.get $l2
                  i32.const 13094
                  i32.add
                  local.tee $l2
                  call $f95
                  i32.const 1
                  i32.lt_s
                  br_if $B8
                  local.get $l2
                  local.get $l2
                  call $f67
                  i32.const 1
                  i32.add
                  i32.const 65535
                  i32.and
                  call $f73
                end
                local.get $p0
                local.get $l3
                call $f76
              end
              local.get $l1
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

  (func $f134 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    local.set $l2
    block $B0
      block $B1
        block $B2
          local.get $p0
          call $f98
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=341964
          i32.eqz
          br_if $B2
          i32.const 0
          local.set $l2
          i32.const 0
          i32.load offset=341960
          i32.const 1031
          i32.add
          local.get $l1
          i32.const 13
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load8_u offset=13
          i32.const 64
          i32.and
          i32.eqz
          br_if $B2
          local.get $p0
          i32.const 9506
          i32.add
          local.get $l1
          i32.const 14
          i32.add
          i32.const 2
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l1
          i32.load16_u offset=14
          i32.const 100
          i32.rem_u
          i32.const 30
          i32.lt_u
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

  (func $ammo (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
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
                  block $B7
                    local.get $p0
                    i32.const 2
                    call $rm.rm_call_arg
                    i32.const -1
                    i32.ne
                    br_if $B7
                    local.get $l2
                    call $f134
                    i32.eqz
                    br_if $B7
                    i32.const 0
                    i32.load offset=341956
                    i32.const 1236
                    i32.add
                    local.get $l1
                    i32.const 8
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l1
                    i32.load8_u offset=8
                    i32.const 253
                    i32.and
                    i32.const 4
                    i32.eq
                    br_if $B6
                    i32.const 0
                    i32.load offset=341956
                    i32.const 1236
                    i32.add
                    local.get $l1
                    i32.const 9
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l1
                    i32.load8_u offset=9
                    i32.const 10
                    i32.eq
                    br_if $B6
                  end
                  local.get $p0
                  call $rm.rm_call_next
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 272197
                  i32.const 31
                  call $rm.rm_log
                  unreachable
                end
                block $B8
                  i32.const 0
                  i32.load8_u offset=342208
                  i32.const 1
                  i32.ne
                  br_if $B8
                  local.get $l2
                  i32.const 9506
                  i32.add
                  local.tee $l2
                  local.get $l1
                  i32.const 10
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  block $B9
                    block $B10
                      block $B11
                        local.get $l1
                        i32.load16_u offset=10
                        local.tee $l3
                        i32.const 100
                        i32.rem_u
                        i32.const 20
                        i32.lt_u
                        br_if $B11
                        local.get $l1
                        local.get $l3
                        i32.const -10
                        i32.add
                        i32.store16 offset=12
                        local.get $l2
                        local.get $l1
                        i32.const 12
                        i32.add
                        i32.const 2
                        call $rm.rm_guest_write_bytes
                        i32.eqz
                        br_if $B10
                        i32.const 2
                        i32.const 272147
                        i32.const 49
                        call $rm.rm_log
                        unreachable
                      end
                      local.get $p0
                      call $rm.rm_call_next
                      local.set $p0
                      br $B9
                    end
                    local.get $p0
                    call $rm.rm_call_next
                    local.set $p0
                    local.get $l2
                    local.get $l1
                    i32.const 14
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    local.get $l3
                    i32.const -10
                    i32.add
                    local.get $l1
                    i32.load16_u offset=14
                    i32.ne
                    br_if $B9
                    local.get $l2
                    local.get $l3
                    call $f73
                  end
                  local.get $p0
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 270568
                  i32.const 18
                  call $rm.rm_log
                  unreachable
                end
                local.get $p0
                i32.const 1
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

  (func $bow_threshold (type $t15) (param $p0 i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          call $f127
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=341956
          i32.const 1236
          i32.add
          local.get $l1
          i32.const 15
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load8_u offset=15
          i32.const 10
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 1
          call $rm.rm_call_arg
          i32.const 255
          i32.gt_u
          br_if $B2
          local.get $p0
          i32.const 1
          local.get $p0
          i32.const 1
          call $rm.rm_call_arg
          i32.const -2147483648
          i32.or
          call $rm.rm_call_set_arg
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
    i32.const 271942
    i32.const 38
    call $rm.rm_log
    unreachable)

  (func $bow_charge (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 f32)
    (local $l4 f64)
    (local $l5 f64)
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
                block $B6
                  block $B7
                    local.get $p0
                    i32.const 0
                    call $rm.rm_call_arg
                    local.tee $l2
                    call $f127
                    i32.eqz
                    br_if $B7
                    i32.const 0
                    i32.load offset=341956
                    i32.const 1236
                    i32.add
                    local.get $l1
                    i32.const 3
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l1
                    i32.load8_u offset=3
                    i32.const 10
                    i32.eq
                    br_if $B6
                  end
                  local.get $p0
                  call $rm.rm_call_next
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 272197
                  i32.const 31
                  call $rm.rm_log
                  unreachable
                end
                local.get $l2
                i32.const 11124
                i32.add
                local.tee $l2
                local.get $l1
                i32.const 4
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B3
                block $B8
                  block $B9
                    local.get $l1
                    f32.load offset=4
                    local.tee $l3
                    f32.const 0x0p+0 (;=0;)
                    f32.gt
                    i32.eqz
                    br_if $B9
                    local.get $l3
                    f32.const 0x1p+16 (;=65536;)
                    f32.lt
                    br_if $B8
                  end
                  local.get $p0
                  call $rm.rm_call_next
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 272197
                  i32.const 31
                  call $rm.rm_log
                  unreachable
                end
                local.get $l1
                local.get $l3
                f64.promote_f32
                f64.const 0x1.b333333333333p-1 (;=0.85;)
                f64.div
                local.tee $l4
                i32.trunc_sat_f64_s
                i32.const 1
                i32.add
                f64.convert_i32_s
                local.tee $l5
                local.get $l4
                local.get $l3
                local.get $l5
                f64.const 0x1.b333333333333p-1 (;=0.85;)
                f64.mul
                f32.demote_f64
                f32.ge
                select
                f32.demote_f64
                f32.store offset=8
                local.get $l2
                local.get $l1
                i32.const 8
                i32.add
                i32.const 4
                call $rm.rm_guest_write_bytes
                br_if $B2
                local.get $p0
                call $rm.rm_call_next
                local.set $p0
                local.get $l1
                local.get $l3
                f32.store offset=12
                local.get $l2
                local.get $l1
                i32.const 12
                i32.add
                i32.const 4
                call $rm.rm_guest_write_bytes
                br_if $B1
                local.get $p0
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
    i32.const 270568
    i32.const 18
    call $rm.rm_log
    unreachable)

  (func $release (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    global.get $stack_pointer
    i32.const 48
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
                            local.get $p0
                            i32.const 1
                            call $rm.rm_call_arg
                            local.tee $l2
                            i32.eqz
                            br_if $B11
                            local.get $l2
                            local.get $l1
                            i32.const 36
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B9
                            local.get $l1
                            i32.load offset=36
                            i32.const 0
                            i32.load offset=342204
                            i32.const 24517096
                            i32.add
                            i32.ne
                            br_if $B11
                            local.get $l2
                            i32.const 4
                            i32.add
                            local.get $l1
                            i32.const 36
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B8
                            local.get $l1
                            i32.load offset=36
                            i32.const 52
                            i32.ne
                            br_if $B11
                            local.get $l2
                            i32.const 20
                            i32.add
                            local.get $l1
                            i32.const 36
                            i32.add
                            i32.const 2
                            call $rm.rm_guest_read_bytes
                            br_if $B7
                            local.get $l1
                            i32.load16_u offset=36
                            br_if $B11
                            local.get $l2
                            i32.const 16
                            i32.add
                            local.tee $l3
                            local.get $l1
                            i32.const 36
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l1
                            i32.load8_u offset=36
                            i32.const 4
                            i32.ne
                            br_if $B10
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
                        local.get $l2
                        i32.const 12
                        i32.add
                        local.get $l1
                        i32.const 36
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B5
                        local.get $l1
                        i32.load offset=36
                        local.set $l4
                        local.get $l2
                        i32.const 28
                        i32.add
                        local.get $l1
                        i32.const 36
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B4
                        local.get $l1
                        i32.load offset=36
                        local.set $l5
                        local.get $l2
                        i32.const 33
                        i32.add
                        local.get $l1
                        i32.const 36
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B3
                        block $B12
                          local.get $l1
                          i32.load8_u offset=36
                          i32.eqz
                          br_if $B12
                          local.get $l3
                          call $f66
                          br_if $B12
                          local.get $l2
                          i32.const 34
                          i32.add
                          local.tee $l6
                          call $f66
                          br_if $B12
                          block $B13
                            block $B14
                              local.get $l4
                              br_if $B14
                              i32.const 0
                              local.set $l7
                              br $B13
                            end
                            local.get $l4
                            i32.const 5060
                            i32.add
                            call $f65
                            local.set $l7
                          end
                          local.get $l2
                          i32.const 17
                          i32.add
                          local.tee $l8
                          call $f66
                          local.set $l9
                          local.get $l7
                          i32.eqz
                          br_if $B2
                          local.get $l7
                          i32.const 1236
                          i32.add
                          call $f66
                          i32.const 10
                          i32.ne
                          br_if $B2
                          local.get $l9
                          i32.const 3
                          i32.gt_u
                          br_if $B2
                          local.get $l9
                          local.get $l7
                          i32.const 856
                          i32.add
                          call $f95
                          local.tee $l2
                          local.get $l9
                          local.get $l2
                          i32.lt_s
                          select
                          local.tee $l2
                          i32.const 1
                          i32.lt_s
                          br_if $B2
                          local.get $l2
                          i32.const 1
                          i32.add
                          local.set $l3
                          local.get $l7
                          local.get $l2
                          i32.const 2
                          i32.shl
                          i32.add
                          i32.const 1216
                          i32.add
                          local.set $l2
                          block $B15
                            loop $L16
                              local.get $l2
                              call $f65
                              local.tee $l7
                              i32.const -21
                              i32.add
                              i32.const -20
                              i32.ge_u
                              br_if $B15
                              local.get $l2
                              i32.const -4
                              i32.add
                              local.set $l2
                              local.get $l3
                              i32.const -1
                              i32.add
                              local.tee $l3
                              i32.const 2
                              i32.lt_s
                              br_if $B2
                              br $L16
                            end
                          end
                          local.get $l8
                          local.get $l3
                          i32.const -2
                          i32.add
                          call $f129
                          local.get $l6
                          local.get $l7
                          call $f129
                          local.get $l1
                          local.get $l7
                          i32.store offset=20
                          local.get $l1
                          local.get $l9
                          i32.const 1
                          i32.add
                          i32.store offset=16
                          i32.const 272755
                          local.get $l1
                          i32.const 16
                          i32.add
                          call $f52
                        end
                        block $B17
                          block $B18
                            local.get $l4
                            call $f98
                            i32.eqz
                            br_if $B18
                            i32.const 347
                            call $f89
                            i32.eqz
                            br_if $B18
                            i32.const 0
                            i32.load offset=341956
                            call $f59
                            i32.const 255
                            i32.and
                            i32.const 10
                            i32.ne
                            br_if $B18
                            local.get $l5
                            i32.const 12
                            i32.lt_u
                            br_if $B17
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
                        i32.const 0
                        i32.load offset=342232
                        local.set $l2
                        i32.const 0
                        local.get $l1
                        i32.const 36
                        i32.add
                        i32.store offset=342232
                        local.get $l1
                        i32.const -1
                        i32.store offset=44
                        local.get $l1
                        local.get $l5
                        i32.store offset=40
                        local.get $l1
                        local.get $l4
                        i32.store offset=36
                        local.get $p0
                        call $rm.rm_call_next
                        local.set $p0
                        i32.const 0
                        local.get $l2
                        i32.store offset=342232
                        local.get $p0
                        br_if $B1
                        br $B0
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
        local.get $l1
        i32.const 0
        i32.store offset=4
        local.get $l1
        local.get $l9
        i32.const 1
        i32.add
        i32.store
        i32.const 272755
        local.get $l1
        call $f52
        local.get $p0
        i32.const 0
        call $f76
        br $B0
      end
      i32.const 2
      i32.const 270568
      i32.const 18
      call $rm.rm_log
      unreachable
    end
    local.get $l1
    i32.const 48
    i32.add
    global.set $stack_pointer)

  (func $coating (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    global.get $stack_pointer
    i32.const 80
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              i32.const 0
              i32.load offset=342232
              local.tee $l2
              i32.eqz
              br_if $B4
              local.get $p0
              i32.const 0
              call $rm.rm_call_arg
              local.get $l2
              i32.load
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 2
              call $rm.rm_call_arg
              local.get $l2
              i32.load offset=4
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 5
              call $rm.rm_call_arg
              i32.const 4
              i32.eq
              br_if $B4
              block $B5
                local.get $l2
                i32.load offset=8
                local.tee $l3
                i32.const -1
                i32.gt_s
                br_if $B5
                local.get $l2
                i32.const 0
                i32.store offset=8
                local.get $l2
                i32.load
                local.tee $l4
                local.get $l1
                i32.const 64
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B3
                local.get $l1
                i32.load offset=64
                local.tee $l5
                i32.const 440
                i32.add
                local.get $l1
                i32.const 64
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l1
                i64.const 8192
                i64.store offset=52 align=4
                local.get $l1
                local.get $l1
                i32.load offset=64
                local.tee $l3
                i32.store offset=48
                local.get $l1
                local.get $l4
                i32.store offset=44
                local.get $l3
                local.get $l1
                i32.const 44
                i32.add
                i32.const 4
                i32.const 0
                i32.const 0
                i32.const 0
                i32.const 0
                local.get $l1
                i32.const 60
                i32.add
                local.get $l1
                i32.const 76
                i32.add
                local.get $l1
                i32.const 64
                i32.add
                call $rm.rm_guest_call_fp
                i32.const 1
                i32.ne
                br_if $B1
                local.get $l1
                i32.load offset=60
                br_if $B4
                local.get $l1
                local.get $l4
                i32.store offset=32
                local.get $l4
                i32.const 11136
                i32.add
                call $f66
                local.set $l3
                local.get $l1
                i32.const 0
                i32.store offset=40
                local.get $l1
                local.get $l3
                i32.store offset=36
                i32.const 2654188
                local.get $l1
                i32.const 32
                i32.add
                i32.const 3
                call $f57
                local.tee $l6
                i32.eqz
                br_if $B4
                i32.const 254
                local.get $l2
                i32.load offset=4
                local.tee $l3
                i32.const 208
                i32.add
                local.get $l3
                i32.const 11
                i32.eq
                select
                local.tee $l7
                local.get $l6
                call $f67
                i32.ne
                br_if $B4
                local.get $l6
                i32.const 2
                i32.add
                local.tee $l8
                call $f67
                i32.const 2
                i32.lt_u
                br_if $B4
                i32.const 0
                local.set $l3
                local.get $l8
                call $f67
                local.set $l9
                local.get $l5
                i32.const 864
                i32.add
                call $f65
                local.set $l5
                local.get $l1
                i32.const 0
                i32.store offset=28
                local.get $l1
                i64.const 8589934591
                i64.store offset=20 align=4
                local.get $l1
                local.get $l4
                i32.store offset=12
                i32.const 0
                i32.load offset=342204
                local.set $l4
                local.get $l1
                local.get $l7
                i32.store offset=16
                local.get $l5
                local.get $l4
                i32.sub
                local.get $l1
                i32.const 12
                i32.add
                i32.const 5
                call $f57
                drop
                block $B6
                  local.get $l7
                  local.get $l6
                  call $f67
                  i32.ne
                  br_if $B6
                  local.get $l9
                  i32.const -1
                  i32.add
                  local.get $l8
                  call $f67
                  i32.eq
                  local.set $l3
                end
                local.get $l2
                local.get $l3
                i32.store offset=8
              end
              local.get $l3
              i32.eqz
              br_if $B4
              local.get $p0
              i32.const 2
              local.get $l2
              i32.load offset=4
              i32.const 256
              i32.add
              call $rm.rm_call_set_arg
              br_if $B0
            end
            local.get $l1
            i32.const 80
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
    i32.const 271942
    i32.const 38
    call $rm.rm_log
    unreachable)
