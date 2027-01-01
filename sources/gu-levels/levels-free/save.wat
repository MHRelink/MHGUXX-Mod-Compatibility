;; 等级制-允许免素材 · 道具箱、行囊和快照读写
  (func $load_box (type $t15) (param $p0 i32)
    (local $l1 i32)
    i32.const 0
    i32.load8_u offset=3231885
    local.set $l1
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $p0
    block $B0
      local.get $l1
      i32.eqz
      br_if $B0
      i32.const 0
      local.get $p0
      i32.store offset=3231888
      return
    end
    block $B1
      i32.const 0
      local.get $p0
      i32.const 0
      call $f220
      br_if $B1
      call $f221
    end)

  (func $f220 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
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
    global.get $stack_pointer
    i32.const 18448
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    i32.const 1
    local.set $l4
    block $B0
      i32.const 0
      i32.load offset=341100
      i32.const 0
      i32.lt_s
      br_if $B0
      i32.const 32
      i32.const 2300
      local.get $p0
      select
      local.set $l5
      i32.const 10000
      i32.const 0
      local.get $p0
      select
      local.tee $l6
      i32.const 2
      i32.shl
      i32.const 3231896
      i32.add
      local.set $l7
      block $B1
        i32.const 0
        i32.load8_u offset=1002322
        br_if $B1
        i32.const 0
        local.get $l5
        i32.sub
        local.set $l8
        local.get $l7
        local.set $l9
        i32.const 3
        local.set $l10
        block $B2
          block $B3
            block $B4
              block $B5
                loop $L6
                  local.get $l9
                  i32.load
                  br_if $B5
                  local.get $l9
                  i32.const 4
                  i32.add
                  i32.load
                  br_if $B4
                  local.get $l9
                  i32.const 8
                  i32.add
                  i32.load
                  br_if $B3
                  local.get $l9
                  i32.const 12
                  i32.add
                  i32.load
                  br_if $B2
                  local.get $l9
                  i32.const 16
                  i32.add
                  local.set $l9
                  local.get $l8
                  local.get $l10
                  i32.const 4
                  i32.add
                  local.tee $l10
                  i32.add
                  i32.const 3
                  i32.ne
                  br_if $L6
                  br $B0
                end
              end
              local.get $l10
              i32.const -3
              i32.add
              local.set $l10
              br $B2
            end
            local.get $l10
            i32.const -2
            i32.add
            local.set $l10
            br $B2
          end
          local.get $l10
          i32.const -1
          i32.add
          local.set $l10
        end
        local.get $l10
        local.get $l5
        i32.eq
        br_if $B0
      end
      block $B7
        local.get $p1
        br_if $B7
        i32.const 0
        local.set $l4
        i32.const 0
        i32.const 267127
        i32.store offset=3273952
        br $B0
      end
      i32.const 0
      local.set $l9
      local.get $l3
      i32.const 16
      i32.add
      i32.const 0
      i32.const 9200
      memory.fill
      local.get $l5
      i32.const 2
      i32.shl
      local.tee $l8
      local.set $l10
      block $B8
        block $B9
          block $B10
            block $B11
              loop $L12
                local.get $p1
                local.get $l9
                i32.add
                i32.const 26
                i32.add
                local.get $l3
                i32.const 9216
                i32.add
                local.get $l9
                i32.add
                local.get $l10
                i32.const 4096
                local.get $l10
                i32.const 4096
                i32.lt_s
                select
                call $rm.rm_guest_read_bytes
                br_if $B11
                local.get $l10
                i32.const -4096
                i32.add
                local.set $l10
                local.get $l9
                i32.const 4096
                i32.add
                local.tee $l9
                local.get $l8
                i32.lt_u
                br_if $L12
              end
              block $B13
                i32.const 0
                i32.load8_u offset=1002322
                i32.eqz
                br_if $B13
                local.get $l3
                i32.const 9216
                i32.add
                local.set $l9
                local.get $l7
                local.set $l10
                local.get $l5
                local.set $l4
                loop $L14
                  block $B15
                    local.get $l9
                    i32.load
                    local.tee $l11
                    i32.const 65535
                    i32.and
                    local.tee $l12
                    i32.const 16235
                    i32.gt_u
                    br_if $B15
                    local.get $l12
                    i32.const 2
                    i32.shl
                    i32.load offset=341440
                    i32.eqz
                    br_if $B15
                    block $B16
                      local.get $p2
                      i32.eqz
                      br_if $B16
                      local.get $l10
                      local.get $l11
                      i32.store
                    end
                    local.get $l9
                    i32.const 0
                    i32.store
                  end
                  local.get $l9
                  i32.const 4
                  i32.add
                  local.set $l9
                  local.get $l10
                  i32.const 4
                  i32.add
                  local.set $l10
                  local.get $l4
                  i32.const -1
                  i32.add
                  local.tee $l4
                  br_if $L14
                end
              end
              i32.const 1
              local.set $l4
              local.get $p2
              br_if $B0
              local.get $l6
              i32.const 2
              i32.shl
              i32.const 3231896
              i32.add
              local.set $l6
              i32.const 0
              local.set $l12
              i32.const 0
              local.set $l11
              loop $L17
                block $B18
                  local.get $l7
                  local.get $l12
                  i32.const 2
                  i32.shl
                  local.tee $l9
                  i32.add
                  i32.load
                  local.tee $p2
                  i32.eqz
                  br_if $B18
                  block $B19
                    block $B20
                      local.get $l3
                      i32.const 9216
                      i32.add
                      local.get $l9
                      i32.add
                      i32.load
                      br_if $B20
                      local.get $l12
                      local.set $l4
                      br $B19
                    end
                    block $B21
                      block $B22
                        local.get $l11
                        local.get $l5
                        i32.ge_s
                        br_if $B22
                        local.get $l6
                        local.get $l11
                        i32.const 2
                        i32.shl
                        local.tee $l10
                        i32.add
                        local.set $l9
                        local.get $l3
                        i32.const 9216
                        i32.add
                        local.get $l10
                        i32.add
                        local.set $l10
                        local.get $l11
                        local.set $l4
                        loop $L23
                          block $B24
                            local.get $l9
                            i32.load
                            br_if $B24
                            local.get $l10
                            i32.load
                            i32.eqz
                            br_if $B21
                          end
                          local.get $l10
                          i32.const 4
                          i32.add
                          local.set $l10
                          local.get $l9
                          i32.const 4
                          i32.add
                          local.set $l9
                          local.get $l5
                          local.get $l4
                          i32.const 1
                          i32.add
                          local.tee $l4
                          i32.ne
                          br_if $L23
                        end
                      end
                      i32.const 0
                      local.set $l4
                      i32.const 0
                      i32.const 269219
                      i32.store offset=3273952
                      br $B0
                    end
                    local.get $l4
                    i32.const 1
                    i32.add
                    local.set $l11
                  end
                  local.get $l3
                  i32.const 16
                  i32.add
                  local.get $l4
                  i32.const 2
                  i32.shl
                  i32.add
                  local.get $p2
                  i32.store
                end
                local.get $l12
                i32.const 1
                i32.add
                local.tee $l12
                local.get $l5
                i32.ne
                br_if $L17
              end
              local.get $l5
              i32.const 2
              i32.shl
              local.set $l10
              i32.const 0
              local.set $l9
              loop $L25
                block $B26
                  local.get $l3
                  i32.const 9216
                  i32.add
                  local.get $l9
                  i32.add
                  i32.load
                  br_if $B26
                  local.get $l3
                  local.get $l3
                  i32.const 16
                  i32.add
                  local.get $l9
                  i32.add
                  i32.load
                  local.tee $l4
                  i32.store offset=18432
                  local.get $p1
                  local.get $l9
                  i32.add
                  i32.const 26
                  i32.add
                  local.get $l3
                  i32.const 18432
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_write_bytes
                  br_if $B10
                  local.get $l4
                  i32.const 65535
                  i32.and
                  local.tee $l4
                  i32.eqz
                  br_if $B26
                  block $B27
                    i32.const 0
                    i32.load8_u offset=1002322
                    i32.eqz
                    br_if $B27
                    i32.const 0
                    i32.load offset=341356
                    i32.const 25527208
                    i32.add
                    local.get $l3
                    i32.const 18432
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B9
                    local.get $l3
                    local.get $l4
                    i32.store offset=12
                    local.get $l3
                    local.get $l3
                    i32.load offset=18432
                    i32.store offset=8
                    i32.const 0
                    i32.load offset=341356
                    i32.const 1655764
                    i32.add
                    local.get $l3
                    i32.const 8
                    i32.add
                    i32.const 2
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    i32.const 0
                    local.get $l3
                    i32.const 18428
                    i32.add
                    local.get $l3
                    i32.const 18444
                    i32.add
                    local.get $l3
                    i32.const 18432
                    i32.add
                    call $rm.rm_guest_call_fp
                    i32.const 1
                    i32.eq
                    br_if $B26
                    i32.const 2
                    i32.const 272085
                    i32.const 43
                    call $rm.rm_log
                    unreachable
                  end
                  local.get $l4
                  i32.const 1
                  i32.store8 offset=657440
                end
                local.get $l10
                local.get $l9
                i32.const 4
                i32.add
                local.tee $l9
                i32.eq
                br_if $B8
                br $L25
              end
            end
            i32.const 2
            i32.const 272129
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272177
          i32.const 49
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      block $B28
        local.get $p0
        br_if $B28
        i32.const 0
        i32.load8_u offset=1002322
        i32.const 1
        i32.and
        i32.eqz
        br_if $B28
        local.get $p1
        local.get $l7
        call $f225
        local.set $l4
        br $B0
      end
      block $B29
        local.get $l8
        i32.eqz
        br_if $B29
        local.get $l7
        local.get $l3
        i32.const 16
        i32.add
        local.get $l8
        memory.copy
      end
      i32.const 1
      local.set $l4
    end
    local.get $l3
    i32.const 18448
    i32.add
    global.set $stack_pointer
    local.get $l4)

  (func $f221 (type $t16)
    (local $l0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 208
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    i32.const 0
    local.set $l1
    i32.const 0
    i32.const -1
    i32.store offset=341100
    i32.const 0
    i32.const 0
    i32.store8 offset=3317442
    i32.const 0
    i32.const 0
    i32.store8 offset=3231885
    i32.const 0
    i32.const 0
    i32.store offset=341128
    i32.const 0
    i32.const 0
    i32.store offset=3108164
    i32.const 1001920
    call $f54
    i32.const 1001992
    call $f54
    i32.const 0
    i32.const 0
    i32.store offset=1001912
    block $B0
      i32.const 0
      i32.load offset=3231872
      local.tee $l2
      i32.const 1
      i32.lt_s
      br_if $B0
      local.get $l2
      call $rm.rm_ui_panel_remove
      drop
    end
    i32.const 0
    i32.const -1
    i32.store offset=1001908
    i32.const 0
    i32.const 0
    i32.store offset=3231872
    i32.const 1001748
    i32.const 0
    i32.const 160
    memory.fill
    i32.const 0
    i32.const 0
    i32.store offset=1001744
    i32.const 999312
    i32.const 0
    i32.const 2432
    memory.fill
    i32.const 0
    i32.const -1
    i32.store offset=999416
    i32.const 0
    i32.const -2
    i32.store offset=999376
    i32.const 0
    i64.const -4571364728013586432
    i64.store offset=999360
    i32.const 0
    i64.const -4571364728013586432
    i64.store offset=999352
    i32.const 0
    i64.const 0
    i64.store offset=3231760 align=4
    i32.const 0
    i64.const 0
    i64.store offset=3231752 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002072 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002080 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002088 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002096 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002104 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002112 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002120 align=4
    i32.const 0
    i64.const 0
    i64.store offset=1002128 align=4
    i32.const 0
    i32.const 0
    i32.store offset=3231740
    i32.const 0
    i32.const 0
    i32.store8 offset=997380
    i32.const 0
    i32.const 0
    i32.store offset=997384
    i32.const 0
    i32.const 0
    i32.store offset=1002308
    i32.const 0
    i32.const 0
    i32.store offset=1002304
    i32.const 0
    i32.const 0
    i32.store8 offset=1002144
    local.get $l0
    i32.const 0
    i32.load offset=3273952
    local.tee $l2
    i32.const 268422
    local.get $l2
    select
    i32.store
    local.get $l0
    i32.const 16
    i32.add
    i32.const 180
    i32.const 274138
    local.get $l0
    call $f51
    drop
    loop $L1
      local.get $l0
      i32.const 16
      i32.add
      local.get $l1
      i32.add
      local.set $l2
      local.get $l1
      i32.const 1
      i32.add
      local.tee $l3
      local.set $l1
      local.get $l2
      i32.load8_u
      br_if $L1
    end
    i32.const 2
    local.get $l0
    i32.const 16
    i32.add
    local.get $l3
    i32.const -1
    i32.add
    call $rm.rm_log
    i32.const 0
    local.set $l1
    block $B2
      block $B3
        i32.const 0
        i32.load8_u offset=3490688
        i32.eqz
        br_if $B3
        i32.const 3490688
        local.set $l3
        br $B2
      end
      block $B4
        local.get $l0
        i32.load8_u offset=16
        local.tee $l4
        i32.eqz
        br_if $B4
        local.get $l0
        i32.const 16
        i32.add
        local.set $l2
        loop $L5
          local.get $l2
          local.set $l5
          i32.const 0
          local.set $l2
          i32.const 114
          local.set $l6
          block $B6
            loop $L7
              local.get $l5
              local.get $l2
              i32.add
              local.tee $l3
              i32.load8_u
              local.get $l6
              i32.const 255
              i32.and
              i32.ne
              br_if $B6
              local.get $l3
              i32.const 1
              i32.add
              i32.load8_u
              local.get $l2
              i32.const 271230
              i32.add
              i32.load8_u
              i32.ne
              br_if $B6
              local.get $l3
              i32.const 2
              i32.add
              i32.load8_u
              local.get $l2
              i32.const 271231
              i32.add
              i32.load8_u
              i32.ne
              br_if $B6
              block $B8
                local.get $l2
                i32.const 20
                i32.ne
                br_if $B8
                i32.const 266360
                local.set $l3
                br $B2
              end
              local.get $l3
              i32.const 3
              i32.add
              i32.load8_u
              local.get $l2
              i32.const 271232
              i32.add
              i32.load8_u
              i32.ne
              br_if $B6
              local.get $l2
              i32.const 271233
              i32.add
              i32.load8_u
              local.set $l6
              local.get $l2
              i32.const 4
              i32.add
              local.set $l2
              br $L7
            end
          end
          local.get $l5
          i32.const 1
          i32.add
          local.set $l2
          local.get $l5
          i32.load8_u offset=1
          br_if $L5
        end
        local.get $l0
        i32.const 16
        i32.add
        local.set $l3
        local.get $l4
        local.set $l2
        loop $L9
          local.get $l2
          i32.const 255
          i32.and
          local.set $l6
          local.get $l3
          local.tee $l5
          i32.const 1
          i32.add
          local.tee $l3
          i32.load8_u
          local.set $l2
          block $B10
            local.get $l6
            i32.const 101
            i32.ne
            br_if $B10
            local.get $l2
            i32.const 255
            i32.and
            i32.const 120
            i32.ne
            br_if $B10
            i32.const 120
            local.set $l2
            local.get $l5
            i32.const 2
            i32.add
            i32.load8_u
            i32.const 105
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 3
            i32.add
            i32.load8_u
            i32.const 115
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 4
            i32.add
            i32.load8_u
            i32.const 116
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 5
            i32.add
            i32.load8_u
            i32.const 105
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 6
            i32.add
            i32.load8_u
            i32.const 110
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 7
            i32.add
            i32.load8_u
            i32.const 103
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 8
            i32.add
            i32.load8_u
            i32.const 32
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 9
            i32.add
            i32.load8_u
            i32.const 82
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 10
            i32.add
            i32.load8_u
            i32.const 77
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 11
            i32.add
            i32.load8_u
            i32.const 32
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 12
            i32.add
            i32.load8_u
            i32.const 115
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 13
            i32.add
            i32.load8_u
            i32.const 116
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 14
            i32.add
            i32.load8_u
            i32.const 111
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 15
            i32.add
            i32.load8_u
            i32.const 99
            i32.ne
            br_if $B10
            local.get $l5
            i32.const 16
            i32.add
            i32.load8_u
            i32.const 107
            i32.ne
            br_if $B10
            i32.const 265124
            local.set $l3
            br $B2
          end
          local.get $l2
          i32.const 255
          i32.and
          br_if $L9
        end
        local.get $l0
        i32.const 16
        i32.add
        local.set $l2
        loop $L11
          local.get $l4
          i32.const 255
          i32.and
          local.set $l3
          local.get $l2
          local.tee $l6
          i32.const 1
          i32.add
          local.tee $l2
          i32.load8_u
          local.set $l4
          block $B12
            local.get $l3
            i32.const 101
            i32.ne
            br_if $B12
            local.get $l4
            i32.const 255
            i32.and
            i32.const 120
            i32.ne
            br_if $B12
            i32.const 120
            local.set $l4
            local.get $l6
            i32.const 2
            i32.add
            i32.load8_u
            i32.const 105
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 3
            i32.add
            i32.load8_u
            i32.const 115
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 4
            i32.add
            i32.load8_u
            i32.const 116
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 5
            i32.add
            i32.load8_u
            i32.const 105
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 6
            i32.add
            i32.load8_u
            i32.const 110
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 7
            i32.add
            i32.load8_u
            i32.const 103
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 8
            i32.add
            i32.load8_u
            i32.const 32
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 9
            i32.add
            i32.load8_u
            i32.const 83
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 10
            i32.add
            i32.load8_u
            i32.const 68
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 11
            i32.add
            i32.load8_u
            i32.const 75
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 12
            i32.add
            i32.load8_u
            i32.const 32
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 13
            i32.add
            i32.load8_u
            i32.const 115
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 14
            i32.add
            i32.load8_u
            i32.const 116
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 15
            i32.add
            i32.load8_u
            i32.const 111
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 16
            i32.add
            i32.load8_u
            i32.const 99
            i32.ne
            br_if $B12
            local.get $l6
            i32.const 17
            i32.add
            i32.load8_u
            i32.const 107
            i32.ne
            br_if $B12
            i32.const 265124
            local.set $l3
            br $B2
          end
          local.get $l4
          i32.const 255
          i32.and
          br_if $L11
        end
      end
      block $B13
        local.get $l0
        i32.const 16
        i32.add
        i32.const 269351
        call $f233
        i32.eqz
        br_if $B13
        i32.const 266264
        local.set $l3
        br $B2
      end
      block $B14
        local.get $l0
        i32.const 16
        i32.add
        i32.const 267504
        call $f233
        i32.eqz
        br_if $B14
        i32.const 266146
        local.set $l3
        br $B2
      end
      block $B15
        local.get $l0
        i32.const 16
        i32.add
        i32.const 267597
        call $f233
        i32.eqz
        br_if $B15
        i32.const 265854
        local.set $l3
        br $B2
      end
      block $B16
        i32.const 0
        i32.load offset=3273952
        i32.const 308960
        i32.ne
        br_if $B16
        i32.const 264875
        local.set $l3
        br $B2
      end
      block $B17
        local.get $l0
        i32.const 16
        i32.add
        i32.const 270557
        call $f233
        i32.eqz
        br_if $B17
        i32.const 265694
        local.set $l3
        br $B2
      end
      block $B18
        local.get $l0
        i32.const 16
        i32.add
        i32.const 267630
        call $f233
        i32.eqz
        br_if $B18
        i32.const 265933
        local.set $l3
        br $B2
      end
      block $B19
        local.get $l0
        i32.const 16
        i32.add
        i32.const 267127
        call $f233
        i32.eqz
        br_if $B19
        i32.const 265770
        local.set $l3
        br $B2
      end
      block $B20
        local.get $l0
        i32.const 16
        i32.add
        i32.const 269318
        call $f233
        i32.eqz
        br_if $B20
        i32.const 264963
        local.set $l3
        br $B2
      end
      i32.const 265360
      local.set $l3
      local.get $l0
      i32.const 16
      i32.add
      i32.const 274213
      call $f233
      br_if $B2
      local.get $l0
      i32.const 16
      i32.add
      i32.const 268458
      call $f233
      br_if $B2
      block $B21
        local.get $l0
        i32.const 16
        i32.add
        i32.const 268099
        call $f233
        i32.eqz
        br_if $B21
        i32.const 266766
        local.set $l3
        br $B2
      end
      block $B22
        local.get $l0
        i32.const 16
        i32.add
        i32.const 267420
        call $f233
        i32.eqz
        br_if $B22
        i32.const 266848
        local.set $l3
        br $B2
      end
      i32.const 265615
      local.set $l3
      local.get $l0
      i32.const 16
      i32.add
      i32.const 268938
      call $f233
      br_if $B2
      local.get $l0
      i32.const 16
      i32.add
      i32.const 269589
      call $f233
      br_if $B2
      block $B23
        local.get $l0
        i32.const 16
        i32.add
        i32.const 267211
        call $f233
        i32.eqz
        br_if $B23
        i32.const 266687
        local.set $l3
        br $B2
      end
      block $B24
        local.get $l0
        i32.const 16
        i32.add
        i32.const 267644
        call $f233
        i32.eqz
        br_if $B24
        i32.const 264714
        local.set $l3
        br $B2
      end
      i32.const 264802
      local.set $l3
      local.get $l0
      i32.const 16
      i32.add
      i32.const 269838
      call $f233
      br_if $B2
      local.get $l0
      i32.const 16
      i32.add
      i32.const 268970
      call $f233
      br_if $B2
      local.get $l0
      i32.const 16
      i32.add
      i32.const 269807
      call $f233
      br_if $B2
      block $B25
        local.get $l0
        i32.const 16
        i32.add
        i32.const 274217
        call $f233
        i32.eqz
        br_if $B25
        i32.const 266012
        local.set $l3
        br $B2
      end
      i32.const 265551
      local.set $l3
      local.get $l0
      i32.const 16
      i32.add
      i32.const 269860
      call $f233
      br_if $B2
      local.get $l0
      i32.const 16
      i32.add
      i32.const 269875
      call $f233
      br_if $B2
      i32.const 265039
      local.set $l3
      local.get $l0
      i32.const 16
      i32.add
      i32.const 267201
      call $f233
      br_if $B2
      local.get $l0
      i32.const 16
      i32.add
      i32.const 269514
      call $f233
      br_if $B2
      i32.const 265039
      i32.const 266444
      local.get $l0
      i32.const 16
      i32.add
      i32.const 269201
      call $f233
      select
      local.set $l3
    end
    loop $L26
      local.get $l3
      local.get $l1
      i32.add
      local.set $l2
      local.get $l1
      i32.const 1
      i32.add
      local.tee $l6
      local.set $l1
      local.get $l2
      i32.load8_u
      br_if $L26
    end
    i32.const 268222
    i32.const 19
    local.get $l3
    local.get $l6
    i32.const -1
    i32.add
    call $rm.rm_notify
    i32.const 0
    i32.const 0
    i32.store8 offset=3490688
    i32.const 0
    i32.const 0
    i32.store offset=3273952
    local.get $l0
    i32.const 208
    i32.add
    global.set $stack_pointer)

  (func $load_bag (type $t15) (param $p0 i32)
    (local $l1 i32)
    i32.const 0
    i32.load8_u offset=3231885
    local.set $l1
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $p0
    block $B0
      local.get $l1
      i32.eqz
      br_if $B0
      i32.const 0
      local.get $p0
      i32.store offset=3231892
      return
    end
    block $B1
      i32.const 1
      local.get $p0
      i32.const 0
      call $f220
      br_if $B1
      call $f221
    end)

  (func $save_box (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 0
    call $f224)

  (func $f224 (type $t17) (param $p0 i32) (param $p1 i32)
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
    (local $l14 i32)
    global.get $stack_pointer
    i32.const 9248
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    i32.const 0
    local.set $l3
    block $B0
      block $B1
        block $B2
          i32.const 0
          i32.load8_u offset=1002322
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=341100
          i32.const -1
          i32.gt_s
          br_if $B2
          local.get $p0
          call $rm.rm_call_next
          i32.eqz
          br_if $B1
          i32.const 2
          i32.const 272227
          i32.const 31
          call $rm.rm_log
          unreachable
        end
        i32.const 10000
        i32.const 0
        local.get $p1
        select
        local.tee $l4
        i32.const 2
        i32.shl
        i32.const 3273956
        i32.add
        local.set $l5
        local.get $p0
        i32.const 0
        call $rm.rm_call_arg
        local.set $l6
        i32.const 32
        i32.const 2300
        local.get $p1
        select
        local.tee $l7
        i32.const 2
        i32.shl
        local.tee $l8
        local.set $l9
        block $B3
          block $B4
            block $B5
              block $B6
                block $B7
                  block $B8
                    block $B9
                      loop $L10
                        local.get $l6
                        local.get $l3
                        i32.add
                        i32.const 26
                        i32.add
                        local.get $l2
                        local.get $l3
                        i32.add
                        local.get $l9
                        i32.const 4096
                        local.get $l9
                        i32.const 4096
                        i32.lt_s
                        select
                        call $rm.rm_guest_read_bytes
                        br_if $B9
                        local.get $l9
                        i32.const -4096
                        i32.add
                        local.set $l9
                        local.get $l3
                        i32.const 4096
                        i32.add
                        local.tee $l3
                        local.get $l8
                        i32.lt_u
                        br_if $L10
                      end
                      i32.const 0
                      local.set $l3
                      block $B11
                        i32.const 128
                        i32.const 40000
                        i32.const 9200
                        i32.const 0
                        i32.load8_u offset=1002322
                        local.tee $l10
                        select
                        local.get $p1
                        select
                        local.tee $l9
                        i32.eqz
                        br_if $B11
                        local.get $l5
                        i32.const 0
                        local.get $l9
                        memory.fill
                      end
                      local.get $l10
                      local.set $l9
                      loop $L12
                        local.get $l2
                        local.get $l3
                        i32.add
                        i32.load
                        local.tee $l11
                        i32.const 65535
                        i32.and
                        local.set $l12
                        block $B13
                          block $B14
                            block $B15
                              local.get $l9
                              i32.const 1
                              i32.and
                              i32.eqz
                              br_if $B15
                              block $B16
                                local.get $l12
                                i32.const 16235
                                i32.le_u
                                br_if $B16
                                i32.const 1
                                local.set $l9
                                br $B13
                              end
                              i32.const 1
                              local.set $l9
                              local.get $l12
                              i32.const 2
                              i32.shl
                              i32.load offset=341440
                              br_if $B14
                              br $B13
                            end
                            i32.const 0
                            local.set $l9
                            local.get $l12
                            i32.const 2991
                            i32.lt_u
                            br_if $B13
                          end
                          local.get $l5
                          local.get $l3
                          i32.add
                          local.get $l11
                          i32.store
                          local.get $l2
                          i32.const 0
                          i32.store offset=9208
                          local.get $l6
                          local.get $l3
                          i32.add
                          i32.const 26
                          i32.add
                          local.get $l2
                          i32.const 9208
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_write_bytes
                          br_if $B8
                          i32.const 0
                          i32.load8_u offset=1002322
                          local.tee $l10
                          local.set $l9
                        end
                        local.get $l8
                        local.get $l3
                        i32.const 4
                        i32.add
                        local.tee $l3
                        i32.ne
                        br_if $L12
                      end
                      block $B17
                        local.get $p1
                        i32.eqz
                        local.get $l10
                        i32.and
                        local.tee $l13
                        i32.eqz
                        br_if $B17
                        local.get $l4
                        i32.const 2
                        i32.shl
                        i32.const 3273956
                        i32.add
                        local.set $l14
                        i32.const 2300
                        local.set $l12
                        i32.const 0
                        local.set $l10
                        loop $L18
                          block $B19
                            local.get $l10
                            i32.const 1
                            i32.shl
                            i32.load16_u offset=3316016
                            local.tee $l11
                            i32.const 16235
                            i32.gt_u
                            br_if $B19
                            local.get $l11
                            i32.const 2
                            i32.shl
                            i32.load offset=341440
                            i32.eqz
                            br_if $B19
                            local.get $l2
                            local.get $l11
                            i32.store offset=9224
                            local.get $l2
                            local.get $l6
                            i32.store offset=9220
                            i32.const 0
                            i32.load offset=341356
                            i32.const 1675336
                            i32.add
                            local.get $l2
                            i32.const 9220
                            i32.add
                            i32.const 2
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            local.get $l2
                            i32.const 9228
                            i32.add
                            local.get $l2
                            i32.const 9244
                            i32.add
                            local.get $l2
                            i32.const 9232
                            i32.add
                            call $rm.rm_guest_call_fp
                            i32.const 1
                            i32.ne
                            br_if $B7
                            local.get $l2
                            i32.load offset=9228
                            local.tee $l3
                            i32.eqz
                            br_if $B19
                            block $B20
                              local.get $l3
                              i32.const 10000
                              local.get $l12
                              i32.sub
                              i32.const 9999
                              i32.mul
                              i32.le_u
                              br_if $B20
                              i32.const 269425
                              local.set $l3
                              br $B4
                            end
                            local.get $l2
                            local.get $l3
                            i32.store offset=9216
                            local.get $l2
                            local.get $l11
                            i32.store offset=9212
                            local.get $l2
                            local.get $l6
                            i32.store offset=9208
                            i32.const 0
                            i32.load offset=341356
                            i32.const 1676724
                            i32.add
                            local.get $l2
                            i32.const 9208
                            i32.add
                            i32.const 3
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            local.get $l2
                            i32.const 9228
                            i32.add
                            local.get $l2
                            i32.const 9244
                            i32.add
                            local.get $l2
                            i32.const 9232
                            i32.add
                            call $rm.rm_guest_call_fp
                            i32.const 1
                            i32.ne
                            br_if $B6
                            local.get $l2
                            local.get $l11
                            i32.store offset=9204
                            local.get $l2
                            local.get $l6
                            i32.store offset=9200
                            i32.const 0
                            i32.load offset=341356
                            i32.const 1675336
                            i32.add
                            local.get $l2
                            i32.const 9200
                            i32.add
                            i32.const 2
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            local.get $l2
                            i32.const 9228
                            i32.add
                            local.get $l2
                            i32.const 9244
                            i32.add
                            local.get $l2
                            i32.const 9232
                            i32.add
                            call $rm.rm_guest_call_fp
                            i32.const 1
                            i32.ne
                            br_if $B5
                            block $B21
                              local.get $l3
                              local.get $l2
                              i32.load offset=9228
                              local.tee $l4
                              i32.ge_u
                              br_if $B21
                              i32.const 267811
                              local.set $l3
                              br $B4
                            end
                            block $B22
                              local.get $l3
                              local.get $l4
                              i32.sub
                              local.tee $l3
                              i32.eqz
                              br_if $B22
                              local.get $l14
                              local.get $l12
                              i32.const 2
                              i32.shl
                              i32.add
                              local.set $l9
                              loop $L23
                                local.get $l9
                                local.get $l3
                                i32.const 9999
                                local.get $l3
                                i32.const 9999
                                i32.lt_s
                                select
                                local.tee $l8
                                i32.const 16
                                i32.shl
                                local.get $l11
                                i32.or
                                i32.store
                                local.get $l9
                                i32.const 4
                                i32.add
                                local.set $l9
                                local.get $l12
                                i32.const 1
                                i32.add
                                local.set $l12
                                local.get $l3
                                local.get $l8
                                i32.sub
                                local.tee $l3
                                br_if $L23
                              end
                            end
                            local.get $l4
                            i32.eqz
                            br_if $B19
                            i32.const 269138
                            local.set $l3
                            br $B4
                          end
                          local.get $l10
                          i32.const 1
                          i32.add
                          local.tee $l10
                          i32.const 713
                          i32.ne
                          br_if $L18
                        end
                      end
                      i32.const 1
                      local.set $l8
                      local.get $p0
                      call $rm.rm_call_next
                      local.set $l11
                      br $B3
                    end
                    i32.const 2
                    i32.const 272129
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272177
                  i32.const 49
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272085
                i32.const 43
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272085
              i32.const 43
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272085
            i32.const 43
            call $rm.rm_log
            unreachable
          end
          i32.const 0
          local.set $l8
          i32.const 0
          local.get $l3
          i32.store offset=3273952
          local.get $p0
          i32.const 0
          call $rm.rm_call_skip
          local.set $l11
        end
        local.get $l7
        i32.const 2
        i32.shl
        local.set $l12
        i32.const 0
        local.set $l3
        loop $L24
          block $B25
            local.get $l5
            local.get $l3
            i32.add
            i32.load
            local.tee $l9
            i32.eqz
            br_if $B25
            local.get $l2
            local.get $l9
            i32.store offset=9208
            local.get $l6
            local.get $l3
            i32.add
            i32.const 26
            i32.add
            local.get $l2
            i32.const 9208
            i32.add
            i32.const 4
            call $rm.rm_guest_write_bytes
            br_if $B0
          end
          local.get $l12
          local.get $l3
          i32.const 4
          i32.add
          local.tee $l3
          i32.ne
          br_if $L24
        end
        block $B26
          local.get $l13
          i32.eqz
          br_if $B26
          local.get $l8
          local.get $l6
          local.get $l5
          call $f225
          i32.and
          local.set $l8
        end
        block $B27
          local.get $l11
          i32.eqz
          br_if $B27
          local.get $l8
          i32.eqz
          br_if $B27
          i32.const 0
          i32.const 270521
          i32.store offset=3273952
          call $f221
          br $B1
        end
        block $B28
          block $B29
            local.get $l11
            br_if $B29
            local.get $l8
            i32.const 1
            i32.xor
            i32.eqz
            br_if $B28
          end
          call $f221
          br $B1
        end
        i32.const 0
        i32.load offset=341100
        i32.const 0
        i32.lt_s
        br_if $B1
        local.get $p1
        i32.const 1
        i32.store8 offset=3316012
      end
      local.get $l2
      i32.const 9248
      i32.add
      global.set $stack_pointer
      return
    end
    i32.const 2
    i32.const 272177
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f225 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    local.get $p1
    i32.const 9200
    i32.add
    local.set $l3
    i32.const 0
    local.set $p1
    block $B0
      block $B1
        block $B2
          block $B3
            loop $L4
              block $B5
                local.get $l3
                local.get $p1
                i32.add
                i32.load
                local.tee $l4
                i32.eqz
                br_if $B5
                local.get $l2
                local.get $p0
                i32.store offset=36
                local.get $l2
                local.get $l4
                i32.const 65535
                i32.and
                local.tee $l5
                i32.store offset=40
                i32.const 0
                i32.load offset=341356
                i32.const 1675336
                i32.add
                local.get $l2
                i32.const 36
                i32.add
                i32.const 2
                i32.const 0
                i32.const 0
                i32.const 0
                i32.const 0
                local.get $l2
                i32.const 44
                i32.add
                local.get $l2
                i32.const 60
                i32.add
                local.get $l2
                i32.const 48
                i32.add
                call $rm.rm_guest_call_fp
                i32.const 1
                i32.ne
                br_if $B2
                local.get $l2
                i32.const 0
                i32.store offset=32
                local.get $l2
                local.get $l4
                i32.const 16
                i32.shr_u
                local.tee $l4
                i32.store offset=28
                local.get $l2
                local.get $l5
                i32.store offset=24
                local.get $l2
                local.get $p0
                i32.store offset=20
                local.get $l2
                i32.load offset=44
                local.set $l6
                i32.const 0
                i32.load offset=341356
                i32.const 1675484
                i32.add
                local.get $l2
                i32.const 20
                i32.add
                i32.const 4
                i32.const 0
                i32.const 0
                i32.const 0
                i32.const 0
                local.get $l2
                i32.const 44
                i32.add
                local.get $l2
                i32.const 60
                i32.add
                local.get $l2
                i32.const 48
                i32.add
                call $rm.rm_guest_call_fp
                i32.const 1
                i32.ne
                br_if $B1
                block $B6
                  local.get $l2
                  i32.load offset=44
                  i32.const 1
                  i32.gt_u
                  br_if $B6
                  local.get $l2
                  local.get $l5
                  i32.store offset=16
                  local.get $l2
                  local.get $p0
                  i32.store offset=12
                  i32.const 0
                  i32.load offset=341356
                  i32.const 1675336
                  i32.add
                  local.get $l2
                  i32.const 12
                  i32.add
                  i32.const 2
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  local.get $l2
                  i32.const 44
                  i32.add
                  local.get $l2
                  i32.const 60
                  i32.add
                  local.get $l2
                  i32.const 48
                  i32.add
                  call $rm.rm_guest_call_fp
                  i32.const 1
                  i32.ne
                  br_if $B0
                  local.get $l2
                  i32.load offset=44
                  local.get $l6
                  local.get $l4
                  i32.add
                  i32.eq
                  br_if $B5
                end
                i32.const 0
                local.set $p1
                i32.const 0
                i32.const 269454
                i32.store offset=3273952
                br $B3
              end
              local.get $p1
              i32.const 4
              i32.add
              local.tee $p1
              i32.const 30800
              i32.ne
              br_if $L4
            end
            i32.const 1
            local.set $p1
          end
          local.get $l2
          i32.const 64
          i32.add
          global.set $stack_pointer
          local.get $p1
          return
        end
        i32.const 2
        i32.const 272085
        i32.const 43
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272085
      i32.const 43
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272085
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $save_bag (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 1
    call $f224)

  (func $save_state (type $t15) (param $p0 i32)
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
    global.get $stack_pointer
    i32.const 9360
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
                                local.get $p0
                                i32.const 0
                                call $rm.rm_call_arg
                                local.tee $l2
                                i32.const 56
                                i32.add
                                local.get $l1
                                i32.const 144
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B13
                                local.get $l1
                                i32.load offset=144
                                local.set $l3
                                local.get $l2
                                i32.const 60
                                i32.add
                                local.tee $l4
                                local.get $l1
                                i32.const 144
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B12
                                local.get $l1
                                i32.load offset=144
                                local.set $l5
                                i32.const 0
                                local.set $l6
                                local.get $l1
                                i32.const 0
                                i32.store offset=108
                                block $B14
                                  local.get $l3
                                  i32.const 5
                                  i32.gt_u
                                  br_if $B14
                                  i32.const 1
                                  local.get $l3
                                  i32.shl
                                  i32.const 50
                                  i32.and
                                  i32.eqz
                                  br_if $B14
                                  local.get $l5
                                  i32.const 14
                                  i32.eq
                                  local.set $l6
                                end
                                block $B15
                                  local.get $l6
                                  local.get $l3
                                  i32.eqz
                                  local.get $l5
                                  i32.const 7
                                  i32.lt_u
                                  i32.and
                                  local.tee $l7
                                  i32.or
                                  local.tee $l8
                                  i32.const 1
                                  i32.ne
                                  br_if $B15
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=3108164
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=341128
                                  i32.const 1001920
                                  call $f54
                                  i32.const 1001992
                                  call $f54
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=1001912
                                  block $B16
                                    i32.const 0
                                    i32.load offset=3231872
                                    local.tee $l9
                                    i32.const 1
                                    i32.lt_s
                                    br_if $B16
                                    local.get $l9
                                    call $rm.rm_ui_panel_remove
                                    drop
                                  end
                                  i32.const 0
                                  i32.const -1
                                  i32.store offset=1001908
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=3231872
                                  i32.const 1001748
                                  i32.const 0
                                  i32.const 160
                                  memory.fill
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=1001744
                                  i32.const 999312
                                  i32.const 0
                                  i32.const 2432
                                  memory.fill
                                  i32.const 0
                                  i32.const -1
                                  i32.store offset=999416
                                  i32.const 0
                                  i32.const -2
                                  i32.store offset=999376
                                  i32.const 0
                                  i64.const -4571364728013586432
                                  i64.store offset=999360
                                  i32.const 0
                                  i64.const -4571364728013586432
                                  i64.store offset=999352
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=3231760 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=3231752 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002072 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002080 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002088 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002096 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002104 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002112 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002120 align=4
                                  i32.const 0
                                  i64.const 0
                                  i64.store offset=1002128 align=4
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=3231740
                                  i32.const 0
                                  i32.const 0
                                  i32.store8 offset=997380
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=997384
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=1002308
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=1002304
                                  i32.const 0
                                  i32.const -1
                                  i32.store offset=341100
                                  i32.const 0
                                  i32.const 1
                                  i32.store8 offset=3231885
                                  i32.const 0
                                  i32.const 0
                                  i32.store8 offset=1002144
                                  i32.const 0
                                  i32.const 0
                                  i32.store8 offset=3317442
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=3231892
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=3231888
                                  local.get $l6
                                  i32.eqz
                                  br_if $B15
                                  local.get $l2
                                  i32.const 40
                                  i32.add
                                  local.get $l1
                                  i32.const 144
                                  i32.add
                                  i32.const 4
                                  call $rm.rm_guest_read_bytes
                                  br_if $B11
                                  local.get $l1
                                  i32.load offset=144
                                  local.set $l9
                                  local.get $l2
                                  i32.const 64
                                  i32.add
                                  local.get $l1
                                  i32.const 144
                                  i32.add
                                  i32.const 4
                                  call $rm.rm_guest_read_bytes
                                  br_if $B10
                                  local.get $l9
                                  local.get $l1
                                  i32.load offset=144
                                  local.get $l1
                                  i32.const 108
                                  i32.add
                                  call $f228
                                  br_if $B15
                                  local.get $p0
                                  call $rm.rm_call_next
                                  i32.eqz
                                  br_if $B1
                                  i32.const 2
                                  i32.const 272227
                                  i32.const 31
                                  call $rm.rm_log
                                  unreachable
                                end
                                block $B17
                                  local.get $p0
                                  call $rm.rm_call_next
                                  i32.eqz
                                  br_if $B17
                                  i32.const 0
                                  i32.const 270418
                                  i32.store offset=3273952
                                  br $B1
                                end
                                local.get $l4
                                local.get $l1
                                i32.const 144
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B9
                                local.get $l1
                                i32.load offset=144
                                local.set $p0
                                block $B18
                                  block $B19
                                    local.get $l8
                                    i32.eqz
                                    br_if $B19
                                    i32.const 0
                                    i32.const 0
                                    i32.store8 offset=3231885
                                    block $B20
                                      local.get $l6
                                      local.get $p0
                                      i32.const 17
                                      i32.eq
                                      i32.and
                                      br_if $B20
                                      local.get $l7
                                      local.get $l5
                                      i32.const 6
                                      i32.eq
                                      i32.and
                                      i32.const 1
                                      i32.ne
                                      br_if $B0
                                      local.get $p0
                                      i32.const 9
                                      i32.ne
                                      br_if $B0
                                      local.get $l2
                                      i32.const 108
                                      i32.add
                                      local.get $l1
                                      i32.const 144
                                      i32.add
                                      i32.const 1
                                      call $rm.rm_guest_read_bytes
                                      br_if $B8
                                      local.get $l1
                                      i32.load8_u offset=144
                                      i32.const 1
                                      i32.ne
                                      br_if $B0
                                    end
                                    local.get $l2
                                    i32.const 64
                                    i32.add
                                    local.get $l1
                                    i32.const 144
                                    i32.add
                                    i32.const 4
                                    call $rm.rm_guest_read_bytes
                                    br_if $B7
                                    block $B21
                                      block $B22
                                        local.get $l1
                                        i32.load offset=144
                                        local.tee $l6
                                        i32.const 2
                                        i32.gt_u
                                        br_if $B22
                                        local.get $l1
                                        i32.load offset=108
                                        local.set $l2
                                        call $rm.rm_save_tx_status
                                        i32.const -1
                                        i32.ne
                                        br_if $B22
                                        call $rm.rm_save_tx_recover
                                        i32.const 1
                                        i32.eq
                                        br_if $B21
                                      end
                                      i32.const 0
                                      i32.const 270393
                                      i32.store offset=3273952
                                      br $B1
                                    end
                                    i32.const 0
                                    i64.const 0
                                    i64.store offset=3317496
                                    i32.const 0
                                    i64.const 0
                                    i64.store offset=3317488
                                    i32.const 0
                                    i64.const 0
                                    i64.store offset=3317480
                                    i32.const 0
                                    i64.const 0
                                    i64.store offset=3317472
                                    i32.const 0
                                    i64.const 0
                                    i64.store offset=3317464
                                    i32.const 0
                                    i64.const 0
                                    i64.store offset=3317456
                                    i32.const 3231896
                                    i32.const 0
                                    i32.const 42056
                                    memory.fill
                                    i32.const 0
                                    i32.const 0
                                    i32.store offset=3317508
                                    local.get $l7
                                    i32.const 1
                                    i32.xor
                                    local.set $l8
                                    i32.const 0
                                    local.set $l4
                                    i32.const 1
                                    local.set $p0
                                    i32.const 0
                                    local.set $l3
                                    i32.const 0
                                    local.set $l10
                                    loop $L23
                                      local.get $l1
                                      local.get $l6
                                      i32.store offset=96
                                      local.get $l1
                                      local.get $l3
                                      i32.store offset=100
                                      block $B24
                                        local.get $l1
                                        i32.const 144
                                        i32.add
                                        local.get $l1
                                        i32.const 144
                                        i32.add
                                        i32.const 48
                                        i32.const 269082
                                        local.get $l1
                                        i32.const 96
                                        i32.add
                                        call $f51
                                        local.tee $l5
                                        call $rm.rm_save_exists
                                        i32.eqz
                                        br_if $B24
                                        local.get $l1
                                        i64.const 0
                                        i64.store offset=112
                                        local.get $l1
                                        i64.const 0
                                        i64.store offset=128
                                        local.get $l1
                                        i64.const 0
                                        i64.store offset=120
                                        local.get $l1
                                        local.get $l3
                                        i32.store offset=116
                                        block $B25
                                          i32.const 1011008
                                          local.get $l1
                                          i32.const 144
                                          i32.add
                                          local.get $l5
                                          i32.const 1011008
                                          i32.const 65536
                                          call $rm.rm_save_read
                                          local.tee $l5
                                          local.get $l6
                                          local.get $l1
                                          i32.const 112
                                          i32.add
                                          call $f229
                                          br_if $B25
                                          local.get $l1
                                          local.get $l1
                                          i32.const 144
                                          i32.add
                                          i32.store offset=80
                                          local.get $l1
                                          local.get $l5
                                          i32.store offset=84
                                          i32.const 272656
                                          local.get $l1
                                          i32.const 80
                                          i32.add
                                          call $f52
                                          local.get $l5
                                          i32.const -5
                                          i32.add
                                          i32.const 65531
                                          i32.gt_u
                                          br_if $B1
                                          local.get $l8
                                          i32.const 0
                                          i32.load offset=3317508
                                          i32.eqz
                                          i32.and
                                          i32.eqz
                                          br_if $B1
                                          i32.const 0
                                          i32.load offset=3273952
                                          i32.const 308960
                                          i32.ne
                                          br_if $B1
                                          i32.const 0
                                          i32.load8_u offset=1011008
                                          i32.const 70
                                          i32.ne
                                          br_if $B1
                                          i32.const 0
                                          i32.load8_u offset=1011009
                                          i32.const 77
                                          i32.const 83
                                          i32.const 0
                                          i32.load8_u offset=1002322
                                          select
                                          i32.ne
                                          br_if $B1
                                          i32.const 0
                                          i32.load8_u offset=1011010
                                          i32.const 255
                                          i32.and
                                          i32.const 48
                                          i32.ne
                                          br_if $B1
                                          i32.const 0
                                          i32.load8_u offset=1011011
                                          i32.const 255
                                          i32.and
                                          i32.const 52
                                          i32.ne
                                          br_if $B1
                                          local.get $l6
                                          i32.const 0
                                          i32.load8_u offset=1011012
                                          i32.ne
                                          br_if $B1
                                          i32.const 0
                                          local.get $l5
                                          i32.store offset=3317508
                                          i32.const 0
                                          local.get $l3
                                          i32.store offset=3317504
                                          block $B26
                                            local.get $l5
                                            i32.eqz
                                            br_if $B26
                                            i32.const 3317560
                                            i32.const 1011008
                                            local.get $l5
                                            memory.copy
                                          end
                                          i32.const 0
                                          i32.const 0
                                          i32.store offset=3273952
                                          br $B24
                                        end
                                        local.get $p0
                                        i32.const 1
                                        i32.and
                                        local.set $l5
                                        i32.const 0
                                        local.set $p0
                                        block $B27
                                          local.get $l5
                                          i32.eqz
                                          br_if $B27
                                          local.get $l1
                                          i32.load8_u offset=132
                                          i32.const 1
                                          i32.ne
                                          br_if $B27
                                          local.get $l1
                                          i32.load offset=128
                                          br_if $B27
                                          local.get $l1
                                          i32.load offset=124
                                          i32.eqz
                                          local.set $p0
                                        end
                                        block $B28
                                          block $B29
                                            i32.const 0
                                            i32.load offset=3317480
                                            br_if $B29
                                            i32.const 0
                                            i32.load offset=3317456
                                            local.tee $l9
                                            local.get $l1
                                            i32.load offset=112
                                            local.tee $l5
                                            i32.ne
                                            br_if $B28
                                          end
                                          i32.const 0
                                          i32.const 268950
                                          i32.store offset=3273952
                                          br $B1
                                        end
                                        block $B30
                                          block $B31
                                            local.get $l5
                                            local.get $l9
                                            i32.le_u
                                            br_if $B31
                                            i32.const 0
                                            i32.const 0
                                            i64.load offset=3317472
                                            i64.store offset=3317496
                                            i32.const 0
                                            i32.const 0
                                            i64.load offset=3317464
                                            i64.store offset=3317488
                                            i32.const 0
                                            i32.const 0
                                            i64.load offset=3317456
                                            i64.store offset=3317480
                                            i32.const 0
                                            local.get $l1
                                            i64.load offset=112
                                            i64.store offset=3317456
                                            i32.const 0
                                            local.get $l1
                                            i64.load offset=120
                                            i64.store offset=3317464
                                            i32.const 0
                                            local.get $l1
                                            i64.load offset=128
                                            i64.store offset=3317472
                                            br $B30
                                          end
                                          i32.const 0
                                          local.get $l1
                                          i64.load offset=128
                                          i64.store offset=3317496
                                          i32.const 0
                                          local.get $l1
                                          i64.load offset=120
                                          i64.store offset=3317488
                                          i32.const 0
                                          local.get $l1
                                          i64.load offset=112
                                          i64.store offset=3317480
                                        end
                                        block $B32
                                          local.get $l8
                                          i32.const 0
                                          i32.load offset=3425148
                                          local.get $l2
                                          i32.eq
                                          i32.and
                                          i32.const 1
                                          i32.ne
                                          br_if $B32
                                          local.get $l5
                                          local.get $l4
                                          i32.le_u
                                          br_if $B32
                                          i32.const 3231896
                                          i32.const 3383096
                                          i32.const 42056
                                          memory.copy
                                          i32.const 0
                                          i32.load8_u offset=1011009
                                          i32.const 77
                                          i32.eq
                                          local.set $l10
                                          local.get $l5
                                          local.set $l4
                                          br $B24
                                        end
                                        local.get $l7
                                        local.get $l4
                                        i32.const 0
                                        i32.ne
                                        i32.or
                                        br_if $B24
                                        i32.const 0
                                        local.set $l4
                                        local.get $l5
                                        i32.const 0
                                        i32.load offset=3317456
                                        i32.ne
                                        br_if $B24
                                        local.get $l1
                                        i32.load8_u offset=132
                                        i32.const 1
                                        i32.and
                                        i32.eqz
                                        br_if $B24
                                        i32.const 3231896
                                        i32.const 3383096
                                        i32.const 42056
                                        memory.copy
                                      end
                                      local.get $l3
                                      i32.const 1
                                      i32.add
                                      local.tee $l3
                                      i32.const 3
                                      i32.ne
                                      br_if $L23
                                    end
                                    local.get $l1
                                    local.get $l10
                                    i32.store8 offset=136
                                    block $B33
                                      block $B34
                                        i32.const 0
                                        i32.load offset=3317508
                                        i32.eqz
                                        br_if $B34
                                        block $B35
                                          i32.const 0
                                          i32.load offset=3317480
                                          i32.eqz
                                          br_if $B35
                                          i32.const 0
                                          i32.const 268950
                                          i32.store offset=3273952
                                          br $B1
                                        end
                                        block $B36
                                          local.get $l4
                                          br_if $B36
                                          i32.const 0
                                          i32.const 308960
                                          i32.store offset=3273952
                                          br $B1
                                        end
                                        block $B37
                                          i32.const 0
                                          i32.load8_u offset=3317476
                                          br_if $B37
                                          i32.const 0
                                          i32.const 267229
                                          i32.store offset=3273952
                                          br $B1
                                        end
                                        local.get $l1
                                        local.get $l6
                                        i32.store offset=64
                                        local.get $l1
                                        local.get $l4
                                        i32.store offset=72
                                        local.get $l1
                                        i32.const 0
                                        i32.load offset=3317504
                                        i32.store offset=68
                                        i32.const 3317512
                                        i32.const 3317512
                                        i32.const 48
                                        i32.const 270569
                                        local.get $l1
                                        i32.const 64
                                        i32.add
                                        call $f51
                                        call $rm.rm_save_exists
                                        i32.eqz
                                        br_if $B33
                                        i32.const 0
                                        i32.const 268096
                                        i32.store offset=3273952
                                        br $B1
                                      end
                                      local.get $l7
                                      local.get $l4
                                      i32.const 0
                                      i32.ne
                                      i32.or
                                      br_if $B33
                                      local.get $l6
                                      local.get $l2
                                      local.get $p0
                                      i32.const 1
                                      i32.and
                                      local.get $l1
                                      i32.const 136
                                      i32.add
                                      call $f230
                                      i32.eqz
                                      br_if $B1
                                    end
                                    i32.const 0
                                    i32.load8_u offset=1002322
                                    local.set $l5
                                    block $B38
                                      block $B39
                                        local.get $l7
                                        i32.const 0
                                        i32.load offset=3317456
                                        local.tee $l3
                                        i32.eqz
                                        i32.or
                                        i32.eqz
                                        br_if $B39
                                        i32.const 0
                                        local.set $p0
                                        br $B38
                                      end
                                      block $B40
                                        local.get $l1
                                        i32.load8_u offset=136
                                        local.tee $p0
                                        i32.const -1
                                        i32.xor
                                        local.get $l5
                                        i32.or
                                        i32.const 1
                                        i32.and
                                        br_if $B40
                                        i32.const 0
                                        i32.const 271214
                                        i32.store offset=3273952
                                        br $B1
                                      end
                                      block $B41
                                        local.get $l5
                                        i32.const 1
                                        i32.and
                                        i32.eqz
                                        br_if $B41
                                        local.get $p0
                                        i32.const 1
                                        i32.and
                                        br_if $B41
                                        call $f231
                                        i32.eqz
                                        br_if $B1
                                        i32.const 0
                                        i32.load offset=3317456
                                        local.set $l3
                                        i32.const 0
                                        i32.load8_u offset=1002322
                                        local.set $l5
                                      end
                                      local.get $l4
                                      i32.eqz
                                      i32.const 0
                                      i32.load offset=3317508
                                      i32.const 0
                                      i32.ne
                                      i32.or
                                      local.set $p0
                                    end
                                    i32.const 0
                                    local.get $l6
                                    i32.store offset=341100
                                    i32.const 0
                                    i32.const 0
                                    i32.store16 offset=3316012 align=1
                                    i32.const 0
                                    i32.load offset=3231888
                                    local.set $l6
                                    block $B42
                                      local.get $p0
                                      br_if $B42
                                      local.get $l5
                                      local.get $l8
                                      i32.and
                                      local.get $l3
                                      i32.eqz
                                      i32.and
                                      local.set $l5
                                      br $B4
                                    end
                                    local.get $l6
                                    i32.eqz
                                    br_if $B18
                                    i32.const 0
                                    i32.load offset=3231892
                                    i32.eqz
                                    br_if $B18
                                    i32.const -40128
                                    local.set $l3
                                    block $B43
                                      loop $L44
                                        local.get $l3
                                        i32.const 3272024
                                        i32.add
                                        i32.load
                                        br_if $B43
                                        local.get $l3
                                        i32.const 3272028
                                        i32.add
                                        i32.load
                                        br_if $B43
                                        local.get $l3
                                        i32.const 3272032
                                        i32.add
                                        i32.load
                                        br_if $B43
                                        local.get $l3
                                        i32.const 3272036
                                        i32.add
                                        i32.load
                                        br_if $B43
                                        local.get $l3
                                        i32.const 16
                                        i32.add
                                        local.tee $l3
                                        br_if $L44
                                        br $B4
                                      end
                                    end
                                    local.get $l6
                                    i32.const 26
                                    i32.add
                                    local.get $l1
                                    i32.const 144
                                    i32.add
                                    i32.const 4096
                                    call $rm.rm_guest_read_bytes
                                    br_if $B3
                                    local.get $l6
                                    i32.const 4122
                                    i32.add
                                    local.get $l1
                                    i32.const 144
                                    i32.add
                                    i32.const 4096
                                    i32.add
                                    i32.const 4096
                                    call $rm.rm_guest_read_bytes
                                    br_if $B3
                                    local.get $l6
                                    i32.const 8218
                                    i32.add
                                    local.get $l1
                                    i32.const 8336
                                    i32.add
                                    i32.const 1008
                                    call $rm.rm_guest_read_bytes
                                    br_if $B3
                                    i32.const 0
                                    i32.load8_u offset=1002322
                                    i32.const 1
                                    i32.and
                                    local.set $l4
                                    i32.const 0
                                    local.set $l3
                                    i32.const 0
                                    local.set $l5
                                    loop $L45
                                      local.get $l1
                                      i32.const 144
                                      i32.add
                                      local.get $l3
                                      i32.add
                                      i32.load
                                      local.tee $p0
                                      i32.const 65535
                                      i32.and
                                      local.set $l6
                                      block $B46
                                        block $B47
                                          local.get $l4
                                          i32.eqz
                                          br_if $B47
                                          local.get $l6
                                          i32.const 16235
                                          i32.gt_u
                                          br_if $B46
                                          local.get $l6
                                          i32.const 2
                                          i32.shl
                                          i32.load offset=341440
                                          i32.eqz
                                          br_if $B46
                                          i32.const 268611
                                          local.set $l8
                                          br $B2
                                        end
                                        local.get $l6
                                        i32.const 50177
                                        i32.gt_u
                                        br_if $B46
                                        local.get $l6
                                        i32.const 2
                                        i32.shl
                                        i32.load offset=341440
                                        i32.eqz
                                        br_if $B46
                                        i32.const 268611
                                        local.set $l8
                                        br $B2
                                      end
                                      local.get $l5
                                      local.get $p0
                                      i32.eqz
                                      i32.add
                                      local.get $l3
                                      i32.const 3231896
                                      i32.add
                                      i32.load
                                      i32.const 0
                                      i32.ne
                                      i32.sub
                                      local.set $l5
                                      local.get $l3
                                      i32.const 4
                                      i32.add
                                      local.tee $l3
                                      i32.const 9200
                                      i32.ne
                                      br_if $L45
                                    end
                                    i32.const 269219
                                    local.set $l8
                                    local.get $l5
                                    i32.const -1
                                    i32.gt_s
                                    br_if $B5
                                    br $B2
                                  end
                                  i32.const 0
                                  i32.load offset=341100
                                  i32.const 0
                                  i32.lt_s
                                  br_if $B0
                                  block $B48
                                    block $B49
                                      block $B50
                                        local.get $l3
                                        i32.const -5
                                        i32.and
                                        i32.const 2
                                        i32.ne
                                        br_if $B50
                                        local.get $l5
                                        i32.const -18
                                        i32.add
                                        br_table $B49 $B50 $B49 $B50
                                      end
                                      block $B51
                                        local.get $l3
                                        i32.const 3
                                        i32.ne
                                        br_if $B51
                                        local.get $l5
                                        i32.const 19
                                        i32.ne
                                        br_if $B51
                                        local.get $p0
                                        i32.const 21
                                        i32.eq
                                        br_if $B6
                                      end
                                      block $B52
                                        local.get $l3
                                        i32.const 8
                                        i32.ne
                                        br_if $B52
                                        local.get $l5
                                        i32.const 36
                                        i32.ne
                                        br_if $B52
                                        local.get $p0
                                        i32.const 37
                                        i32.eq
                                        br_if $B6
                                      end
                                      local.get $l3
                                      i32.const -2
                                      i32.and
                                      i32.const 10
                                      i32.ne
                                      br_if $B48
                                      local.get $l5
                                      i32.const 61
                                      i32.ne
                                      br_if $B48
                                      local.get $p0
                                      i32.const 62
                                      i32.ne
                                      br_if $B48
                                      br $B6
                                    end
                                    local.get $p0
                                    i32.const 21
                                    i32.eq
                                    br_if $B6
                                  end
                                  i32.const 0
                                  i32.load8_u offset=3317442
                                  i32.eqz
                                  br_if $B0
                                  block $B53
                                    block $B54
                                      local.get $l5
                                      i32.const -21
                                      i32.add
                                      br_table $B53 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B53 $B54
                                    end
                                    local.get $l5
                                    i32.const 62
                                    i32.ne
                                    br_if $B0
                                  end
                                  local.get $p0
                                  local.get $l5
                                  i32.eq
                                  br_if $B0
                                  i32.const 0
                                  i32.const 0
                                  i32.store8 offset=3317442
                                  local.get $p0
                                  local.get $l5
                                  i32.const 3
                                  i32.add
                                  i32.ne
                                  br_if $B0
                                  block $B55
                                    local.get $l2
                                    i32.const 108
                                    i32.add
                                    call $f66
                                    br_if $B55
                                    local.get $l2
                                    i32.const 112
                                    i32.add
                                    call $f66
                                    i32.eqz
                                    br_if $B0
                                  end
                                  call $f232
                                  i32.eqz
                                  br_if $B1
                                  br $B0
                                end
                                i32.const 0
                                i32.const 267127
                                i32.store offset=3273952
                                br $B1
                              end
                              i32.const 2
                              i32.const 272129
                              i32.const 47
                              call $rm.rm_log
                              unreachable
                            end
                            i32.const 2
                            i32.const 272129
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272129
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272129
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272129
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272129
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272129
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                block $B56
                  block $B57
                    local.get $l2
                    i32.const 40
                    i32.add
                    local.get $l1
                    i32.const 144
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B57
                    block $B58
                      block $B59
                        local.get $l1
                        i32.load offset=144
                        local.tee $l3
                        i32.eqz
                        br_if $B59
                        local.get $l3
                        i32.const 7
                        i32.add
                        local.get $l1
                        i32.const 144
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B56
                        i32.const 0
                        i32.load offset=341100
                        local.get $l1
                        i32.load8_u offset=144
                        local.tee $l6
                        i32.ne
                        br_if $B59
                        i32.const 0
                        i32.load8_u offset=997380
                        i32.const 1
                        i32.and
                        br_if $B58
                      end
                      i32.const 0
                      i32.const 268458
                      i32.store offset=3273952
                      br $B1
                    end
                    local.get $l3
                    local.get $l6
                    i32.const 3316008
                    call $f228
                    i32.eqz
                    br_if $B1
                    i32.const 3314084
                    i32.const 997384
                    i32.const 1924
                    memory.copy
                    block $B60
                      i32.const 0
                      i32.load8_u offset=3316012
                      br_if $B60
                      i32.const 40000
                      i32.const 9200
                      i32.const 0
                      i32.load8_u offset=1002322
                      select
                      local.tee $l3
                      i32.eqz
                      br_if $B60
                      i32.const 3273956
                      i32.const 3231896
                      local.get $l3
                      memory.copy
                    end
                    i32.const 0
                    i32.const 0
                    i32.store8 offset=3316012
                    block $B61
                      i32.const 0
                      i32.load8_u offset=3316013
                      br_if $B61
                      i32.const 3313956
                      i32.const 3271896
                      i32.const 128
                      memory.copy
                    end
                    i32.const 0
                    i32.const 1
                    i32.store8 offset=3317442
                    i32.const 0
                    i32.const 0
                    i32.store8 offset=3316013
                    br $B0
                  end
                  i32.const 2
                  i32.const 272129
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272129
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 0
              i32.load offset=3231892
              i32.const 26
              i32.add
              local.get $l1
              i32.const 144
              i32.add
              i32.const 128
              call $rm.rm_guest_read_bytes
              br_if $B3
              i32.const 0
              i32.load8_u offset=1002322
              local.tee $l9
              i32.const 1
              i32.and
              local.set $l4
              i32.const 0
              local.set $l3
              i32.const 0
              local.set $l5
              loop $L62
                local.get $l1
                i32.const 144
                i32.add
                local.get $l3
                i32.add
                i32.load
                local.tee $p0
                i32.const 65535
                i32.and
                local.set $l6
                block $B63
                  block $B64
                    local.get $l4
                    br_if $B64
                    local.get $l6
                    i32.const 50177
                    i32.gt_u
                    br_if $B63
                    local.get $l6
                    i32.const 2
                    i32.shl
                    i32.load offset=341440
                    i32.eqz
                    br_if $B63
                    i32.const 268611
                    local.set $l8
                    br $B2
                  end
                  local.get $l6
                  i32.const 16235
                  i32.gt_u
                  br_if $B63
                  local.get $l6
                  i32.const 2
                  i32.shl
                  i32.load offset=341440
                  i32.eqz
                  br_if $B63
                  i32.const 268611
                  local.set $l8
                  br $B2
                end
                local.get $l5
                local.get $p0
                i32.eqz
                i32.add
                local.get $l3
                i32.const 3271896
                i32.add
                i32.load
                i32.const 0
                i32.ne
                i32.sub
                local.set $l5
                local.get $l3
                i32.const 4
                i32.add
                local.tee $l3
                i32.const 128
                i32.ne
                br_if $L62
              end
              local.get $l5
              i32.const 0
              i32.lt_s
              br_if $B2
              block $B65
                local.get $l9
                i32.const 1
                i32.and
                i32.eqz
                br_if $B65
                i32.const -1426
                local.set $l3
                loop $L66
                  block $B67
                    local.get $l3
                    i32.const 3317442
                    i32.add
                    i32.load16_u
                    local.tee $l6
                    i32.const 16235
                    i32.gt_u
                    br_if $B67
                    local.get $l6
                    i32.const 2
                    i32.shl
                    i32.load offset=341440
                    i32.eqz
                    br_if $B67
                    local.get $l1
                    local.get $l6
                    i32.store offset=140
                    local.get $l1
                    i32.const 0
                    i32.load offset=3231888
                    i32.store offset=136
                    block $B68
                      i32.const 0
                      i32.load offset=341356
                      i32.const 1675336
                      i32.add
                      local.get $l1
                      i32.const 136
                      i32.add
                      i32.const 2
                      i32.const 0
                      i32.const 0
                      i32.const 0
                      i32.const 0
                      local.get $l1
                      i32.const 9352
                      i32.add
                      local.get $l1
                      i32.const 9356
                      i32.add
                      local.get $l1
                      i32.const 112
                      i32.add
                      call $rm.rm_guest_call_fp
                      i32.const 1
                      i32.ne
                      br_if $B68
                      local.get $l1
                      i32.load offset=9352
                      i32.eqz
                      br_if $B67
                      i32.const 268654
                      local.set $l8
                      br $B2
                    end
                    i32.const 2
                    i32.const 272085
                    i32.const 43
                    call $rm.rm_log
                    unreachable
                  end
                  local.get $l3
                  i32.const 2
                  i32.add
                  local.tee $l3
                  br_if $L66
                end
              end
              i32.const 0
              local.set $l5
              i32.const 0
              i32.load offset=3231888
              local.set $l6
            end
            i32.const 0
            local.get $l6
            local.get $l5
            i32.const 1
            i32.and
            local.tee $l3
            call $f220
            i32.eqz
            br_if $B1
            i32.const 1
            i32.const 0
            i32.load offset=3231892
            local.get $l3
            call $f220
            i32.eqz
            br_if $B1
            block $B69
              i32.const 0
              i32.load offset=3317508
              i32.eqz
              br_if $B69
              local.get $l1
              i32.const 3317512
              i32.store offset=56
              local.get $l1
              i32.const 0
              i32.load offset=341100
              i32.store offset=48
              local.get $l1
              i32.const 0
              i32.load offset=3317456
              i32.store offset=52
              i32.const 273911
              local.get $l1
              i32.const 48
              i32.add
              call $f52
            end
            i32.const 0
            i32.load offset=341100
            local.set $l3
            block $B70
              block $B71
                local.get $l7
                i32.eqz
                br_if $B71
                local.get $l1
                local.get $l3
                i32.store offset=16
                i32.const 267530
                local.get $l1
                i32.const 16
                i32.add
                call $f52
                br $B70
              end
              local.get $l1
              local.get $l2
              i32.store offset=36
              local.get $l1
              local.get $l3
              i32.store offset=32
              i32.const 271331
              local.get $l1
              i32.const 32
              i32.add
              call $f52
            end
            i32.const 0
            i32.const 0
            i32.store offset=3108164
            i32.const 0
            i32.const 0
            i32.store offset=341128
            i32.const 1001920
            call $f54
            i32.const 1001992
            call $f54
            i32.const 0
            i32.const 0
            i32.store offset=1001912
            block $B72
              i32.const 0
              i32.load offset=3231872
              local.tee $l3
              i32.const 1
              i32.lt_s
              br_if $B72
              local.get $l3
              call $rm.rm_ui_panel_remove
              drop
            end
            i32.const 0
            i32.const -1
            i32.store offset=1001908
            i32.const 0
            i32.const 0
            i32.store offset=3231872
            i32.const 1001748
            i32.const 0
            i32.const 160
            memory.fill
            i32.const 0
            i32.const 0
            i32.store offset=1001744
            i32.const 999312
            i32.const 0
            i32.const 2432
            memory.fill
            i32.const 0
            i32.const -1
            i32.store offset=999416
            i32.const 0
            i32.const -2
            i32.store offset=999376
            i32.const 0
            i64.const -4571364728013586432
            i64.store offset=999360
            i32.const 0
            i64.const -4571364728013586432
            i64.store offset=999352
            i32.const 0
            i32.const 1
            i32.store8 offset=997380
            i32.const 0
            i32.const 0
            i32.store offset=3231740
            i32.const 997384
            i32.const 3272024
            i32.const 1924
            memory.copy
            block $B73
              i32.const 0
              i32.load offset=997384
              local.tee $l4
              i32.const 1
              i32.lt_s
              br_if $B73
              i32.const 0
              local.set $l7
              i32.const 0
              local.set $l2
              loop $L74
                block $B75
                  local.get $l2
                  i32.const 20
                  i32.mul
                  local.tee $l3
                  i32.load offset=997396
                  local.tee $l5
                  i32.eqz
                  br_if $B75
                  local.get $l2
                  i32.eqz
                  br_if $B75
                  local.get $l3
                  i32.const 997388
                  i32.add
                  local.tee $l8
                  i32.load
                  local.set $p0
                  i32.const 997396
                  local.set $l3
                  local.get $l2
                  local.set $l6
                  block $B76
                    loop $L77
                      block $B78
                        local.get $l3
                        i32.load
                        local.get $l5
                        i32.ne
                        br_if $B78
                        local.get $l3
                        i32.const -8
                        i32.add
                        i32.load
                        local.get $p0
                        i32.eq
                        br_if $B76
                      end
                      local.get $l3
                      i32.const 20
                      i32.add
                      local.set $l3
                      local.get $l6
                      i32.const -1
                      i32.add
                      local.tee $l6
                      br_if $L77
                      br $B75
                    end
                  end
                  local.get $l8
                  i32.const 0
                  i32.store offset=8
                  local.get $l7
                  i32.const 1
                  i32.add
                  local.set $l7
                end
                local.get $l2
                i32.const 1
                i32.add
                local.tee $l2
                local.get $l4
                i32.ne
                br_if $L74
              end
              local.get $l7
              i32.eqz
              br_if $B73
              local.get $l1
              local.get $l7
              i32.store
              i32.const 272711
              local.get $l1
              call $f52
              i32.const 264430
              i32.const 12
              i32.const 265299
              i32.const 60
              call $rm.rm_notify
            end
            i32.const 0
            i64.const 0
            i64.store offset=3231760 align=4
            i32.const 0
            i64.const 0
            i64.store offset=3231752 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002072 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002080 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002088 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002096 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002104 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002112 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002120 align=4
            i32.const 0
            i64.const 0
            i64.store offset=1002128 align=4
            i32.const 0
            i32.const 0
            i32.store offset=1002308
            i32.const 0
            i32.const 0
            i32.store offset=1002304
            i32.const 0
            i32.const 0
            i32.store8 offset=1002144
            br $B0
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 0
        local.get $l8
        i32.store offset=3273952
      end
      call $f221
    end
    local.get $l1
    i32.const 9360
    i32.add
    global.set $stack_pointer)

  (func $f228 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l3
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
                    i32.eqz
                    br_if $B7
                    local.get $p1
                    i32.const 2
                    i32.gt_u
                    br_if $B7
                    local.get $p0
                    local.get $l3
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l3
                    i32.load
                    i32.const 198
                    i32.ne
                    br_if $B7
                    local.get $p0
                    local.get $p1
                    i32.add
                    i32.const 4
                    i32.add
                    local.get $l3
                    i32.const 7
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l3
                    i32.load8_u offset=7
                    br_if $B6
                  end
                  i32.const 0
                  local.set $p0
                  i32.const 0
                  i32.const 268517
                  i32.store offset=3273952
                  br $B5
                end
                local.get $p0
                local.get $p1
                i32.const 2
                i32.shl
                i32.add
                local.tee $l4
                i32.const 16
                i32.add
                local.get $l3
                i32.const 8
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l3
                i32.load offset=8
                local.set $l5
                i32.const 5159064
                local.set $l6
                block $B8
                  local.get $p1
                  i32.const 2
                  i32.eq
                  br_if $B8
                  local.get $l4
                  i32.const 20
                  i32.add
                  local.get $l3
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B1
                  local.get $l3
                  i32.load offset=12
                  local.set $l6
                end
                block $B9
                  block $B10
                    local.get $l5
                    i32.const 28
                    i32.lt_u
                    br_if $B10
                    local.get $l6
                    i32.const 5159064
                    i32.gt_u
                    br_if $B10
                    local.get $l6
                    local.get $l5
                    i32.le_u
                    br_if $B10
                    local.get $l6
                    local.get $l5
                    i32.sub
                    local.tee $l6
                    i32.const -1177000
                    i32.add
                    i32.const 2000
                    i32.lt_u
                    br_if $B9
                  end
                  i32.const 0
                  local.set $p0
                  i32.const 0
                  i32.const 267571
                  i32.store offset=3273952
                  br $B5
                end
                local.get $l5
                local.get $p0
                i32.add
                local.set $l5
                i32.const 0
                local.set $p0
                local.get $l6
                local.set $p1
                loop $L11
                  local.get $l5
                  local.get $p0
                  i32.add
                  local.get $p0
                  i32.const 1011008
                  i32.add
                  local.get $p1
                  i32.const 4096
                  local.get $p1
                  i32.const 4096
                  i32.lt_s
                  select
                  call $rm.rm_guest_read_bytes
                  br_if $B0
                  local.get $p1
                  i32.const -4096
                  i32.add
                  local.set $p1
                  local.get $p0
                  i32.const 4096
                  i32.add
                  local.tee $p0
                  local.get $l6
                  i32.lt_u
                  br_if $L11
                end
                local.get $p2
                i32.const 1011008
                local.get $l6
                call $f238
                i32.store
                i32.const 1
                local.set $p0
              end
              local.get $l3
              i32.const 16
              i32.add
              global.set $stack_pointer
              local.get $p0
              return
            end
            i32.const 2
            i32.const 272129
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f229 (type $t9) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (result i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 i32)
    (local $l11 i32)
    (local $l12 i32)
    block $B0
      block $B1
        block $B2
          local.get $p1
          i32.const 0
          i32.ge_s
          br_if $B2
          i32.const 267664
          local.set $l4
          br $B1
        end
        i32.const 308960
        local.set $l4
        local.get $p1
        i32.const -21
        i32.add
        i32.const 65515
        i32.gt_u
        br_if $B1
        local.get $p0
        local.get $p1
        i32.const -4
        i32.add
        local.tee $l5
        call $f238
        local.get $p0
        local.get $l5
        i32.add
        local.tee $p1
        i32.load align=1
        i32.ne
        br_if $B1
        block $B3
          block $B4
            block $B5
              block $B6
                local.get $p0
                i32.load8_u
                i32.const 70
                i32.eq
                br_if $B6
                local.get $p3
                local.get $p0
                i32.load offset=5 align=1
                local.tee $l6
                i32.store
                local.get $p3
                local.get $p1
                i32.load align=1
                i32.store offset=8
                br $B5
              end
              block $B7
                block $B8
                  local.get $p0
                  i32.load8_u offset=1
                  local.tee $l4
                  i32.const 77
                  i32.ne
                  br_if $B8
                  block $B9
                    local.get $p0
                    i32.load8_u offset=2
                    i32.const 48
                    i32.ne
                    br_if $B9
                    i32.const 1
                    local.set $l7
                    local.get $p0
                    i32.load8_u offset=3
                    i32.const 52
                    i32.eq
                    br_if $B7
                  end
                  local.get $p0
                  i32.load8_u offset=1
                  local.set $l4
                end
                i32.const 0
                local.set $l7
                local.get $l4
                i32.const 255
                i32.and
                i32.const 83
                i32.ne
                br_if $B7
                local.get $p0
                i32.load8_u offset=2
                i32.const 48
                i32.ne
                br_if $B7
                local.get $p0
                i32.load8_u offset=3
                i32.const 52
                i32.eq
                local.set $l7
              end
              block $B10
                local.get $p0
                i32.load8_u offset=1
                i32.const 77
                i32.eq
                br_if $B10
                local.get $p3
                local.get $p0
                i32.load offset=5 align=1
                local.tee $l6
                i32.store
                local.get $p3
                local.get $p1
                i32.load align=1
                i32.store offset=8
                local.get $l7
                i32.eqz
                br_if $B5
                br $B4
              end
              block $B11
                block $B12
                  block $B13
                    local.get $p0
                    i32.load8_u offset=2
                    i32.const 48
                    i32.ne
                    br_if $B13
                    local.get $p0
                    i32.load8_u offset=3
                    i32.const 51
                    i32.eq
                    br_if $B12
                  end
                  local.get $p0
                  i32.load8_u offset=1
                  i32.const 77
                  i32.ne
                  br_if $B11
                  local.get $p0
                  i32.load8_u offset=2
                  i32.const 48
                  i32.ne
                  br_if $B11
                  local.get $p0
                  i32.load8_u offset=3
                  i32.const 52
                  i32.ne
                  br_if $B11
                end
                local.get $p3
                local.get $p0
                i32.load offset=5 align=1
                local.tee $l6
                i32.store
                local.get $p3
                local.get $p1
                i32.load align=1
                i32.store offset=8
                i32.const 1
                local.set $p1
                br $B3
              end
              local.get $p3
              local.get $p0
              i32.load offset=5 align=1
              local.tee $l6
              i32.store
              local.get $p3
              local.get $p1
              i32.load align=1
              i32.store offset=8
              local.get $l7
              br_if $B4
            end
            i32.const 267644
            local.set $l4
            local.get $p0
            i32.load8_u
            i32.const 70
            i32.ne
            br_if $B1
            local.get $p0
            i32.load8_u offset=1
            i32.const 83
            i32.ne
            br_if $B1
            local.get $p0
            i32.load8_u offset=2
            i32.const 48
            i32.ne
            br_if $B1
            local.get $p0
            i32.load8_u offset=3
            i32.const 50
            i32.ne
            br_if $B1
            i32.const 0
            local.set $l7
            i32.const 0
            local.set $p1
            br $B3
          end
          i32.const 0
          local.set $p1
          i32.const 1
          local.set $l7
        end
        i32.const 267644
        local.set $l4
        local.get $p2
        local.get $p0
        i32.load8_u offset=4
        i32.ne
        br_if $B1
        local.get $l6
        i32.eqz
        br_if $B1
        local.get $p3
        i32.const 0
        i32.store offset=16
        local.get $p3
        local.get $l7
        local.get $p1
        i32.const 0
        i32.load8_u offset=1002322
        i32.xor
        i32.const 1
        i32.xor
        i32.and
        i32.store8 offset=20
        i32.const 3383096
        i32.const 0
        i32.const 42056
        memory.fill
        i32.const 0
        local.get $p0
        i32.load offset=9 align=1
        i32.store offset=3425148
        block $B14
          i32.const 10000
          i32.const 2300
          local.get $p1
          select
          local.tee $l8
          local.get $p0
          i32.load16_u offset=13 align=1
          local.tee $l4
          i32.ge_u
          br_if $B14
          i32.const 267145
          local.set $l4
          br $B1
        end
        i32.const 15
        local.set $p2
        block $B15
          local.get $l4
          i32.const 6
          i32.mul
          local.tee $l9
          i32.const 15
          i32.add
          local.get $l5
          i32.le_s
          br_if $B15
          i32.const 267145
          local.set $l4
          br $B1
        end
        local.get $p3
        local.get $p3
        i32.load offset=16
        local.get $l4
        i32.add
        i32.store offset=16
        block $B16
          local.get $l4
          i32.eqz
          br_if $B16
          i32.const 9999
          i32.const 99
          local.get $p1
          select
          local.set $l10
          i32.const 0
          local.set $l6
          loop $L17
            i32.const 268569
            local.set $l4
            local.get $l8
            local.get $p0
            local.get $l6
            i32.add
            local.tee $p2
            i32.const 15
            i32.add
            i32.load16_u align=1
            local.tee $l11
            i32.le_u
            br_if $B1
            local.get $p2
            i32.const 19
            i32.add
            i32.load16_u align=1
            local.tee $l12
            i32.eqz
            br_if $B1
            local.get $l11
            i32.const 2
            i32.shl
            local.tee $l11
            i32.load offset=3383096
            br_if $B1
            local.get $l10
            local.get $l12
            i32.lt_u
            br_if $B1
            local.get $p2
            i32.const 17
            i32.add
            i32.load16_u align=1
            local.set $p2
            block $B18
              block $B19
                local.get $p1
                i32.eqz
                br_if $B19
                i32.const 269201
                local.set $l4
                local.get $p2
                i32.const 16235
                i32.gt_u
                br_if $B1
                local.get $p2
                i32.const 2
                i32.shl
                i32.load offset=341440
                br_if $B18
                br $B1
              end
              i32.const 269201
              local.set $l4
              local.get $p2
              i32.const 50177
              i32.gt_u
              br_if $B1
              local.get $p2
              i32.const 2
              i32.shl
              i32.load offset=341440
              i32.eqz
              br_if $B1
            end
            local.get $l11
            i32.const 3383096
            i32.add
            local.get $l12
            i32.const 16
            i32.shl
            local.get $p2
            i32.or
            i32.store
            local.get $l9
            local.get $l6
            i32.const 6
            i32.add
            local.tee $l6
            i32.ne
            br_if $L17
          end
          local.get $l6
          i32.const 15
          i32.add
          local.set $p2
        end
        block $B20
          local.get $p2
          i32.const 2
          i32.add
          local.tee $l12
          local.get $l5
          i32.le_s
          br_if $B20
          i32.const 267166
          local.set $l4
          br $B1
        end
        block $B21
          local.get $p0
          local.get $p2
          i32.add
          i32.load16_u align=1
          local.tee $l6
          i32.const 32
          i32.le_u
          br_if $B21
          i32.const 267145
          local.set $l4
          br $B1
        end
        i32.const 267145
        local.set $l4
        local.get $l6
        i32.const 6
        i32.mul
        local.get $l12
        i32.add
        local.get $l5
        i32.gt_s
        br_if $B1
        local.get $p3
        local.get $p3
        i32.load offset=16
        local.get $l6
        i32.add
        i32.store offset=16
        block $B22
          local.get $l6
          i32.eqz
          br_if $B22
          local.get $p2
          i32.const 6
          i32.add
          local.set $l12
          loop $L23
            i32.const 268569
            local.set $l4
            local.get $p0
            local.get $l12
            i32.add
            local.tee $p2
            i32.const -4
            i32.add
            i32.load16_u align=1
            local.tee $l11
            i32.const 31
            i32.gt_u
            br_if $B1
            local.get $p2
            i32.load16_u align=1
            local.tee $l8
            i32.const -100
            i32.add
            i32.const 65535
            i32.and
            i32.const 65437
            i32.lt_u
            br_if $B1
            local.get $l11
            i32.const 2
            i32.shl
            local.tee $l11
            i32.load offset=3423096
            br_if $B1
            local.get $p2
            i32.const -2
            i32.add
            i32.load16_u align=1
            local.set $p2
            block $B24
              block $B25
                local.get $p1
                br_if $B25
                i32.const 269201
                local.set $l4
                local.get $p2
                i32.const 50177
                i32.gt_u
                br_if $B1
                local.get $p2
                i32.const 2
                i32.shl
                i32.load offset=341440
                br_if $B24
                br $B1
              end
              i32.const 269201
              local.set $l4
              local.get $p2
              i32.const 16235
              i32.gt_u
              br_if $B1
              local.get $p2
              i32.const 2
              i32.shl
              i32.load offset=341440
              i32.eqz
              br_if $B1
            end
            local.get $l11
            i32.const 3423096
            i32.add
            local.get $l8
            i32.const 16
            i32.shl
            local.get $p2
            i32.or
            i32.store
            local.get $l12
            i32.const 6
            i32.add
            local.set $l12
            local.get $l6
            i32.const -1
            i32.add
            local.tee $l6
            br_if $L23
          end
          local.get $l12
          i32.const -4
          i32.add
          local.set $l12
        end
        block $B26
          local.get $l7
          i32.eqz
          br_if $B26
          block $B27
            local.get $l12
            local.get $l5
            i32.lt_s
            br_if $B27
            i32.const 268207
            local.set $l4
            br $B1
          end
          i32.const 267700
          local.set $l4
          local.get $p0
          local.get $l12
          i32.add
          i32.load8_u
          local.tee $p1
          i32.const 96
          i32.gt_u
          br_if $B1
          local.get $p1
          i32.const 9
          i32.mul
          local.get $l12
          i32.const 1
          i32.add
          local.tee $l12
          i32.add
          local.get $l5
          i32.ne
          br_if $B1
          local.get $p1
          i32.eqz
          br_if $B26
          loop $L28
            block $B29
              local.get $p0
              local.get $l12
              i32.add
              call $f243
              br_if $B29
              i32.const 269747
              local.set $l4
              br $B1
            end
            local.get $l12
            i32.const 9
            i32.add
            local.set $l12
            local.get $p1
            i32.const -1
            i32.add
            local.tee $p1
            br_if $L28
          end
        end
        local.get $p3
        i32.const 0
        i32.load offset=3423224
        i32.store offset=12
        i32.const 1
        local.set $p1
        local.get $l12
        local.get $l5
        i32.eq
        br_if $B0
        i32.const 270629
        local.set $l4
      end
      i32.const 0
      local.get $l4
      i32.store offset=3273952
      i32.const 0
      local.set $p1
    end
    local.get $p1)

  (func $f230 (type $t9) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (result i32)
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
    (local $l14 i32)
    global.get $stack_pointer
    i32.const 4880
    i32.sub
    local.tee $l4
    global.set $stack_pointer
    i32.const 0
    local.set $l5
    i32.const 0
    local.set $l6
    block $B0
      loop $L1
        local.get $l4
        local.get $l5
        i32.store offset=116
        local.get $l4
        local.get $p0
        i32.store offset=112
        block $B2
          local.get $l4
          i32.const 128
          i32.add
          local.get $l4
          i32.const 128
          i32.add
          i32.const 48
          i32.const 269054
          local.get $l4
          i32.const 112
          i32.add
          call $f51
          local.tee $l7
          call $rm.rm_save_exists
          i32.eqz
          br_if $B2
          block $B3
            i32.const 0
            i32.load offset=3317456
            br_if $B3
            i32.const 0
            local.set $l5
            i32.const 0
            i32.const 268121
            i32.store offset=3273952
            br $B0
          end
          block $B4
            i32.const 1011008
            local.get $l4
            i32.const 128
            i32.add
            local.get $l7
            i32.const 1011008
            i32.const 65536
            call $rm.rm_save_read
            local.tee $l7
            local.get $p0
            local.get $l4
            i32.const 176
            i32.add
            call $f229
            br_if $B4
            local.get $l4
            local.get $l7
            i32.store offset=100
            local.get $l4
            local.get $l4
            i32.const 128
            i32.add
            i32.store offset=96
            i32.const 272683
            local.get $l4
            i32.const 96
            i32.add
            call $f52
            i32.const 0
            local.set $l5
            br $B0
          end
          block $B5
            block $B6
              local.get $l5
              local.get $l4
              i32.load offset=176
              local.tee $l7
              i32.const 10
              i32.rem_u
              i32.ne
              br_if $B6
              local.get $l7
              i32.const 0
              i32.load offset=3317456
              i32.lt_u
              br_if $B5
            end
            i32.const 0
            local.set $l5
            i32.const 0
            i32.const 269822
            i32.store offset=3273952
            br $B0
          end
          local.get $p2
          i32.const 1
          i32.and
          local.set $l8
          i32.const 0
          local.set $p2
          block $B7
            local.get $l8
            i32.eqz
            br_if $B7
            local.get $l4
            i32.load8_u offset=196
            i32.const 1
            i32.ne
            br_if $B7
            local.get $l4
            i32.load offset=192
            br_if $B7
            local.get $l4
            i32.load offset=188
            i32.eqz
            local.set $p2
          end
          i32.const 0
          i32.load offset=3425148
          local.get $p1
          i32.ne
          br_if $B2
          local.get $l7
          local.get $l6
          i32.le_u
          br_if $B2
          i32.const 3231896
          i32.const 3383096
          i32.const 42056
          memory.copy
          local.get $p3
          i32.const 0
          i32.load8_u offset=1011009
          i32.const 77
          i32.eq
          i32.store8
          local.get $l7
          local.set $l6
        end
        local.get $l5
        i32.const 1
        i32.add
        local.tee $l5
        i32.const 10
        i32.ne
        br_if $L1
      end
      block $B8
        block $B9
          block $B10
            i32.const 0
            i32.load offset=3317456
            local.tee $l7
            br_if $B10
            local.get $l4
            local.get $p0
            i32.store offset=32
            local.get $l4
            i32.const 4832
            i32.add
            i32.const 48
            i32.const 268865
            local.get $l4
            i32.const 32
            i32.add
            call $f51
            local.set $l7
            i32.const 1
            local.set $l5
            i32.const 0
            i32.load8_u offset=1002322
            br_if $B0
            local.get $l4
            i32.const 4832
            i32.add
            local.get $l7
            call $rm.rm_save_exists
            i32.eqz
            br_if $B0
            block $B11
              local.get $l4
              i32.const 4832
              i32.add
              local.get $l7
              i32.const 1011008
              i32.const 2097152
              call $rm.rm_save_read
              local.tee $p2
              i32.const -1
              i32.add
              i32.const 2097151
              i32.gt_u
              br_if $B11
              i32.const 0
              local.set $l8
              i32.const 0
              local.set $l5
              block $B12
                loop $L13
                  block $B14
                    local.get $l5
                    i32.const 1011008
                    i32.add
                    i32.load8_u
                    local.tee $l7
                    i32.const -9
                    i32.add
                    i32.const 5
                    i32.lt_u
                    br_if $B14
                    local.get $l7
                    i32.const 32
                    i32.eq
                    br_if $B14
                    local.get $l7
                    i32.eqz
                    br_if $B12
                    local.get $l8
                    i32.const 1011008
                    i32.add
                    local.get $l7
                    i32.store8
                    local.get $l8
                    i32.const 1
                    i32.add
                    local.set $l8
                  end
                  local.get $p2
                  local.get $l5
                  i32.const 1
                  i32.add
                  local.tee $l5
                  i32.ne
                  br_if $L13
                end
                i32.const 0
                local.set $l5
                local.get $l8
                i32.const 1011008
                i32.add
                local.tee $l6
                i32.const 0
                i32.store8
                local.get $l4
                local.get $p0
                i32.store offset=16
                local.get $l8
                local.get $l4
                i32.const 4784
                i32.add
                i32.const 48
                i32.const 267060
                local.get $l4
                i32.const 16
                i32.add
                call $f51
                local.tee $p2
                i32.const 2
                i32.add
                i32.lt_s
                br_if $B8
                block $B15
                  local.get $p2
                  i32.eqz
                  br_if $B15
                  i32.const 0
                  local.set $l7
                  loop $L16
                    local.get $l7
                    i32.const 1011008
                    i32.add
                    i32.load8_u
                    local.get $l4
                    i32.const 4784
                    i32.add
                    local.get $l7
                    i32.add
                    i32.load8_u
                    i32.ne
                    br_if $B8
                    local.get $p2
                    local.get $l7
                    i32.const 1
                    i32.add
                    local.tee $l7
                    i32.ne
                    br_if $L16
                  end
                end
                local.get $l6
                i32.const -2
                i32.add
                i32.load8_u
                i32.const 125
                i32.ne
                br_if $B8
                local.get $l6
                i32.const -1
                i32.add
                i32.load8_u
                i32.const 125
                i32.ne
                br_if $B8
                i32.const 1
                local.set $p1
                i32.const 0
                local.set $l9
                i32.const 0
                local.set $l10
                loop $L17
                  block $B18
                    i32.const 0
                    i32.load8_u offset=1011008
                    local.tee $l5
                    i32.eqz
                    br_if $B18
                    block $B19
                      block $B20
                        i32.const 271490
                        i32.const 271506
                        local.get $p1
                        i32.const 1
                        i32.and
                        local.tee $l11
                        select
                        local.tee $l7
                        i32.load8_u
                        local.tee $p3
                        br_if $B20
                        i32.const 0
                        local.set $l8
                        i32.const 1011008
                        local.set $p2
                        br $B19
                      end
                      local.get $l7
                      i32.const 1
                      i32.add
                      local.set $l6
                      i32.const 1011008
                      local.set $p2
                      loop $L21
                        i32.const 0
                        local.set $l5
                        local.get $p3
                        local.set $l7
                        block $B22
                          loop $L23
                            local.get $p2
                            local.get $l5
                            i32.add
                            i32.load8_u
                            local.get $l7
                            i32.const 255
                            i32.and
                            i32.ne
                            br_if $B22
                            local.get $l6
                            local.get $l5
                            i32.add
                            local.set $l7
                            local.get $l5
                            i32.const 1
                            i32.add
                            local.tee $l8
                            local.set $l5
                            local.get $l7
                            i32.load8_u
                            local.tee $l7
                            br_if $L23
                          end
                          local.get $p2
                          local.get $l8
                          i32.add
                          i32.load8_u
                          local.set $l5
                          br $B19
                        end
                        local.get $p2
                        i32.load8_u offset=1
                        local.set $l5
                        local.get $p2
                        i32.const 1
                        i32.add
                        local.set $p2
                        local.get $l5
                        br_if $L21
                        br $B18
                      end
                    end
                    block $B24
                      local.get $l5
                      i32.const 255
                      i32.and
                      i32.const 91
                      i32.eq
                      br_if $B24
                      i32.const 0
                      local.set $l5
                      i32.const 0
                      i32.const 267189
                      i32.store offset=3273952
                      br $B0
                    end
                    local.get $l4
                    i32.const 176
                    i32.add
                    i32.const 0
                    i32.const 4600
                    memory.fill
                    local.get $p2
                    local.get $l8
                    i32.add
                    local.tee $l7
                    i32.load8_u offset=1
                    local.tee $l5
                    i32.const 93
                    i32.eq
                    br_if $B18
                    local.get $l7
                    i32.const 1
                    i32.add
                    local.set $l6
                    i32.const 2300
                    i32.const 32
                    local.get $l11
                    select
                    local.set $l12
                    i32.const 0
                    i32.const 40000
                    local.get $l11
                    select
                    i32.const 3231896
                    i32.add
                    local.set $l13
                    block $B25
                      block $B26
                        loop $L27
                          i32.const 269502
                          local.set $p3
                          local.get $l5
                          i32.const 255
                          i32.and
                          i32.const 123
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=1
                          i32.const 34
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=2
                          i32.const 115
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=3
                          i32.const 108
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=4
                          i32.const 111
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=5
                          i32.const 116
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=6
                          i32.const 34
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=7
                          i32.const 58
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.const 8
                          i32.add
                          local.set $l8
                          i32.const 0
                          local.set $l5
                          i32.const 0
                          local.set $l7
                          block $B28
                            block $B29
                              loop $L30
                                local.get $l8
                                local.get $l5
                                i32.add
                                i32.load8_u
                                local.tee $p2
                                i32.const -48
                                i32.add
                                i32.const 255
                                i32.and
                                i32.const 9
                                i32.gt_u
                                br_if $B29
                                local.get $l5
                                i32.const 1
                                i32.add
                                local.set $l5
                                local.get $l7
                                i32.const 10
                                i32.mul
                                local.get $p2
                                i32.add
                                local.tee $p2
                                i32.const -48
                                i32.add
                                local.set $l7
                                local.get $p2
                                i32.const 65583
                                i32.le_s
                                br_if $L30
                              end
                              local.get $l6
                              local.get $l5
                              i32.add
                              i32.const 8
                              i32.add
                              local.set $l6
                              i32.const -1
                              local.set $l11
                              br $B28
                            end
                            local.get $l7
                            i32.const -1
                            local.get $l5
                            select
                            local.set $l11
                            local.get $l6
                            local.get $l5
                            i32.add
                            i32.const 8
                            i32.add
                            local.set $l6
                          end
                          local.get $l6
                          i32.load8_u
                          i32.const 44
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=1
                          i32.const 34
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=2
                          i32.const 105
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=3
                          i32.const 116
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=4
                          i32.const 101
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=5
                          i32.const 109
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=6
                          i32.const 95
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=7
                          i32.const 105
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=8
                          i32.const 100
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=9
                          i32.const 34
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=10
                          i32.const 58
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.const 11
                          i32.add
                          local.set $l8
                          i32.const 0
                          local.set $l5
                          i32.const 0
                          local.set $l7
                          block $B31
                            block $B32
                              loop $L33
                                local.get $l8
                                local.get $l5
                                i32.add
                                i32.load8_u
                                local.tee $p2
                                i32.const -48
                                i32.add
                                i32.const 255
                                i32.and
                                i32.const 9
                                i32.gt_u
                                br_if $B32
                                local.get $l5
                                i32.const 1
                                i32.add
                                local.set $l5
                                local.get $l7
                                i32.const 10
                                i32.mul
                                local.get $p2
                                i32.add
                                local.tee $p2
                                i32.const -48
                                i32.add
                                local.set $l7
                                local.get $p2
                                i32.const 65583
                                i32.le_s
                                br_if $L33
                              end
                              local.get $l6
                              local.get $l5
                              i32.add
                              i32.const 11
                              i32.add
                              local.set $l6
                              i32.const -1
                              local.set $l14
                              br $B31
                            end
                            local.get $l7
                            i32.const -1
                            local.get $l5
                            select
                            local.set $l14
                            local.get $l6
                            local.get $l5
                            i32.add
                            i32.const 11
                            i32.add
                            local.set $l6
                          end
                          local.get $l6
                          i32.load8_u
                          i32.const 44
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=1
                          i32.const 34
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=2
                          i32.const 99
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=3
                          i32.const 111
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=4
                          i32.const 117
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=5
                          i32.const 110
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=6
                          i32.const 116
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=7
                          i32.const 34
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.load8_u offset=8
                          i32.const 58
                          i32.ne
                          br_if $B26
                          local.get $l6
                          i32.const 9
                          i32.add
                          local.set $l8
                          i32.const 0
                          local.set $l5
                          i32.const 0
                          local.set $l7
                          block $B34
                            block $B35
                              loop $L36
                                local.get $l8
                                local.get $l5
                                i32.add
                                i32.load8_u
                                local.tee $p2
                                i32.const -48
                                i32.add
                                i32.const 255
                                i32.and
                                i32.const 9
                                i32.gt_u
                                br_if $B35
                                local.get $l5
                                i32.const 1
                                i32.add
                                local.set $l5
                                local.get $l7
                                i32.const 10
                                i32.mul
                                local.get $p2
                                i32.add
                                local.tee $p2
                                i32.const -48
                                i32.add
                                local.set $l7
                                local.get $p2
                                i32.const 65583
                                i32.le_s
                                br_if $L36
                              end
                              local.get $l6
                              local.get $l5
                              i32.add
                              i32.const 9
                              i32.add
                              local.set $l5
                              i32.const -1
                              local.set $l7
                              br $B34
                            end
                            local.get $l7
                            i32.const -1
                            local.get $l5
                            select
                            local.set $l7
                            local.get $l6
                            local.get $l5
                            i32.add
                            i32.const 9
                            i32.add
                            local.set $l5
                          end
                          i32.const 269246
                          local.set $p3
                          local.get $l5
                          i32.load8_u
                          i32.const 125
                          i32.ne
                          br_if $B26
                          local.get $l11
                          i32.const 0
                          i32.lt_s
                          br_if $B26
                          local.get $l11
                          local.get $l12
                          i32.ge_u
                          br_if $B26
                          local.get $l14
                          i32.const -2991
                          i32.add
                          i32.const 62543
                          i32.gt_u
                          br_if $B26
                          local.get $l7
                          i32.const -1
                          i32.add
                          i32.const 98
                          i32.gt_u
                          br_if $B26
                          block $B37
                            local.get $l4
                            i32.const 176
                            i32.add
                            local.get $l11
                            i32.const 1
                            i32.shl
                            i32.add
                            local.tee $p2
                            i32.load16_u
                            i32.eqz
                            br_if $B37
                            i32.const 269482
                            local.set $p3
                            br $B26
                          end
                          local.get $p2
                          local.get $l14
                          i32.store16
                          block $B38
                            block $B39
                              block $B40
                                local.get $l14
                                i32.const 50177
                                i32.gt_u
                                br_if $B40
                                local.get $l14
                                i32.const 2
                                i32.shl
                                i32.load offset=341440
                                br_if $B39
                              end
                              local.get $l10
                              i32.const 1
                              i32.add
                              local.set $l10
                              br $B38
                            end
                            local.get $l13
                            local.get $l9
                            local.get $l11
                            local.get $l14
                            local.get $l7
                            i32.const 0
                            call $f244
                            i32.eqz
                            br_if $B25
                          end
                          block $B41
                            local.get $l5
                            i32.load8_u offset=1
                            local.tee $l7
                            i32.const 44
                            i32.eq
                            br_if $B41
                            i32.const 269502
                            local.set $p3
                            local.get $l7
                            i32.const 93
                            i32.eq
                            br_if $B18
                            br $B26
                          end
                          local.get $l5
                          i32.const 2
                          i32.add
                          local.set $l6
                          i32.const 269502
                          local.set $p3
                          local.get $l5
                          i32.load8_u offset=2
                          local.tee $l5
                          i32.const 93
                          i32.ne
                          br_if $L27
                        end
                      end
                      i32.const 0
                      local.get $p3
                      i32.store offset=3273952
                    end
                    i32.const 0
                    local.set $l5
                    br $B0
                  end
                  i32.const 1
                  local.set $l9
                  local.get $p1
                  i32.const 1
                  i32.and
                  local.set $l5
                  i32.const 0
                  local.set $p1
                  local.get $l5
                  br_if $L17
                end
                local.get $l4
                local.get $l10
                i32.store offset=4
                local.get $l4
                local.get $p0
                i32.store
                i32.const 272918
                local.get $l4
                call $f52
                br $B9
              end
              i32.const 0
              local.set $l5
              i32.const 0
              i32.const 269887
              i32.store offset=3273952
              br $B0
            end
            i32.const 0
            local.set $l5
            i32.const 0
            i32.const 269925
            i32.store offset=3273952
            br $B0
          end
          block $B42
            local.get $l6
            i32.eqz
            br_if $B42
            local.get $l4
            local.get $l6
            i32.store offset=84
            local.get $l4
            local.get $p0
            i32.store offset=80
            i32.const 271359
            local.get $l4
            i32.const 80
            i32.add
            call $f52
            br $B9
          end
          i32.const 1
          local.set $l5
          block $B43
            local.get $p2
            i32.const 1
            i32.and
            i32.eqz
            br_if $B43
            local.get $p3
            i32.const 0
            i32.load8_u offset=1002322
            i32.store8
            local.get $l4
            local.get $p0
            i32.store offset=48
            i32.const 272513
            local.get $l4
            i32.const 48
            i32.add
            call $f52
            br $B0
          end
          i32.const 0
          local.set $l5
          block $B44
            i32.const 0
            i32.load8_u offset=3317476
            br_if $B44
            i32.const 0
            i32.const 270004
            i32.store offset=3273952
            br $B0
          end
          local.get $p3
          i32.const 0
          i32.load8_u offset=1002322
          i32.store8
          local.get $l4
          local.get $p0
          i32.store offset=64
          local.get $l4
          local.get $l7
          i32.store offset=68
          local.get $l4
          i32.const 0
          i32.load offset=3272024
          i32.store offset=72
          local.get $l4
          i32.const 0
          i32.load offset=3317472
          i32.store offset=76
          i32.const 272598
          local.get $l4
          i32.const 64
          i32.add
          call $f52
        end
        i32.const 1
        local.set $l5
        br $B0
      end
      i32.const 0
      i32.const 269904
      i32.store offset=3273952
    end
    local.get $l4
    i32.const 4880
    i32.add
    global.set $stack_pointer
    local.get $l5)

  (func $f231 (type $t8) (result i32)
    (local $l0 i32)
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
    (local $l14 i32)
    (local $l15 i32)
    global.get $stack_pointer
    i32.const 9232
    i32.sub
    local.tee $l0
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
                          i32.const 0
                          i32.load offset=341356
                          i32.const 25527352
                          i32.add
                          local.get $l0
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B10
                          local.get $l0
                          i32.load
                          i32.eqz
                          br_if $B8
                          i32.const 0
                          i32.load offset=341356
                          i32.const 25527480
                          i32.add
                          local.get $l0
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B9
                          local.get $l0
                          i32.load
                          i32.eqz
                          br_if $B8
                          i32.const 1
                          local.set $l1
                          loop $L11
                            i32.const 2300
                            i32.const 32
                            local.get $l1
                            i32.const 1
                            i32.and
                            local.tee $l2
                            select
                            local.tee $l3
                            i32.const -1
                            i32.add
                            local.set $l4
                            local.get $l3
                            local.set $l5
                            i32.const 0
                            i32.const 40000
                            local.get $l2
                            select
                            i32.const 3231896
                            i32.add
                            local.tee $l6
                            local.set $l7
                            i32.const 0
                            local.set $l8
                            loop $L12
                              block $B13
                                local.get $l6
                                local.get $l8
                                i32.const 2
                                i32.shl
                                i32.add
                                i32.load16_u
                                local.tee $l9
                                i32.eqz
                                br_if $B13
                                block $B14
                                  local.get $l9
                                  i32.const 16235
                                  i32.gt_u
                                  br_if $B14
                                  local.get $l9
                                  i32.const 2
                                  i32.shl
                                  i32.load offset=341440
                                  br_if $B13
                                end
                                i32.const 0
                                local.set $l10
                                local.get $l8
                                local.set $l1
                                block $B15
                                  block $B16
                                    local.get $l8
                                    local.get $l4
                                    i32.eq
                                    br_if $B16
                                    i32.const 0
                                    local.get $l5
                                    i32.const -2
                                    i32.and
                                    i32.sub
                                    local.set $l11
                                    local.get $l3
                                    local.get $l8
                                    i32.sub
                                    i32.const 1
                                    i32.and
                                    local.set $l12
                                    i32.const 0
                                    local.set $l10
                                    i32.const 0
                                    local.set $l13
                                    local.get $l7
                                    local.set $l1
                                    loop $L17
                                      block $B18
                                        local.get $l1
                                        i32.load
                                        local.tee $l14
                                        i32.const 65535
                                        i32.and
                                        local.get $l9
                                        i32.ne
                                        br_if $B18
                                        local.get $l1
                                        i32.const 0
                                        i32.store
                                        local.get $l14
                                        i32.const 16
                                        i32.shr_u
                                        local.get $l10
                                        i32.add
                                        local.set $l10
                                      end
                                      block $B19
                                        local.get $l1
                                        i32.const 4
                                        i32.add
                                        local.tee $l14
                                        i32.load
                                        local.tee $l15
                                        i32.const 65535
                                        i32.and
                                        local.get $l9
                                        i32.ne
                                        br_if $B19
                                        local.get $l14
                                        i32.const 0
                                        i32.store
                                        local.get $l15
                                        i32.const 16
                                        i32.shr_u
                                        local.get $l10
                                        i32.add
                                        local.set $l10
                                      end
                                      local.get $l1
                                      i32.const 8
                                      i32.add
                                      local.set $l1
                                      local.get $l11
                                      local.get $l13
                                      i32.const -2
                                      i32.add
                                      local.tee $l13
                                      i32.ne
                                      br_if $L17
                                    end
                                    local.get $l12
                                    i32.eqz
                                    br_if $B15
                                    local.get $l8
                                    local.get $l13
                                    i32.sub
                                    local.set $l1
                                  end
                                  local.get $l6
                                  local.get $l1
                                  i32.const 2
                                  i32.shl
                                  i32.add
                                  local.tee $l1
                                  i32.load
                                  local.tee $l13
                                  i32.const 65535
                                  i32.and
                                  local.get $l9
                                  i32.ne
                                  br_if $B15
                                  local.get $l1
                                  i32.const 0
                                  i32.store
                                  local.get $l13
                                  i32.const 16
                                  i32.shr_u
                                  local.get $l10
                                  i32.add
                                  local.set $l10
                                end
                                i32.const 0
                                i32.load offset=341356
                                local.set $l1
                                block $B20
                                  block $B21
                                    local.get $l2
                                    br_if $B21
                                    local.get $l1
                                    i32.const 25527480
                                    i32.add
                                    local.get $l0
                                    i32.const 4
                                    call $rm.rm_guest_read_bytes
                                    br_if $B7
                                    local.get $l0
                                    local.get $l9
                                    i32.store offset=9220
                                    local.get $l0
                                    local.get $l0
                                    i32.load
                                    i32.store offset=9216
                                    i32.const 0
                                    i32.load offset=341356
                                    i32.const 1688092
                                    i32.add
                                    local.get $l0
                                    i32.const 9216
                                    i32.add
                                    i32.const 2
                                    i32.const 0
                                    i32.const 0
                                    i32.const 0
                                    i32.const 0
                                    local.get $l0
                                    i32.const 9224
                                    i32.add
                                    local.get $l0
                                    i32.const 9228
                                    i32.add
                                    local.get $l0
                                    call $rm.rm_guest_call_fp
                                    i32.const 1
                                    i32.eq
                                    br_if $B20
                                    i32.const 2
                                    i32.const 272085
                                    i32.const 43
                                    call $rm.rm_log
                                    unreachable
                                  end
                                  local.get $l1
                                  i32.const 25527352
                                  i32.add
                                  local.get $l0
                                  i32.const 4
                                  call $rm.rm_guest_read_bytes
                                  br_if $B6
                                  local.get $l0
                                  local.get $l9
                                  i32.store offset=9212
                                  local.get $l0
                                  local.get $l0
                                  i32.load
                                  i32.store offset=9208
                                  i32.const 0
                                  i32.load offset=341356
                                  i32.const 1675336
                                  i32.add
                                  local.get $l0
                                  i32.const 9208
                                  i32.add
                                  i32.const 2
                                  i32.const 0
                                  i32.const 0
                                  i32.const 0
                                  i32.const 0
                                  local.get $l0
                                  i32.const 9224
                                  i32.add
                                  local.get $l0
                                  i32.const 9228
                                  i32.add
                                  local.get $l0
                                  call $rm.rm_guest_call_fp
                                  i32.const 1
                                  i32.ne
                                  br_if $B5
                                end
                                local.get $l0
                                i32.load offset=9224
                                local.get $l10
                                i32.lt_u
                                br_if $B4
                              end
                              local.get $l5
                              i32.const -1
                              i32.add
                              local.set $l5
                              local.get $l7
                              i32.const 4
                              i32.add
                              local.set $l7
                              local.get $l8
                              i32.const 1
                              i32.add
                              local.tee $l8
                              local.get $l3
                              i32.ne
                              br_if $L12
                            end
                            i32.const 0
                            local.set $l1
                            local.get $l2
                            br_if $L11
                          end
                          i32.const 0
                          i32.load offset=341356
                          i32.const 25527352
                          i32.add
                          local.get $l0
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B3
                          local.get $l0
                          i32.load
                          local.tee $l1
                          i32.const 26
                          i32.add
                          local.get $l0
                          i32.const 4096
                          call $rm.rm_guest_read_bytes
                          br_if $B2
                          local.get $l1
                          i32.const 4122
                          i32.add
                          local.get $l0
                          i32.const 4096
                          i32.add
                          i32.const 4096
                          call $rm.rm_guest_read_bytes
                          br_if $B2
                          local.get $l1
                          i32.const 8218
                          i32.add
                          local.get $l0
                          i32.const 8192
                          i32.add
                          i32.const 1008
                          call $rm.rm_guest_read_bytes
                          br_if $B2
                          i32.const 0
                          local.set $l1
                          loop $L22
                            block $B23
                              local.get $l0
                              local.get $l1
                              i32.add
                              local.tee $l9
                              i32.load
                              local.tee $l10
                              i32.const 65535
                              i32.and
                              local.tee $l13
                              i32.const 16235
                              i32.gt_u
                              br_if $B23
                              local.get $l10
                              i32.const 6553600
                              i32.lt_u
                              br_if $B23
                              local.get $l13
                              i32.const 2
                              i32.shl
                              i32.load offset=341440
                              br_if $B1
                            end
                            block $B24
                              local.get $l9
                              i32.const 4
                              i32.add
                              i32.load
                              local.tee $l9
                              i32.const 65535
                              i32.and
                              local.tee $l10
                              i32.const 16235
                              i32.gt_u
                              br_if $B24
                              local.get $l9
                              i32.const 6553600
                              i32.lt_u
                              br_if $B24
                              local.get $l10
                              i32.const 2
                              i32.shl
                              i32.load offset=341440
                              br_if $B1
                            end
                            local.get $l1
                            i32.const 8
                            i32.add
                            local.tee $l1
                            i32.const 9200
                            i32.ne
                            br_if $L22
                          end
                          i32.const 1
                          local.set $l1
                          br $B0
                        end
                        i32.const 2
                        i32.const 272129
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272129
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 0
                    local.set $l1
                    i32.const 0
                    i32.const 267127
                    i32.store offset=3273952
                    br $B0
                  end
                  i32.const 2
                  i32.const 272129
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272129
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272085
              i32.const 43
              call $rm.rm_log
              unreachable
            end
            i32.const 0
            local.set $l1
            i32.const 0
            i32.const 268979
            i32.store offset=3273952
            br $B0
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 0
      local.set $l1
      i32.const 0
      i32.const 267504
      i32.store offset=3273952
    end
    local.get $l0
    i32.const 9232
    i32.add
    global.set $stack_pointer
    local.get $l1)

  (func $f232 (type $t8) (result i32)
    (local $l0 i32)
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
    (local $l14 i32)
    global.get $stack_pointer
    i32.const 288
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    i32.const 0
    i32.load offset=3317504
    i32.const 0
    i32.load offset=3317484
    i32.const -1
    i32.const 0
    i32.load offset=3317480
    select
    i32.const 0
    i32.load offset=3317508
    select
    local.set $l1
    i32.const 0
    i32.load offset=3317460
    local.set $l2
    i32.const 0
    i32.load offset=3317456
    local.set $l3
    i32.const 0
    local.set $l4
    loop $L0
      local.get $l4
      local.tee $l5
      i32.const 1
      i32.add
      local.set $l4
      local.get $l3
      i32.const 0
      i32.ne
      local.get $l2
      local.get $l5
      i32.eq
      i32.and
      br_if $L0
      local.get $l1
      local.get $l5
      i32.eq
      br_if $L0
    end
    i32.const 0
    local.set $l2
    i32.const 0
    local.get $l3
    i32.const 1
    i32.add
    local.tee $l5
    i32.store offset=3425157 align=1
    i32.const 0
    i32.const 0
    i32.load offset=341100
    local.tee $l6
    i32.store8 offset=3425156
    i32.const 0
    i32.const 0
    i32.load offset=3316008
    i32.store offset=3425161 align=1
    i32.const 0
    i32.const 875580742
    i32.const 875582278
    i32.const 0
    i32.load8_u offset=1002322
    local.tee $l3
    select
    i32.store offset=3425152
    local.get $l0
    i32.const 0
    i32.store16 offset=285 align=1
    local.get $l0
    i32.const 0
    i32.store8 offset=284
    local.get $l0
    i32.const 0
    i32.store offset=280
    local.get $l0
    i64.const 0
    i64.store offset=272 align=4
    local.get $l0
    i32.const 0
    i32.store8 offset=287
    local.get $l0
    local.get $l4
    i32.const -1
    i32.add
    local.tee $l7
    i32.store offset=268
    local.get $l0
    local.get $l5
    i32.store offset=264
    i32.const 10000
    i32.const 2300
    local.get $l3
    select
    local.set $l8
    i32.const 15
    local.set $l4
    i32.const 3273956
    local.set $l5
    i32.const 0
    local.set $l9
    loop $L1
      block $B2
        local.get $l5
        i32.load
        local.tee $l3
        i32.eqz
        br_if $B2
        local.get $l4
        i32.const 3425154
        i32.add
        local.get $l3
        i32.store align=1
        local.get $l4
        i32.const 3425152
        i32.add
        local.get $l2
        i32.store16 align=1
        local.get $l9
        i32.const 1
        i32.add
        local.set $l9
        local.get $l4
        i32.const 6
        i32.add
        local.set $l4
      end
      block $B3
        local.get $l5
        i32.const 4
        i32.add
        i32.load
        local.tee $l3
        i32.eqz
        br_if $B3
        local.get $l4
        i32.const 3425154
        i32.add
        local.get $l3
        i32.store align=1
        local.get $l4
        i32.const 3425152
        i32.add
        local.get $l2
        i32.const 1
        i32.add
        i32.store16 align=1
        local.get $l9
        i32.const 1
        i32.add
        local.set $l9
        local.get $l4
        i32.const 6
        i32.add
        local.set $l4
      end
      local.get $l5
      i32.const 8
      i32.add
      local.set $l5
      local.get $l8
      local.get $l2
      i32.const 2
      i32.add
      local.tee $l2
      i32.ne
      br_if $L1
    end
    i32.const 0
    local.set $l3
    i32.const 0
    local.get $l9
    i32.store16 offset=3425165 align=1
    local.get $l4
    i32.const 2
    i32.add
    local.set $l5
    i32.const 3313960
    local.set $l2
    i32.const 0
    local.set $l9
    loop $L4
      block $B5
        local.get $l2
        i32.const -4
        i32.add
        i32.load
        local.tee $l8
        i32.eqz
        br_if $B5
        local.get $l5
        i32.const 3425154
        i32.add
        local.get $l8
        i32.store align=1
        local.get $l5
        i32.const 3425152
        i32.add
        local.get $l3
        i32.store16 align=1
        local.get $l9
        i32.const 1
        i32.add
        local.set $l9
        local.get $l5
        i32.const 6
        i32.add
        local.set $l5
      end
      block $B6
        local.get $l2
        i32.load
        local.tee $l8
        i32.eqz
        br_if $B6
        local.get $l5
        i32.const 3425154
        i32.add
        local.get $l8
        i32.store align=1
        local.get $l5
        i32.const 3425152
        i32.add
        local.get $l3
        i32.const 1
        i32.add
        i32.store16 align=1
        local.get $l9
        i32.const 1
        i32.add
        local.set $l9
        local.get $l5
        i32.const 6
        i32.add
        local.set $l5
      end
      local.get $l2
      i32.const 8
      i32.add
      local.set $l2
      local.get $l3
      i32.const 2
      i32.add
      local.tee $l3
      i32.const 32
      i32.ne
      br_if $L4
    end
    local.get $l4
    i32.const 3425152
    i32.add
    local.get $l9
    i32.store16 align=1
    i32.const 0
    local.set $l8
    local.get $l5
    i32.const 3425152
    i32.add
    i32.const 0
    i32.load offset=3314084
    local.tee $l9
    i32.store8
    block $B7
      block $B8
        local.get $l9
        i32.const 1
        i32.ge_s
        br_if $B8
        local.get $l5
        i32.const 1
        i32.add
        local.set $l5
        br $B7
      end
      i32.const 0
      local.set $l3
      i32.const 3314088
      local.set $l4
      loop $L9
        local.get $l5
        local.get $l3
        i32.add
        local.tee $l2
        i32.const 3425153
        i32.add
        local.get $l4
        i32.load
        i32.load
        i32.store16 align=1
        local.get $l2
        i32.const 3425155
        i32.add
        local.get $l4
        i32.const 4
        i32.add
        i32.load
        i32.load
        i32.store8
        local.get $l2
        i32.const 3425158
        i32.add
        local.get $l4
        i32.const 8
        i32.add
        i32.load
        i32.store align=1
        local.get $l2
        i32.const 3425157
        i32.add
        local.get $l4
        i32.const 16
        i32.add
        i32.load
        i32.store8
        local.get $l2
        i32.const 3425156
        i32.add
        local.get $l4
        i32.const 12
        i32.add
        i32.load
        i32.store8
        local.get $l4
        i32.const 20
        i32.add
        local.set $l4
        local.get $l3
        i32.const 9
        i32.add
        local.set $l3
        local.get $l9
        i32.const -1
        i32.add
        local.tee $l9
        br_if $L9
      end
      local.get $l5
      local.get $l3
      i32.add
      i32.const 1
      i32.add
      local.set $l5
    end
    local.get $l5
    i32.const 3425152
    i32.add
    i32.const 3425152
    local.get $l5
    call $f238
    i32.store align=1
    block $B10
      i32.const 3425152
      local.get $l5
      i32.const 4
      i32.add
      local.tee $l4
      local.get $l6
      local.get $l0
      i32.const 264
      i32.add
      call $f229
      i32.eqz
      br_if $B10
      local.get $l0
      local.get $l6
      i32.store offset=80
      local.get $l0
      local.get $l7
      i32.store offset=84
      block $B11
        local.get $l0
        i32.const 208
        i32.add
        local.get $l0
        i32.const 208
        i32.add
        i32.const 48
        i32.const 269082
        local.get $l0
        i32.const 80
        i32.add
        call $f51
        local.tee $l2
        call $rm.rm_save_exists
        i32.eqz
        br_if $B11
        i32.const 0
        local.set $l8
        i32.const 0
        i32.const 267412
        i32.store offset=3273952
        br $B10
      end
      i32.const 0
      local.set $l9
      i32.const 0
      local.set $l3
      i32.const 0
      local.set $l6
      block $B12
        block $B13
          local.get $l1
          i32.const 0
          i32.lt_s
          br_if $B13
          i32.const 0
          local.set $l8
          local.get $l0
          i32.const 0
          i32.load offset=341100
          i32.store offset=64
          local.get $l0
          i32.const 3317460
          i32.const 3317484
          i32.const 0
          i32.load offset=3317508
          local.tee $l6
          select
          i32.load
          i32.store offset=68
          i32.const 0
          i32.load offset=3317480
          local.set $l7
          i32.const 0
          i32.load offset=3317456
          local.set $l10
          i32.const 0
          i32.load offset=3317488
          local.set $l11
          i32.const 0
          i32.load offset=3317464
          local.set $l12
          i32.const 1011008
          local.get $l0
          i32.const 160
          i32.add
          local.get $l0
          i32.const 160
          i32.add
          i32.const 48
          i32.const 269082
          local.get $l0
          i32.const 64
          i32.add
          call $f51
          local.tee $l9
          i32.const 1011008
          i32.const 65536
          call $rm.rm_save_read
          local.tee $l3
          i32.const 0
          i32.load offset=341100
          local.tee $l13
          local.get $l0
          i32.const 88
          i32.add
          call $f229
          i32.eqz
          br_if $B10
          i32.const 267412
          local.set $l14
          local.get $l0
          i32.load offset=88
          local.get $l10
          local.get $l7
          local.get $l6
          select
          local.tee $l7
          i32.ne
          br_if $B12
          local.get $l0
          i32.load offset=96
          local.get $l12
          local.get $l11
          local.get $l6
          select
          i32.ne
          br_if $B12
          block $B14
            i32.const 0
            i32.load offset=3317508
            i32.eqz
            br_if $B14
            local.get $l0
            local.get $l1
            i32.store offset=52
            local.get $l0
            local.get $l13
            i32.store offset=48
            block $B15
              local.get $l0
              i32.const 160
              i32.add
              local.get $l0
              i32.const 160
              i32.add
              i32.const 48
              i32.const 269082
              local.get $l0
              i32.const 48
              i32.add
              call $f51
              local.tee $l9
              i32.const 1011008
              i32.const 65536
              call $rm.rm_save_read
              local.tee $l3
              i32.const 0
              i32.ge_s
              br_if $B15
              i32.const 267664
              local.set $l14
              br $B12
            end
            local.get $l3
            i32.const 0
            i32.load offset=3317508
            i32.ne
            br_if $B12
            block $B16
              local.get $l3
              i32.eqz
              br_if $B16
              i32.const 0
              local.set $l1
              loop $L17
                local.get $l1
                i32.const 1011008
                i32.add
                i32.load8_u
                local.get $l1
                i32.const 3317560
                i32.add
                i32.load8_u
                i32.ne
                br_if $B12
                local.get $l3
                local.get $l1
                i32.const 1
                i32.add
                local.tee $l1
                i32.ne
                br_if $L17
              end
            end
            local.get $l0
            i32.const 3317512
            i32.store offset=32
            local.get $l0
            i32.const 112
            i32.add
            local.get $l0
            i32.const 112
            i32.add
            i32.const 48
            i32.const 274211
            local.get $l0
            i32.const 32
            i32.add
            call $f51
            local.tee $l6
            call $rm.rm_save_exists
            i32.eqz
            br_if $B13
            i32.const 268096
            local.set $l14
            br $B12
          end
          local.get $l0
          local.get $l13
          i32.store offset=16
          local.get $l0
          local.get $l7
          i32.const 10
          i32.rem_u
          i32.store offset=20
          local.get $l0
          i32.const 112
          i32.add
          i32.const 48
          i32.const 269054
          local.get $l0
          i32.const 16
          i32.add
          call $f51
          local.set $l6
        end
        block $B18
          call $rm.rm_save_tx_begin
          i32.const 1
          i32.eq
          br_if $B18
          i32.const 0
          local.set $l8
          i32.const 0
          i32.const 268916
          i32.store offset=3273952
          br $B10
        end
        block $B19
          block $B20
            local.get $l0
            i32.const 208
            i32.add
            local.get $l2
            i32.const 3425152
            local.get $l4
            call $rm.rm_save_tx_write
            i32.const 1
            i32.ne
            br_if $B20
            block $B21
              local.get $l3
              i32.eqz
              br_if $B21
              local.get $l0
              i32.const 112
              i32.add
              local.get $l6
              i32.const 1011008
              local.get $l3
              call $rm.rm_save_tx_write
              i32.const 1
              i32.ne
              br_if $B20
              local.get $l0
              i32.const 160
              i32.add
              local.get $l9
              call $rm.rm_save_tx_delete
              i32.const 1
              i32.ne
              br_if $B20
            end
            call $rm.rm_save_tx_commit
            i32.const 1
            i32.eq
            br_if $B19
          end
          call $rm.rm_save_tx_discard
          drop
          i32.const 0
          local.set $l8
          i32.const 0
          i32.const 270442
          i32.store offset=3273952
          br $B10
        end
        block $B22
          block $B23
            local.get $l0
            i32.const 208
            i32.add
            local.get $l2
            i32.const 1011008
            i32.const 65536
            call $rm.rm_save_read
            local.get $l4
            i32.ne
            br_if $B23
            local.get $l4
            i32.eqz
            br_if $B22
            i32.const -4
            local.set $l4
            loop $L24
              local.get $l4
              i32.const 1011012
              i32.add
              i32.load8_u
              local.get $l4
              i32.const 3425156
              i32.add
              i32.load8_u
              i32.ne
              br_if $B23
              local.get $l5
              local.get $l4
              i32.const 1
              i32.add
              local.tee $l4
              i32.eq
              br_if $B22
              br $L24
            end
          end
          i32.const 0
          local.set $l8
          i32.const 0
          i32.const 270470
          i32.store offset=3273952
          br $B10
        end
        block $B25
          i32.const 0
          i32.load offset=3317508
          i32.eqz
          br_if $B25
          block $B26
            block $B27
              local.get $l0
              i32.const 112
              i32.add
              local.get $l6
              i32.const 1011008
              i32.const 65536
              call $rm.rm_save_read
              local.get $l3
              i32.ne
              br_if $B27
              local.get $l3
              i32.eqz
              br_if $B26
              i32.const 0
              local.set $l5
              loop $L28
                local.get $l5
                i32.const 1011008
                i32.add
                i32.load8_u
                local.get $l5
                i32.const 3317560
                i32.add
                i32.load8_u
                i32.ne
                br_if $B27
                local.get $l3
                local.get $l5
                i32.const 1
                i32.add
                local.tee $l5
                i32.eq
                br_if $B26
                br $L28
              end
            end
            i32.const 0
            local.set $l8
            i32.const 0
            i32.const 270495
            i32.store offset=3273952
            br $B10
          end
          i32.const 0
          i32.const 0
          i32.store offset=3317508
        end
        i32.const 0
        i32.const 0
        i64.load offset=3317472
        i64.store offset=3317496
        i32.const 0
        i32.const 0
        i64.load offset=3317464
        i64.store offset=3317488
        i32.const 0
        i32.const 0
        i64.load offset=3317456
        i64.store offset=3317480
        i32.const 0
        local.get $l0
        i64.load offset=264 align=4
        i64.store offset=3317456
        i32.const 0
        local.get $l0
        i64.load offset=272 align=4
        i64.store offset=3317464
        i32.const 0
        local.get $l0
        i64.load offset=280 align=4
        i64.store offset=3317472
        i32.const 3231896
        i32.const 3273956
        i32.const 42056
        memory.copy
        local.get $l0
        i32.const 0
        i32.load offset=341100
        i32.store
        local.get $l0
        local.get $l0
        i32.load offset=264
        i32.store offset=4
        local.get $l0
        i32.const 0
        i32.load offset=3316008
        i32.store offset=8
        i32.const 271398
        local.get $l0
        call $f52
        i32.const 1
        local.set $l8
        br $B10
      end
      i32.const 0
      local.get $l14
      i32.store offset=3273952
    end
    local.get $l0
    i32.const 288
    i32.add
    global.set $stack_pointer
    local.get $l8)

  (func $f233 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    block $B0
      local.get $p0
      i32.load8_u
      i32.eqz
      br_if $B0
      local.get $p1
      i32.const 1
      i32.add
      local.set $l2
      local.get $p1
      i32.load8_u
      local.tee $l3
      i32.const 255
      i32.and
      local.set $l4
      local.get $p0
      local.set $l5
      loop $L1
        block $B2
          local.get $l4
          br_if $B2
          local.get $p0
          i32.const 0
          i32.add
          return
        end
        i32.const 0
        local.set $p1
        local.get $l3
        local.set $l6
        block $B3
          loop $L4
            local.get $l5
            local.get $p1
            i32.add
            i32.load8_u
            local.get $l6
            i32.const 255
            i32.and
            i32.ne
            br_if $B3
            local.get $l2
            local.get $p1
            i32.add
            local.set $l6
            local.get $p1
            i32.const 1
            i32.add
            local.tee $l7
            local.set $p1
            local.get $l6
            i32.load8_u
            local.tee $l6
            br_if $L4
          end
          local.get $l5
          local.get $l7
          i32.add
          return
        end
        local.get $l5
        i32.load8_u offset=1
        local.set $p1
        local.get $l5
        i32.const 1
        i32.add
        local.set $l5
        local.get $p1
        br_if $L1
      end
    end
    i32.const 0)
