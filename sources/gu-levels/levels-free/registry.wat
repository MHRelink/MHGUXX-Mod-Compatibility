;; 等级制-允许免素材 · 猫饭、内容登记与模块初始化
  (func $meal_stamina (type $t15) (param $p0 i32)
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
                local.get $p0
                i32.const 1
                call $rm.rm_call_arg
                local.tee $l3
                i32.const -1
                i32.gt_s
                br_if $B5
                local.get $l2
                i32.const 316
                i32.add
                local.get $l1
                i32.const 6
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B4
                local.get $l1
                i32.load8_u offset=6
                local.set $l3
              end
              local.get $l2
              i32.const 312
              i32.add
              local.get $l1
              i32.const 7
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B3
              block $B6
                block $B7
                  local.get $l3
                  local.get $l1
                  i32.load8_s offset=7
                  i32.ge_s
                  br_if $B7
                  local.get $l2
                  i32.const 296
                  i32.add
                  local.get $l1
                  i32.const 8
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  local.get $l1
                  i32.load offset=8
                  local.get $l3
                  i32.add
                  local.get $l1
                  i32.const 15
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B1
                  local.get $l1
                  i32.load8_u offset=15
                  local.tee $l2
                  i32.const 2
                  i32.gt_u
                  br_if $B7
                  local.get $p0
                  local.get $l2
                  i32.const 2
                  i32.shl
                  i32.load8_s offset=274809
                  call $rm.rm_call_skip
                  i32.eqz
                  br_if $B6
                  i32.const 2
                  i32.const 272051
                  i32.const 33
                  call $rm.rm_log
                  unreachable
                end
                local.get $p0
                call $rm.rm_call_next
                br_if $B0
              end
              local.get $l1
              i32.const 16
              i32.add
              global.set $stack_pointer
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
    i32.const 272227
    i32.const 31
    call $rm.rm_log
    unreachable)

  (func $meal_apply (type $t15) (param $p0 i32)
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
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          i32.const 33
          i32.add
          local.get $l1
          i32.const 11
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B2
          local.get $l1
          i32.load8_u offset=11
          local.set $p0
          i32.const 0
          i32.load offset=341356
          i32.const 25783328
          i32.add
          local.get $l1
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          block $B3
            local.get $p0
            i32.const 2
            i32.gt_u
            br_if $B3
            local.get $l1
            i32.load offset=12
            local.tee $l2
            i32.eqz
            br_if $B3
            local.get $l2
            i32.const 32
            i32.add
            local.get $p0
            i32.const 2
            i32.shl
            i32.const 274808
            i32.add
            i32.const 4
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
    i32.const 272177
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $meal_labels (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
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
                  local.get $p0
                  i32.const 3
                  call $rm.rm_call_arg
                  i32.const 2
                  i32.gt_u
                  br_if $B6
                  i32.const 0
                  i32.load offset=341356
                  i32.const 25398228
                  i32.add
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B5
                  local.get $l1
                  i32.load offset=32
                  local.tee $l2
                  i32.eqz
                  br_if $B6
                  local.get $l2
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B4
                  local.get $l1
                  i32.load offset=32
                  local.tee $l2
                  i32.eqz
                  br_if $B6
                  local.get $p0
                  i32.const 1
                  call $rm.rm_call_arg
                  local.set $l3
                  local.get $l1
                  i64.const 979252543507
                  i64.store offset=20 align=4
                  local.get $l1
                  local.get $l2
                  i32.store offset=16
                  i32.const 0
                  i32.load offset=341356
                  i32.const 5618812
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
                  br_if $B3
                  local.get $l1
                  local.get $l1
                  i32.load offset=28
                  i32.store offset=32
                  local.get $l3
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_write_bytes
                  br_if $B2
                  local.get $p0
                  i32.const 2
                  call $rm.rm_call_arg
                  local.set $p0
                  local.get $l1
                  i64.const 992137445395
                  i64.store offset=8 align=4
                  local.get $l1
                  local.get $l2
                  i32.store offset=4
                  i32.const 0
                  i32.load offset=341356
                  i32.const 5618812
                  i32.add
                  local.get $l1
                  i32.const 4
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
                  br_if $B1
                  local.get $l1
                  local.get $l1
                  i32.load offset=28
                  i32.store offset=32
                  local.get $p0
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_write_bytes
                  br_if $B0
                end
                local.get $l1
                i32.const 48
                i32.add
                global.set $stack_pointer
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
          i32.const 272085
          i32.const 43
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
    i32.const 272177
    i32.const 49
    call $rm.rm_log
    unreachable)

;; Relink 目录与物品登记回调
  (func $registry (type $t15) (param $p0 i32)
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
    i32.const 6144
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        i32.const 0
        i32.load8_u offset=1002321
        br_if $B1
        i32.const 266602
        local.set $l2
        block $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.tee $p0
          i32.eqz
          br_if $B2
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
                                                          block $B27
                                                            block $B28
                                                              local.get $p0
                                                              i32.const 28
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 2032
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B28
                                                              local.get $l1
                                                              i32.load offset=2032
                                                              local.set $l3
                                                              local.get $p0
                                                              i32.const 44
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 2032
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B27
                                                              local.get $l1
                                                              i32.load offset=2032
                                                              local.set $p0
                                                              local.get $l3
                                                              i32.eqz
                                                              br_if $B5
                                                              local.get $p0
                                                              i32.eqz
                                                              br_if $B5
                                                              local.get $p0
                                                              i32.const 100
                                                              i32.add
                                                              local.tee $p0
                                                              local.get $l1
                                                              i32.const 2032
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B26
                                                              local.get $l1
                                                              i32.load offset=2032
                                                              i32.const 7513
                                                              i32.ne
                                                              br_if $B4
                                                              local.get $l3
                                                              i32.const 108
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 2032
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B25
                                                              local.get $l1
                                                              i32.load offset=2032
                                                              local.set $l4
                                                              local.get $l3
                                                              i32.const 100
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 2032
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B24
                                                              local.get $l4
                                                              i32.eqz
                                                              br_if $B2
                                                              i32.const 0
                                                              i32.load offset=341356
                                                              local.set $p0
                                                              local.get $l1
                                                              i32.load offset=2032
                                                              local.set $l5
                                                              local.get $l4
                                                              local.get $l1
                                                              i32.const 2032
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B23
                                                              local.get $l1
                                                              i32.load offset=2032
                                                              local.get $p0
                                                              i32.const 24374656
                                                              i32.add
                                                              local.tee $p0
                                                              i32.ne
                                                              br_if $B2
                                                              i32.const 0
                                                              i32.load8_u offset=1002322
                                                              i32.eqz
                                                              br_if $B21
                                                              block $B29
                                                                local.get $l5
                                                                i32.const -65537
                                                                i32.add
                                                                i32.const -49301
                                                                i32.lt_u
                                                                br_if $B29
                                                                local.get $l4
                                                                i32.const 4
                                                                i32.add
                                                                local.set $l6
                                                                i32.const 0
                                                                local.set $l5
                                                                loop $L30
                                                                  block $B31
                                                                    local.get $l5
                                                                    i32.const 1
                                                                    i32.shl
                                                                    local.tee $l3
                                                                    i32.load16_u offset=3316016
                                                                    local.tee $p0
                                                                    i32.const 16235
                                                                    i32.gt_u
                                                                    br_if $B31
                                                                    local.get $p0
                                                                    i32.const 2
                                                                    i32.shl
                                                                    i32.load offset=341440
                                                                    i32.eqz
                                                                    br_if $B31
                                                                    local.get $l6
                                                                    local.get $p0
                                                                    i32.const 56
                                                                    i32.mul
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 2032
                                                                    i32.add
                                                                    i32.const 52
                                                                    call $rm.rm_guest_read_bytes
                                                                    br_if $B22
                                                                    local.get $l3
                                                                    i32.const 3316016
                                                                    i32.add
                                                                    i32.load16_u
                                                                    local.tee $l7
                                                                    i32.const 2
                                                                    i32.shl
                                                                    i32.load offset=341440
                                                                    i32.const 542160
                                                                    i32.add
                                                                    local.set $l8
                                                                    i32.const 0
                                                                    local.set $p0
                                                                    block $B32
                                                                      loop $L33
                                                                        local.get $l1
                                                                        i32.const 2032
                                                                        i32.add
                                                                        local.get $p0
                                                                        i32.add
                                                                        local.tee $l4
                                                                        i32.load8_u
                                                                        local.get $l8
                                                                        local.get $p0
                                                                        i32.add
                                                                        local.tee $l3
                                                                        i32.load8_u
                                                                        i32.ne
                                                                        br_if $B32
                                                                        local.get $l4
                                                                        i32.const 1
                                                                        i32.add
                                                                        i32.load8_u
                                                                        local.get $l3
                                                                        i32.const 1
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.ne
                                                                        br_if $B32
                                                                        local.get $l4
                                                                        i32.const 2
                                                                        i32.add
                                                                        i32.load8_u
                                                                        local.get $l3
                                                                        i32.const 2
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.ne
                                                                        br_if $B32
                                                                        local.get $l4
                                                                        i32.const 3
                                                                        i32.add
                                                                        i32.load8_u
                                                                        local.get $l3
                                                                        i32.const 3
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.ne
                                                                        br_if $B32
                                                                        local.get $p0
                                                                        i32.const 4
                                                                        i32.add
                                                                        local.tee $p0
                                                                        i32.const 52
                                                                        i32.eq
                                                                        br_if $B31
                                                                        br $L33
                                                                      end
                                                                    end
                                                                    local.get $l1
                                                                    local.get $l7
                                                                    i32.store offset=144
                                                                    i32.const 273486
                                                                    local.get $l1
                                                                    i32.const 144
                                                                    i32.add
                                                                    call $f52
                                                                    br $B2
                                                                  end
                                                                  local.get $l5
                                                                  i32.const 1
                                                                  i32.add
                                                                  local.tee $l5
                                                                  i32.const 713
                                                                  i32.ne
                                                                  br_if $L30
                                                                  br $B20
                                                                end
                                                              end
                                                              local.get $l1
                                                              local.get $l5
                                                              i32.store
                                                              i32.const 268048
                                                              local.get $l1
                                                              call $f52
                                                              br $B2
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
                                              local.get $l4
                                              i32.const 0
                                              i32.load offset=341428
                                              local.tee $l8
                                              i32.eq
                                              br_if $B20
                                              block $B34
                                                local.get $l5
                                                i32.const 2991
                                                i32.eq
                                                br_if $B34
                                                local.get $l1
                                                local.get $l5
                                                i32.store offset=160
                                                i32.const 267994
                                                local.get $l1
                                                i32.const 160
                                                i32.add
                                                call $f52
                                                br $B2
                                              end
                                              block $B35
                                                local.get $l8
                                                br_if $B35
                                                i32.const 2809976
                                                call $rm.rm_guest_alloc
                                                local.set $l8
                                                i32.const 0
                                                i32.const 115265
                                                call $rm.rm_guest_alloc
                                                local.tee $l5
                                                i32.store offset=657428
                                                local.get $l8
                                                i32.eqz
                                                br_if $B2
                                                local.get $l5
                                                i32.eqz
                                                br_if $B2
                                                i32.const 0
                                                local.set $l5
                                                i32.const 0
                                                local.get $l8
                                                i32.const 8
                                                i32.add
                                                i32.store offset=341428
                                                local.get $l8
                                                i32.const 56
                                                call $f74
                                                local.get $l8
                                                i32.const 4
                                                i32.add
                                                i32.const 50178
                                                call $f74
                                                i32.const 0
                                                i32.load offset=657428
                                                i32.const 542160
                                                i32.const 115265
                                                i32.const 1
                                                call $f168
                                                local.get $l1
                                                i32.const 2032
                                                i32.add
                                                i32.const 0
                                                i32.const 4032
                                                memory.fill
                                                loop $L36
                                                  local.get $l1
                                                  i32.const 2032
                                                  i32.add
                                                  local.get $l5
                                                  i32.add
                                                  local.tee $l2
                                                  local.get $p0
                                                  i32.store
                                                  local.get $l2
                                                  i32.const 280
                                                  i32.add
                                                  local.get $p0
                                                  i32.store
                                                  local.get $l2
                                                  i32.const 224
                                                  i32.add
                                                  local.get $p0
                                                  i32.store
                                                  local.get $l2
                                                  i32.const 168
                                                  i32.add
                                                  local.get $p0
                                                  i32.store
                                                  local.get $l2
                                                  i32.const 112
                                                  i32.add
                                                  local.get $p0
                                                  i32.store
                                                  local.get $l2
                                                  i32.const 56
                                                  i32.add
                                                  local.get $p0
                                                  i32.store
                                                  local.get $l5
                                                  i32.const 336
                                                  i32.add
                                                  local.tee $l5
                                                  i32.const 4032
                                                  i32.ne
                                                  br_if $L36
                                                end
                                                i32.const 2919
                                                local.set $l5
                                                i32.const 47187
                                                local.set $p0
                                                i32.const 167496
                                                local.set $l2
                                                block $B37
                                                  block $B38
                                                    loop $L39
                                                      local.get $l2
                                                      i32.const 0
                                                      i32.load offset=341428
                                                      i32.add
                                                      local.get $l1
                                                      i32.const 2032
                                                      i32.add
                                                      local.get $p0
                                                      i32.const 72
                                                      local.get $p0
                                                      i32.const 72
                                                      i32.lt_u
                                                      select
                                                      i32.const 56
                                                      i32.mul
                                                      call $rm.rm_guest_write_bytes
                                                      br_if $B38
                                                      local.get $l2
                                                      i32.const 4032
                                                      i32.add
                                                      local.set $l2
                                                      local.get $p0
                                                      i32.const -72
                                                      i32.add
                                                      local.set $p0
                                                      local.get $l5
                                                      i32.const 72
                                                      i32.add
                                                      local.tee $l5
                                                      i32.const 50106
                                                      i32.lt_u
                                                      br_if $L39
                                                    end
                                                    i32.const -1426
                                                    local.set $p0
                                                    br $B37
                                                  end
                                                  i32.const 2
                                                  i32.const 272177
                                                  i32.const 49
                                                  call $rm.rm_log
                                                  unreachable
                                                end
                                                block $B40
                                                  loop $L41
                                                    i32.const 0
                                                    i32.load offset=341428
                                                    local.get $p0
                                                    i32.const 3317442
                                                    i32.add
                                                    i32.load16_u
                                                    local.tee $l2
                                                    i32.const 56
                                                    i32.mul
                                                    i32.add
                                                    i32.const 4
                                                    i32.add
                                                    local.get $l2
                                                    i32.const 2
                                                    i32.shl
                                                    i32.load offset=341440
                                                    i32.const 542160
                                                    i32.add
                                                    i32.const 52
                                                    call $rm.rm_guest_write_bytes
                                                    br_if $B40
                                                    local.get $p0
                                                    i32.const 2
                                                    i32.add
                                                    local.tee $p0
                                                    i32.eqz
                                                    br_if $B35
                                                    br $L41
                                                  end
                                                end
                                                i32.const 2
                                                i32.const 272177
                                                i32.const 49
                                                call $rm.rm_log
                                                unreachable
                                              end
                                              i32.const 167496
                                              local.set $l2
                                              i32.const 0
                                              local.set $p0
                                              block $B42
                                                loop $L43
                                                  local.get $l4
                                                  local.get $p0
                                                  i32.add
                                                  local.get $l1
                                                  i32.const 2032
                                                  i32.add
                                                  local.get $l2
                                                  i32.const 4096
                                                  local.get $l2
                                                  i32.const 4096
                                                  i32.lt_u
                                                  select
                                                  local.tee $l5
                                                  call $rm.rm_guest_read_bytes
                                                  br_if $B19
                                                  local.get $p0
                                                  i32.const 0
                                                  i32.load offset=341428
                                                  i32.add
                                                  local.get $l1
                                                  i32.const 2032
                                                  i32.add
                                                  local.get $l5
                                                  call $rm.rm_guest_write_bytes
                                                  br_if $B42
                                                  local.get $l2
                                                  i32.const -4096
                                                  i32.add
                                                  local.set $l2
                                                  local.get $p0
                                                  i32.const 163400
                                                  i32.lt_u
                                                  local.set $l5
                                                  local.get $p0
                                                  i32.const 4096
                                                  i32.add
                                                  local.set $p0
                                                  local.get $l5
                                                  br_if $L43
                                                end
                                                i32.const 0
                                                local.get $l3
                                                i32.store offset=341424
                                                i32.const 0
                                                local.get $l4
                                                i32.store offset=341432
                                                br $B20
                                              end
                                              i32.const 2
                                              i32.const 272177
                                              i32.const 49
                                              call $rm.rm_log
                                              unreachable
                                            end
                                            block $B44
                                              i32.const 0
                                              i32.load8_u offset=1002320
                                              br_if $B44
                                              i32.const 0
                                              i32.load offset=341356
                                              i32.const 3699936
                                              i32.add
                                              local.get $l1
                                              i32.const 2032
                                              i32.add
                                              i32.const 4
                                              call $rm.rm_guest_read_bytes
                                              br_if $B18
                                              block $B45
                                                block $B46
                                                  local.get $l1
                                                  i32.load offset=2032
                                                  i32.const -382906384
                                                  i32.ne
                                                  br_if $B46
                                                  i32.const 0
                                                  i32.load offset=341356
                                                  i32.const 3699940
                                                  i32.add
                                                  local.get $l1
                                                  i32.const 2032
                                                  i32.add
                                                  i32.const 4
                                                  call $rm.rm_guest_read_bytes
                                                  br_if $B17
                                                  local.get $l1
                                                  i32.load offset=2032
                                                  i32.const -498216940
                                                  i32.ne
                                                  br_if $B46
                                                  i32.const 0
                                                  i32.load offset=341356
                                                  i32.const 3704392
                                                  i32.add
                                                  local.get $l1
                                                  i32.const 2032
                                                  i32.add
                                                  i32.const 4
                                                  call $rm.rm_guest_read_bytes
                                                  br_if $B16
                                                  local.get $l1
                                                  i32.load offset=2032
                                                  i32.const -476053504
                                                  i32.eq
                                                  br_if $B45
                                                end
                                                i32.const 0
                                                i32.const 271557
                                                i32.const 40
                                                call $rm.rm_log
                                                i32.const 266529
                                                local.set $l2
                                                br $B2
                                              end
                                              i32.const 1
                                              local.set $l9
                                              block $B47
                                                i32.const 268698
                                                i32.const 33
                                                call $rm.rm_romfs_exists
                                                i32.const 1
                                                i32.ne
                                                br_if $B47
                                                i32.const 0
                                                i32.load offset=341356
                                                i32.const 7562132
                                                i32.add
                                                local.get $l1
                                                i32.const 2032
                                                i32.add
                                                i32.const 4
                                                call $rm.rm_guest_read_bytes
                                                br_if $B15
                                                local.get $l1
                                                i32.load offset=2032
                                                i32.const -439345139
                                                i32.eq
                                                local.set $l9
                                              end
                                              local.get $l1
                                              local.get $l9
                                              i32.store offset=2024
                                              local.get $l1
                                              i32.const 336
                                              i32.store offset=2020
                                              local.get $l1
                                              i32.const 0
                                              i32.const 15
                                              i32.const 0
                                              i32.load8_u offset=1002322
                                              local.tee $l10
                                              select
                                              local.tee $l11
                                              i32.store offset=2028
                                              local.get $l1
                                              i32.const 192
                                              i32.add
                                              i32.const 8
                                              i32.or
                                              local.set $l12
                                              i32.const 0
                                              local.set $l4
                                              i32.const 0
                                              local.set $l7
                                              loop $L48
                                                block $B49
                                                  local.get $l1
                                                  i32.const 2020
                                                  i32.add
                                                  local.get $l7
                                                  i32.const 2
                                                  i32.shl
                                                  local.tee $p0
                                                  i32.add
                                                  i32.load
                                                  local.tee $l13
                                                  i32.const 1
                                                  i32.lt_s
                                                  br_if $B49
                                                  local.get $p0
                                                  i32.load offset=314624
                                                  local.set $l14
                                                  i32.const 0
                                                  local.set $l6
                                                  loop $L50
                                                    local.get $l14
                                                    local.get $l6
                                                    i32.const 4
                                                    i32.shl
                                                    i32.add
                                                    local.tee $l3
                                                    i32.load
                                                    i32.const 0
                                                    i32.load offset=341356
                                                    i32.add
                                                    local.get $l1
                                                    i32.const 192
                                                    i32.add
                                                    local.get $l3
                                                    i32.load offset=8
                                                    call $rm.rm_guest_read_bytes
                                                    br_if $B14
                                                    block $B51
                                                      local.get $l3
                                                      i32.load
                                                      i32.const 920992
                                                      i32.ne
                                                      br_if $B51
                                                      block $B52
                                                        local.get $l1
                                                        i32.load8_u offset=192
                                                        local.get $l3
                                                        i32.load offset=12
                                                        local.tee $p0
                                                        i32.load8_u
                                                        i32.ne
                                                        br_if $B52
                                                        local.get $l1
                                                        i32.load8_u offset=193
                                                        local.get $p0
                                                        i32.load8_u offset=1
                                                        i32.ne
                                                        br_if $B52
                                                        local.get $l1
                                                        i32.load8_u offset=194
                                                        local.get $p0
                                                        i32.load8_u offset=2
                                                        i32.ne
                                                        br_if $B52
                                                        local.get $l1
                                                        i32.load8_u offset=195
                                                        local.get $p0
                                                        i32.load8_u offset=3
                                                        i32.ne
                                                        br_if $B52
                                                        local.get $l1
                                                        i32.load8_u offset=196
                                                        local.get $p0
                                                        i32.load8_u offset=4
                                                        i32.ne
                                                        br_if $B52
                                                        local.get $l1
                                                        i32.load8_u offset=197
                                                        local.get $p0
                                                        i32.load8_u offset=5
                                                        i32.ne
                                                        br_if $B52
                                                        local.get $l1
                                                        i32.load8_u offset=198
                                                        local.get $p0
                                                        i32.load8_u offset=6
                                                        i32.ne
                                                        br_if $B52
                                                        local.get $l1
                                                        i32.load8_u offset=199
                                                        local.get $p0
                                                        i32.load8_u offset=7
                                                        i32.eq
                                                        br_if $B51
                                                      end
                                                      local.get $l1
                                                      i32.load offset=196
                                                      local.set $p0
                                                      local.get $l1
                                                      i32.load offset=192
                                                      local.set $l2
                                                      local.get $l1
                                                      local.get $l12
                                                      local.get $l3
                                                      i32.load offset=8
                                                      i32.const -8
                                                      i32.add
                                                      call $f238
                                                      i32.store offset=136
                                                      local.get $l1
                                                      local.get $p0
                                                      i32.store offset=132
                                                      local.get $l1
                                                      local.get $l2
                                                      i32.store offset=128
                                                      i32.const 271435
                                                      local.get $l1
                                                      i32.const 128
                                                      i32.add
                                                      call $f52
                                                      local.get $l1
                                                      i32.load offset=192
                                                      i32.const -450891772
                                                      i32.ne
                                                      br_if $B7
                                                      local.get $p0
                                                      i32.const 3
                                                      i32.and
                                                      br_if $B7
                                                      local.get $p0
                                                      i32.const -52428800
                                                      i32.add
                                                      i32.const 12582912
                                                      i32.lt_u
                                                      local.get $p0
                                                      i32.const 267386880
                                                      i32.add
                                                      i32.const 134217728
                                                      i32.lt_u
                                                      i32.or
                                                      local.get $p0
                                                      i32.const -1048576
                                                      i32.and
                                                      i32.const 66060288
                                                      i32.eq
                                                      i32.or
                                                      i32.eqz
                                                      br_if $B7
                                                      local.get $p0
                                                      local.get $l1
                                                      i32.const 6140
                                                      i32.add
                                                      i32.const 4
                                                      call $rm.rm_guest_read_bytes
                                                      br_if $B7
                                                      local.get $l1
                                                      i32.load offset=6140
                                                      i32.const 1
                                                      i32.add
                                                      i32.const 2
                                                      i32.lt_u
                                                      br_if $B7
                                                      i32.const 65011712
                                                      local.set $l8
                                                      loop $L53
                                                        local.get $l8
                                                        local.get $l1
                                                        i32.const 2032
                                                        i32.add
                                                        i32.const 4096
                                                        call $rm.rm_guest_read_bytes
                                                        br_if $B7
                                                        i32.const 0
                                                        local.set $p0
                                                        i32.const 0
                                                        i32.load offset=341356
                                                        i32.const 8
                                                        i32.add
                                                        local.set $l4
                                                        block $B54
                                                          loop $L55
                                                            block $B56
                                                              local.get $l1
                                                              i32.const 2032
                                                              i32.add
                                                              local.get $p0
                                                              i32.add
                                                              local.tee $l2
                                                              i32.const 8
                                                              i32.add
                                                              i32.load
                                                              i32.const -450891772
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 12
                                                              i32.add
                                                              i32.load
                                                              local.get $l4
                                                              local.get $l3
                                                              i32.load
                                                              i32.add
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.load8_u
                                                              local.get $l3
                                                              i32.load offset=12
                                                              local.tee $l5
                                                              i32.load8_u
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 1
                                                              i32.add
                                                              i32.load8_u
                                                              local.get $l5
                                                              i32.load8_u offset=1
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 2
                                                              i32.add
                                                              i32.load8_u
                                                              local.get $l5
                                                              i32.load8_u offset=2
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 3
                                                              i32.add
                                                              i32.load8_u
                                                              local.get $l5
                                                              i32.load8_u offset=3
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 4
                                                              i32.add
                                                              i32.load8_u
                                                              local.get $l5
                                                              i32.load8_u offset=4
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 5
                                                              i32.add
                                                              i32.load8_u
                                                              local.get $l5
                                                              i32.load8_u offset=5
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 6
                                                              i32.add
                                                              i32.load8_u
                                                              local.get $l5
                                                              i32.load8_u offset=6
                                                              i32.ne
                                                              br_if $B56
                                                              local.get $l2
                                                              i32.const 7
                                                              i32.add
                                                              i32.load8_u
                                                              local.get $l5
                                                              i32.load8_u offset=7
                                                              i32.eq
                                                              br_if $B54
                                                            end
                                                            local.get $p0
                                                            i32.const 16
                                                            i32.add
                                                            local.tee $p0
                                                            i32.const 4096
                                                            i32.ne
                                                            br_if $L55
                                                          end
                                                          local.get $l8
                                                          i32.const 65040384
                                                          i32.lt_u
                                                          local.set $p0
                                                          local.get $l8
                                                          i32.const 4096
                                                          i32.add
                                                          local.set $l8
                                                          local.get $p0
                                                          br_if $L53
                                                          br $B7
                                                        end
                                                      end
                                                      local.get $l1
                                                      local.get $l2
                                                      i64.load
                                                      i64.store offset=192
                                                      i32.const 1
                                                      local.set $l4
                                                    end
                                                    local.get $l1
                                                    i32.const 192
                                                    i32.add
                                                    local.get $l3
                                                    i32.load offset=8
                                                    call $f238
                                                    local.get $l3
                                                    i32.load offset=4
                                                    i32.ne
                                                    br_if $B7
                                                    local.get $l6
                                                    i32.const 1
                                                    i32.add
                                                    local.tee $l6
                                                    local.get $l13
                                                    i32.ne
                                                    br_if $L50
                                                  end
                                                end
                                                local.get $l7
                                                i32.const 1
                                                i32.add
                                                local.tee $l7
                                                i32.const 3
                                                i32.ne
                                                br_if $L48
                                              end
                                              i32.const 0
                                              i32.const 268732
                                              i32.const 34
                                              call $rm.rm_romfs_exists
                                              i32.const 1
                                              i32.eq
                                              i32.store8 offset=3231884
                                              i32.const 0
                                              i32.const 268767
                                              i32.const 30
                                              call $rm.rm_romfs_exists
                                              local.tee $p0
                                              i32.const 1
                                              i32.eq
                                              i32.store8 offset=341360
                                              block $B57
                                                block $B58
                                                  block $B59
                                                    i32.const 0
                                                    i32.load8_u offset=3231884
                                                    i32.const 1
                                                    i32.ne
                                                    br_if $B59
                                                    i32.const 0
                                                    i32.const 267467
                                                    i32.const 36
                                                    call $rm.rm_log
                                                    i32.const 0
                                                    i32.load8_u offset=341360
                                                    br_if $B58
                                                    br $B57
                                                  end
                                                  local.get $p0
                                                  i32.const 1
                                                  i32.ne
                                                  br_if $B57
                                                end
                                                i32.const 0
                                                i32.const 267276
                                                i32.const 34
                                                call $rm.rm_log
                                              end
                                              i32.const 0
                                              i32.const 269846
                                              i32.const 13
                                              call $rm.rm_mod_loaded
                                              i32.const 1
                                              i32.eq
                                              i32.store8 offset=3231716
                                              block $B60
                                                i32.const 0
                                                i32.load8_u offset=1002322
                                                i32.eqz
                                                br_if $B60
                                                i32.const 0
                                                i32.const 64
                                                call $rm.rm_guest_alloc
                                                local.tee $p0
                                                i32.store offset=3231712
                                                local.get $p0
                                                i32.const 1
                                                i32.add
                                                i32.const 2
                                                i32.lt_u
                                                br_if $B60
                                                block $B61
                                                  i32.const 271827
                                                  i32.const 24
                                                  i32.const 827150661
                                                  call $f239
                                                  local.tee $l2
                                                  br_if $B61
                                                  i32.const 271522
                                                  i32.const 22
                                                  i32.const 961433687
                                                  call $f239
                                                  br_if $B61
                                                  i32.const 0
                                                  i32.const 270175
                                                  i32.const 28
                                                  call $rm.rm_log
                                                  br $B60
                                                end
                                                i32.const 0
                                                i32.const 20
                                                call $rm.rm_guest_alloc
                                                local.tee $p0
                                                i32.store offset=3231704
                                                block $B62
                                                  local.get $p0
                                                  i32.const 1
                                                  i32.add
                                                  i32.const 1
                                                  i32.gt_u
                                                  br_if $B62
                                                  i32.const 0
                                                  i32.const 0
                                                  i32.store offset=3231704
                                                  br $B60
                                                end
                                                local.get $p0
                                                i32.const 325904
                                                i32.const 20
                                                call $rm.rm_guest_write_bytes
                                                br_if $B13
                                                block $B63
                                                  local.get $l2
                                                  i32.eqz
                                                  br_if $B63
                                                  i32.const 0
                                                  i32.const 267394
                                                  i32.const 17
                                                  call $rm.rm_log
                                                  br $B60
                                                end
                                                i32.const 0
                                                i32.const 267376
                                                i32.const 17
                                                call $rm.rm_log
                                              end
                                              local.get $l1
                                              i32.const 608
                                              i32.add
                                              local.set $l5
                                              i32.const 0
                                              local.set $p0
                                              i32.const 0
                                              local.set $l2
                                              loop $L64
                                                i32.const 0
                                                i32.load offset=341356
                                                local.get $p0
                                                i32.const 308992
                                                i32.add
                                                i32.load
                                                local.tee $l8
                                                i32.add
                                                i32.const 8
                                                i32.const 0
                                                local.get $p0
                                                i32.const 5152
                                                i32.eq
                                                select
                                                local.tee $l3
                                                i32.add
                                                local.get $p0
                                                i32.const 309004
                                                i32.add
                                                i32.load
                                                local.get $l3
                                                i32.add
                                                local.get $p0
                                                i32.const 309000
                                                i32.add
                                                i32.load
                                                local.get $l3
                                                i32.sub
                                                i32.const 268235
                                                i32.const 6
                                                call $rm.rm_patch_add
                                                local.tee $l3
                                                i32.const 1
                                                i32.lt_s
                                                br_if $B9
                                                local.get $l5
                                                local.get $l3
                                                i32.store
                                                local.get $l5
                                                i32.const 4
                                                i32.add
                                                local.set $l5
                                                local.get $l2
                                                i32.const 1
                                                i32.add
                                                local.set $l2
                                                local.get $p0
                                                i32.const 16
                                                i32.add
                                                local.tee $p0
                                                i32.const 5376
                                                i32.ne
                                                br_if $L64
                                              end
                                              i32.const 336
                                              local.set $l2
                                              block $B65
                                                local.get $l9
                                                i32.eqz
                                                br_if $B65
                                                local.get $l1
                                                i32.const 1952
                                                i32.add
                                                local.set $p0
                                                i32.const 0
                                                local.set $l2
                                                loop $L66
                                                  i32.const 0
                                                  i32.load offset=341356
                                                  i32.const 7562132
                                                  i32.add
                                                  i32.const 262760
                                                  i32.const 4
                                                  i32.const 269609
                                                  i32.const 10
                                                  call $rm.rm_patch_add
                                                  local.tee $l3
                                                  i32.const 1
                                                  i32.lt_s
                                                  br_if $B10
                                                  local.get $p0
                                                  local.get $l3
                                                  i32.store
                                                  local.get $p0
                                                  i32.const 4
                                                  i32.add
                                                  local.set $p0
                                                  local.get $l9
                                                  local.get $l2
                                                  i32.const 1
                                                  i32.add
                                                  local.tee $l2
                                                  i32.ne
                                                  br_if $L66
                                                end
                                                local.get $l2
                                                i32.const 336
                                                i32.add
                                                local.set $l2
                                              end
                                              block $B67
                                                local.get $l10
                                                br_if $B67
                                                local.get $l11
                                                i32.const 4
                                                i32.shl
                                                local.set $l6
                                                local.get $l1
                                                i32.const 608
                                                i32.add
                                                local.get $l2
                                                i32.const 2
                                                i32.shl
                                                i32.add
                                                local.set $l3
                                                i32.const 0
                                                local.set $p0
                                                loop $L68
                                                  i32.const 0
                                                  i32.load offset=341356
                                                  local.get $p0
                                                  i32.const 314384
                                                  i32.add
                                                  i32.load
                                                  local.tee $l8
                                                  i32.add
                                                  local.get $p0
                                                  i32.const 314396
                                                  i32.add
                                                  i32.load
                                                  i32.const 4
                                                  i32.const 267101
                                                  i32.const 8
                                                  call $rm.rm_patch_add
                                                  local.tee $l5
                                                  i32.const 1
                                                  i32.lt_s
                                                  br_if $B9
                                                  local.get $l3
                                                  local.get $l5
                                                  i32.store
                                                  local.get $l3
                                                  i32.const 4
                                                  i32.add
                                                  local.set $l3
                                                  local.get $l2
                                                  i32.const 1
                                                  i32.add
                                                  local.set $l2
                                                  local.get $l6
                                                  local.get $p0
                                                  i32.const 16
                                                  i32.add
                                                  local.tee $p0
                                                  i32.ne
                                                  br_if $L68
                                                end
                                              end
                                              i32.const 82
                                              i32.const 79
                                              local.get $l9
                                              select
                                              local.set $l12
                                              i32.const 7
                                              i32.const 0
                                              i32.const 0
                                              i32.load8_u offset=1002322
                                              select
                                              local.tee $l3
                                              i32.const 4
                                              i32.shl
                                              local.set $l7
                                              i32.const 0
                                              i32.load offset=3231704
                                              local.set $l8
                                              i32.const 416
                                              local.set $p0
                                              i32.const 314640
                                              local.set $l5
                                              i32.const 0
                                              local.set $l6
                                              block $B69
                                                block $B70
                                                  block $B71
                                                    block $B72
                                                      block $B73
                                                        loop $L74
                                                          block $B75
                                                            block $B76
                                                              local.get $l7
                                                              local.get $p0
                                                              i32.ne
                                                              br_if $B76
                                                              local.get $l8
                                                              br_if $B76
                                                              i32.const 0
                                                              local.set $l8
                                                              br $B75
                                                            end
                                                            local.get $l5
                                                            local.get $l7
                                                            i32.add
                                                            local.tee $l8
                                                            i32.const 12
                                                            i32.add
                                                            i32.load
                                                            local.set $l14
                                                            block $B77
                                                              block $B78
                                                                local.get $l3
                                                                i32.const 53
                                                                i32.eq
                                                                br_if $B78
                                                                i32.const 0
                                                                local.set $l13
                                                                local.get $l3
                                                                i32.const 16
                                                                i32.ne
                                                                br_if $B77
                                                              end
                                                              i32.const 2
                                                              i32.const 0
                                                              local.get $l14
                                                              i32.const 11
                                                              i32.eq
                                                              select
                                                              local.set $l13
                                                            end
                                                            local.get $l8
                                                            i32.load
                                                            i32.const 0
                                                            i32.load offset=341356
                                                            i32.add
                                                            local.get $l8
                                                            i32.const 4
                                                            i32.add
                                                            i32.load
                                                            local.get $l13
                                                            local.get $l8
                                                            i32.const 8
                                                            i32.add
                                                            i32.load
                                                            local.tee $l10
                                                            local.get $l14
                                                            i32.const 0
                                                            call $rm.rm_hook_add_addr
                                                            local.tee $l8
                                                            i32.const 1
                                                            i32.lt_s
                                                            br_if $B73
                                                            local.get $l1
                                                            i32.const 256
                                                            i32.add
                                                            local.get $l6
                                                            i32.const 2
                                                            i32.shl
                                                            i32.add
                                                            local.get $l8
                                                            i32.store
                                                            local.get $l6
                                                            i32.const 1
                                                            i32.add
                                                            local.set $l6
                                                            i32.const 0
                                                            i32.load offset=3231704
                                                            local.set $l8
                                                          end
                                                          local.get $l5
                                                          i32.const 16
                                                          i32.add
                                                          local.set $l5
                                                          local.get $p0
                                                          i32.const -16
                                                          i32.add
                                                          local.set $p0
                                                          local.get $l12
                                                          local.get $l3
                                                          i32.const 1
                                                          i32.add
                                                          local.tee $l3
                                                          i32.ne
                                                          br_if $L74
                                                        end
                                                        local.get $l1
                                                        i32.const 256
                                                        i32.add
                                                        local.get $l6
                                                        i32.const 2
                                                        i32.shl
                                                        i32.add
                                                        i32.const 267802
                                                        i32.const 8
                                                        i32.const 1
                                                        i32.const 0
                                                        i32.const 267757
                                                        i32.const 11
                                                        i32.const 0
                                                        call $rm.rm_hook_add
                                                        local.tee $p0
                                                        i32.store
                                                        local.get $p0
                                                        i32.const 1
                                                        i32.lt_s
                                                        br_if $B72
                                                        local.get $l1
                                                        i32.const 256
                                                        i32.add
                                                        local.get $l6
                                                        i32.const 1
                                                        i32.add
                                                        local.tee $l3
                                                        i32.const 2
                                                        i32.shl
                                                        i32.add
                                                        i32.const 270247
                                                        i32.const 15
                                                        i32.const 1
                                                        i32.const 0
                                                        i32.const 270236
                                                        i32.const 10
                                                        i32.const 0
                                                        call $rm.rm_hook_add
                                                        local.tee $p0
                                                        i32.store
                                                        local.get $p0
                                                        i32.const 1
                                                        i32.lt_s
                                                        br_if $B71
                                                        local.get $l1
                                                        i32.const 256
                                                        i32.add
                                                        local.get $l6
                                                        i32.const 2
                                                        i32.add
                                                        local.tee $l3
                                                        i32.const 2
                                                        i32.shl
                                                        i32.add
                                                        i32.const 270080
                                                        i32.const 15
                                                        i32.const 3
                                                        i32.const 0
                                                        i32.const 270069
                                                        i32.const 10
                                                        i32.const 0
                                                        call $rm.rm_hook_add
                                                        local.tee $p0
                                                        i32.store
                                                        local.get $p0
                                                        i32.const 1
                                                        i32.lt_s
                                                        br_if $B71
                                                        block $B79
                                                          i32.const 270048
                                                          i32.const 10
                                                          i32.const 0
                                                          i32.const 270053
                                                          i32.const 5
                                                          call $rm.rm_event_add
                                                          i32.const 1
                                                          i32.ge_s
                                                          br_if $B79
                                                          local.get $l6
                                                          i32.const 3
                                                          i32.add
                                                          local.set $l3
                                                          br $B71
                                                        end
                                                        block $B80
                                                          local.get $l4
                                                          i32.const 1
                                                          i32.and
                                                          i32.eqz
                                                          br_if $B80
                                                          i32.const 0
                                                          i32.const 271875
                                                          i32.const 37
                                                          call $rm.rm_log
                                                        end
                                                        block $B81
                                                          i32.const 0
                                                          i32.load8_u offset=1002322
                                                          br_if $B81
                                                          local.get $l1
                                                          i32.const 15
                                                          i32.store offset=64
                                                          i32.const 268355
                                                          local.get $l1
                                                          i32.const 64
                                                          i32.add
                                                          call $f52
                                                        end
                                                        local.get $l1
                                                        i32.const 336
                                                        i32.store offset=48
                                                        i32.const 268383
                                                        local.get $l1
                                                        i32.const 48
                                                        i32.add
                                                        call $f52
                                                        local.get $l9
                                                        br_if $B70
                                                        i32.const 0
                                                        i32.const 268474
                                                        i32.const 22
                                                        call $rm.rm_log
                                                        br $B69
                                                      end
                                                      local.get $l1
                                                      local.get $l10
                                                      i32.store offset=80
                                                      i32.const 274155
                                                      local.get $l1
                                                      i32.const 80
                                                      i32.add
                                                      call $f52
                                                    end
                                                    local.get $l6
                                                    local.set $l3
                                                  end
                                                  local.get $l3
                                                  i32.eqz
                                                  br_if $B8
                                                  local.get $l3
                                                  i32.const 2
                                                  i32.shl
                                                  local.get $l1
                                                  i32.const 256
                                                  i32.add
                                                  i32.add
                                                  i32.const -4
                                                  i32.add
                                                  local.set $p0
                                                  loop $L82
                                                    local.get $p0
                                                    i32.load
                                                    call $rm.rm_hook_remove
                                                    drop
                                                    local.get $p0
                                                    i32.const -4
                                                    i32.add
                                                    local.set $p0
                                                    local.get $l3
                                                    i32.const -1
                                                    i32.add
                                                    local.tee $l3
                                                    br_if $L82
                                                    br $B8
                                                  end
                                                end
                                                i32.const 0
                                                i32.const 268325
                                                i32.const 29
                                                call $rm.rm_log
                                              end
                                              i32.const 0
                                              i32.const 267325
                                              i32.const 25
                                              call $rm.rm_log
                                              i32.const 0
                                              i32.const 267351
                                              i32.const 24
                                              call $rm.rm_log
                                              i32.const 0
                                              i32.const 271645
                                              i32.const 21
                                              call $rm.rm_log
                                            end
                                            block $B83
                                              block $B84
                                                i32.const 0
                                                i32.load8_u offset=1002322
                                                br_if $B84
                                                i32.const 0
                                                i32.load offset=341424
                                                local.set $p0
                                                local.get $l1
                                                i32.const 0
                                                i32.load offset=341428
                                                i32.store offset=2032
                                                local.get $p0
                                                i32.const 108
                                                i32.add
                                                local.get $l1
                                                i32.const 2032
                                                i32.add
                                                i32.const 4
                                                call $rm.rm_guest_write_bytes
                                                br_if $B12
                                                i32.const 0
                                                i32.load offset=341424
                                                local.set $p0
                                                local.get $l1
                                                i32.const 50178
                                                i32.store offset=2032
                                                local.get $p0
                                                i32.const 100
                                                i32.add
                                                local.get $l1
                                                i32.const 2032
                                                i32.add
                                                i32.const 4
                                                call $rm.rm_guest_write_bytes
                                                br_if $B11
                                                local.get $l1
                                                i32.const 713
                                                i32.store offset=32
                                                i32.const 267868
                                                local.get $l1
                                                i32.const 32
                                                i32.add
                                                call $f52
                                                br $B83
                                              end
                                              local.get $l1
                                              i32.const 684
                                              i32.store offset=16
                                              i32.const 267917
                                              local.get $l1
                                              i32.const 16
                                              i32.add
                                              call $f52
                                            end
                                            block $B85
                                              i32.const 0
                                              i32.load8_u offset=1002320
                                              br_if $B85
                                              i32.const 0
                                              i32.const 271667
                                              i32.const 57
                                              call $rm.rm_log
                                              i32.const 0
                                              i32.load8_u offset=1002320
                                              br_if $B85
                                              i32.const 0
                                              i32.const 268265
                                              i32.const 46
                                              call $rm.rm_log
                                              i32.const 0
                                              i32.load8_u offset=1002320
                                              br_if $B85
                                              i32.const 0
                                              i32.const 272259
                                              i32.const 22
                                              call $rm.rm_log
                                            end
                                            i32.const 0
                                            i32.const 1
                                            i32.store8 offset=1002320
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
                              i32.const 272177
                              i32.const 49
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
                          i32.const 272177
                          i32.const 49
                          call $rm.rm_log
                          unreachable
                        end
                        local.get $l2
                        i32.const 336
                        i32.add
                        local.set $l2
                        i32.const 7562132
                        local.set $l8
                      end
                      local.get $l1
                      local.get $l8
                      i32.store offset=96
                      i32.const 273453
                      local.get $l1
                      i32.const 96
                      i32.add
                      call $f52
                    end
                    local.get $l2
                    i32.eqz
                    br_if $B6
                    local.get $l2
                    i32.const 2
                    i32.shl
                    local.get $l1
                    i32.const 608
                    i32.add
                    i32.add
                    i32.const -4
                    i32.add
                    local.set $p0
                    loop $L86
                      local.get $p0
                      i32.load
                      call $rm.rm_patch_remove
                      drop
                      local.get $p0
                      i32.const -4
                      i32.add
                      local.set $p0
                      local.get $l2
                      i32.const -1
                      i32.add
                      local.tee $l2
                      br_if $L86
                      br $B6
                    end
                  end
                  local.get $l1
                  local.get $l3
                  i32.load
                  i32.store offset=112
                  i32.const 273415
                  local.get $l1
                  i32.const 112
                  i32.add
                  call $f52
                end
                i32.const 266529
                local.set $l2
                br $B2
              end
              block $B87
                local.get $p0
                br_if $B87
                i32.const 0
                local.set $p0
                br $B3
              end
              local.get $p0
              i32.const 100
              i32.add
              local.set $p0
            end
            local.get $p0
            local.get $l1
            i32.const 2032
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l1
            i32.load offset=2032
            local.set $p0
          end
          local.get $l1
          local.get $p0
          i32.store offset=176
          i32.const 271725
          local.get $l1
          i32.const 176
          i32.add
          call $f52
        end
        i32.const 0
        local.set $p0
        i32.const 0
        i32.const 1
        i32.store8 offset=1002321
        i32.const 2
        i32.const 269632
        i32.const 41
        call $rm.rm_log
        loop $L88
          local.get $l2
          local.get $p0
          i32.add
          local.set $l3
          local.get $p0
          i32.const 1
          i32.add
          local.tee $l4
          local.set $p0
          local.get $l3
          i32.load8_u
          br_if $L88
        end
        i32.const 2
        local.get $l2
        local.get $l4
        i32.const -1
        i32.add
        call $rm.rm_log
        i32.const 0
        local.set $p0
        loop $L89
          local.get $l2
          local.get $p0
          i32.add
          local.set $l3
          local.get $p0
          i32.const 1
          i32.add
          local.tee $l4
          local.set $p0
          local.get $l3
          i32.load8_u
          br_if $L89
        end
        i32.const 263625
        i32.const 9
        local.get $l2
        local.get $l4
        i32.const -1
        i32.add
        call $rm.rm_notify
      end
      local.get $l1
      i32.const 6144
      i32.add
      global.set $stack_pointer
      return
    end
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f238 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    i32.const 0
    local.set $l2
    block $B0
      i32.const 0
      i32.load offset=3490932
      br_if $B0
      i32.const 3490928
      local.set $l3
      i32.const 0
      local.set $l4
      loop $L1
        local.get $l3
        local.get $l4
        i32.const 30
        i32.shl
        i32.const 31
        i32.shr_s
        i32.const -306674912
        i32.and
        i32.const 0
        local.get $l4
        i32.const 1
        i32.and
        i32.sub
        i32.const -306674912
        i32.and
        local.get $l4
        i32.const 1
        i32.shr_u
        i32.xor
        local.tee $l5
        i32.const 1
        i32.shr_u
        i32.xor
        local.tee $l6
        i32.const 26
        i32.shl
        i32.const 31
        i32.shr_s
        i32.const -306674912
        i32.and
        local.get $l4
        i32.const 26
        i32.shl
        i32.const 31
        i32.shr_s
        i32.const -306674912
        i32.and
        local.get $l4
        i32.const 28
        i32.shl
        i32.const 31
        i32.shr_s
        i32.const -306674912
        i32.and
        local.get $l6
        i32.const 2
        i32.shr_u
        local.get $l4
        i32.const 29
        i32.shl
        i32.const 31
        i32.shr_s
        i32.const 1994146192
        i32.and
        i32.xor
        i32.xor
        i32.const 2
        i32.shr_u
        local.get $l4
        i32.const 27
        i32.shl
        i32.const 31
        i32.shr_s
        i32.const 1994146192
        i32.and
        i32.xor
        i32.xor
        i32.const 2
        i32.shr_u
        local.get $l5
        i32.const 26
        i32.shl
        i32.const 31
        i32.shr_s
        i32.const 1994146192
        i32.and
        i32.xor
        i32.xor
        i32.store
        local.get $l3
        i32.const 4
        i32.add
        local.set $l3
        local.get $l4
        i32.const 1
        i32.add
        local.tee $l4
        i32.const 256
        i32.ne
        br_if $L1
      end
    end
    block $B2
      local.get $p1
      i32.eqz
      br_if $B2
      i32.const -1
      local.set $l4
      block $B3
        block $B4
          local.get $p1
          i32.const 1
          i32.eq
          br_if $B4
          local.get $p1
          i32.const 1
          i32.and
          local.set $l5
          local.get $p1
          i32.const -2
          i32.and
          local.set $l3
          i32.const -1
          local.set $l4
          loop $L5
            local.get $p0
            i32.const 1
            i32.add
            i32.load8_u
            local.get $p0
            i32.load8_u
            local.get $l4
            i32.xor
            i32.const 255
            i32.and
            i32.const 2
            i32.shl
            i32.load offset=3490928
            local.get $l4
            i32.const 8
            i32.shr_u
            i32.xor
            local.tee $l4
            i32.xor
            i32.const 255
            i32.and
            i32.const 2
            i32.shl
            i32.load offset=3490928
            local.get $l4
            i32.const 8
            i32.shr_u
            i32.xor
            local.set $l4
            local.get $p0
            i32.const 2
            i32.add
            local.set $p0
            local.get $l3
            i32.const -2
            i32.add
            local.tee $l3
            br_if $L5
          end
          local.get $l5
          i32.eqz
          br_if $B3
        end
        local.get $p0
        i32.load8_u
        local.get $l4
        i32.xor
        i32.const 255
        i32.and
        i32.const 2
        i32.shl
        i32.load offset=3490928
        local.get $l4
        i32.const 8
        i32.shr_u
        i32.xor
        local.set $l4
      end
      local.get $l4
      i32.const -1
      i32.xor
      local.set $l2
    end
    local.get $l2)

  (func $f239 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    global.get $stack_pointer
    i32.const 96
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
                    block $B8
                      block $B9
                        block $B10
                          i32.const 0
                          i32.load offset=3231712
                          local.get $p0
                          local.get $p1
                          i32.const 1
                          i32.add
                          local.tee $l4
                          call $rm.rm_guest_write_bytes
                          br_if $B10
                          local.get $l3
                          i32.const -1
                          i32.store offset=8
                          local.get $l3
                          i32.const 0
                          i32.load offset=3231712
                          i32.store offset=4
                          i32.const 0
                          i32.load offset=341356
                          i32.const 8175028
                          i32.add
                          local.get $l3
                          i32.const 4
                          i32.add
                          i32.const 2
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          local.get $l3
                          i32.const 88
                          i32.add
                          local.get $l3
                          i32.const 92
                          i32.add
                          local.get $l3
                          i32.const 16
                          i32.add
                          call $rm.rm_guest_call_fp
                          i32.const 1
                          i32.ne
                          br_if $B9
                          local.get $l3
                          local.get $l3
                          i32.load offset=88
                          i32.const 2147483647
                          i32.and
                          i32.store offset=12
                          i32.const 0
                          local.set $l5
                          i32.const 0
                          i32.load offset=341356
                          i32.const 8056680
                          i32.add
                          local.get $l3
                          i32.const 12
                          i32.add
                          i32.const 1
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          local.get $l3
                          i32.const 88
                          i32.add
                          local.get $l3
                          i32.const 92
                          i32.add
                          local.get $l3
                          i32.const 16
                          i32.add
                          call $rm.rm_guest_call_fp
                          i32.const 1
                          i32.ne
                          br_if $B8
                          block $B11
                            local.get $l3
                            i32.load offset=88
                            local.tee $p1
                            i32.const 1
                            i32.add
                            i32.const 2
                            i32.lt_u
                            br_if $B11
                            local.get $p1
                            i32.const 4
                            i32.add
                            local.tee $l6
                            local.get $l3
                            i32.const 16
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B7
                            local.get $l3
                            i32.load offset=16
                            i32.eqz
                            br_if $B11
                            local.get $p1
                            i32.const 32
                            i32.add
                            local.get $l3
                            i32.const 16
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l3
                            i32.load offset=16
                            local.get $p2
                            i32.ne
                            br_if $B11
                            local.get $p1
                            i32.const 36
                            i32.add
                            local.tee $l7
                            local.get $l3
                            i32.const 16
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B5
                            local.get $l3
                            i32.load offset=16
                            i32.eqz
                            br_if $B11
                            local.get $l6
                            local.get $l3
                            i32.const 16
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B4
                            block $B12
                              block $B13
                                local.get $l3
                                i32.load offset=16
                                local.get $l3
                                i32.const 16
                                i32.add
                                local.get $l4
                                call $rm.rm_guest_read_bytes
                                br_if $B13
                                local.get $l3
                                i32.const 16
                                i32.add
                                local.set $p1
                                br $B12
                              end
                              i32.const 2
                              i32.const 272129
                              i32.const 47
                              call $rm.rm_log
                              unreachable
                            end
                            loop $L14
                              local.get $p0
                              i32.load8_u
                              local.get $p1
                              i32.load8_u
                              i32.ne
                              br_if $B11
                              local.get $p0
                              i32.const 1
                              i32.add
                              local.set $p0
                              local.get $p1
                              i32.const 1
                              i32.add
                              local.set $p1
                              local.get $l4
                              i32.const -1
                              i32.add
                              local.tee $l4
                              br_if $L14
                            end
                            local.get $l7
                            local.get $l3
                            i32.const 92
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B3
                            local.get $l3
                            i32.load offset=92
                            local.tee $p1
                            local.set $p0
                            block $B15
                              local.get $p2
                              i32.const 827150661
                              i32.ne
                              br_if $B15
                              local.get $p1
                              local.get $l3
                              i32.const 92
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B2
                              local.get $l3
                              i32.load offset=92
                              local.set $p0
                            end
                            local.get $p0
                            i32.eqz
                            br_if $B11
                            local.get $p0
                            i32.const 4
                            i32.add
                            local.get $l3
                            i32.const 92
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B1
                            i32.const 0
                            local.set $l5
                            i32.const 0
                            local.get $l3
                            i32.load offset=92
                            i32.store offset=3231720
                            local.get $p0
                            i32.const 16
                            i32.add
                            local.get $l3
                            i32.const 92
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B0
                            i32.const 0
                            local.get $l3
                            i32.load offset=92
                            local.tee $p0
                            i32.store offset=3231724
                            i32.const 0
                            i32.load offset=3231720
                            i32.eqz
                            br_if $B11
                            local.get $p0
                            i32.eqz
                            br_if $B11
                            i32.const 0
                            local.set $p0
                            block $B16
                              local.get $p2
                              i32.const 827150661
                              i32.ne
                              br_if $B16
                              local.get $p1
                              i32.const 28
                              i32.add
                              call $f65
                              local.set $p0
                            end
                            i32.const 0
                            local.get $p0
                            i32.store offset=3231708
                            i32.const 1
                            local.set $l5
                          end
                          local.get $l3
                          i32.const 96
                          i32.add
                          global.set $stack_pointer
                          local.get $l5
                          return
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
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

;; 模块入口
  (func $rmod_init (type $t8) (result i32)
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
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    i32.const 0
    call $rm.rm_game_base
    local.tee $l1
    i32.store offset=341356
    i32.const 1
    local.set $l2
    block $B0
      local.get $l1
      i32.const 2097152
      i32.ne
      br_if $B0
      i32.const 269031
      i32.const 10
      call $rm.rm_asset_size
      i32.const 115265
      i32.ne
      br_if $B0
      i32.const 269031
      i32.const 10
      i32.const 542160
      i32.const 115265
      call $rm.rm_asset_read
      i32.const 115265
      i32.ne
      br_if $B0
      i32.const 0
      i32.load8_u offset=542160
      i32.const 255
      i32.and
      i32.const 70
      i32.ne
      br_if $B0
      i32.const 0
      i32.load8_u offset=542161
      i32.const 255
      i32.and
      i32.const 82
      i32.ne
      br_if $B0
      i32.const 0
      i32.load8_u offset=542162
      i32.const 255
      i32.and
      i32.const 77
      i32.ne
      br_if $B0
      i32.const 0
      i32.load8_u offset=542163
      i32.const 255
      i32.and
      i32.const 50
      i32.ne
      br_if $B0
      i32.const 0
      i32.load16_u offset=542164
      i32.const 65535
      i32.and
      i32.const 713
      i32.ne
      br_if $B0
      i32.const 542160
      i32.const 115261
      call $f238
      i32.const 0
      i32.load offset=657421 align=1
      i32.ne
      br_if $B0
      i32.const 6
      local.set $l3
      i32.const 0
      local.set $l4
      i32.const 0
      local.set $l5
      loop $L1
        block $B2
          local.get $l3
          i32.const 115209
          i32.le_s
          br_if $B2
          i32.const 1
          local.set $l2
          br $B0
        end
        block $B3
          local.get $l3
          i32.const 542164
          i32.add
          i32.load align=1
          local.tee $l6
          i32.const -50178
          i32.add
          i32.const -47187
          i32.ge_u
          br_if $B3
          i32.const 1
          local.set $l2
          br $B0
        end
        block $B4
          local.get $l6
          i32.const 2
          i32.shl
          local.tee $l1
          i32.load offset=341440
          i32.eqz
          br_if $B4
          i32.const 1
          local.set $l2
          br $B0
        end
        local.get $l1
        i32.const 341440
        i32.add
        local.get $l3
        i32.store
        local.get $l5
        i32.const 1
        i32.shl
        local.get $l6
        i32.store16 offset=3316016
        i32.const 115261
        local.set $l2
        local.get $l3
        i32.const 52
        i32.add
        local.tee $l7
        local.set $l1
        block $B5
          local.get $l3
          i32.const 115209
          i32.eq
          br_if $B5
          loop $L6
            block $B7
              local.get $l1
              i32.const 542160
              i32.add
              i32.load8_u
              br_if $B7
              local.get $l1
              local.set $l2
              br $B5
            end
            i32.const 115261
            local.set $l2
            local.get $l1
            i32.const 1
            i32.add
            local.tee $l1
            i32.const 115261
            i32.ne
            br_if $L6
          end
        end
        block $B8
          local.get $l2
          i32.const 115261
          i32.ne
          local.get $l2
          local.get $l7
          i32.ne
          i32.and
          local.get $l2
          local.get $l7
          i32.sub
          i32.const 1024
          i32.lt_s
          i32.and
          local.tee $l1
          br_if $B8
          i32.const 1
          local.set $l2
          br $B0
        end
        local.get $l2
        local.get $l1
        i32.add
        local.tee $l8
        local.set $l7
        block $B9
          local.get $l8
          i32.const 115260
          i32.gt_s
          br_if $B9
          local.get $l8
          local.set $l1
          loop $L10
            block $B11
              local.get $l1
              i32.const 542160
              i32.add
              i32.load8_u
              br_if $B11
              local.get $l1
              local.set $l7
              br $B9
            end
            i32.const 115261
            local.set $l7
            local.get $l1
            i32.const 1
            i32.add
            local.tee $l1
            i32.const 115261
            i32.ne
            br_if $L10
          end
        end
        i32.const 1
        local.set $l2
        local.get $l7
        i32.const 115261
        i32.ne
        local.get $l7
        local.get $l8
        i32.ne
        i32.and
        local.get $l7
        local.get $l8
        i32.sub
        i32.const 1024
        i32.lt_s
        i32.and
        local.tee $l1
        i32.const 1
        i32.ne
        br_if $B0
        local.get $l7
        local.get $l1
        i32.add
        local.tee $l2
        local.set $l8
        block $B12
          local.get $l2
          i32.const 115260
          i32.gt_s
          br_if $B12
          local.get $l2
          local.set $l1
          loop $L13
            block $B14
              local.get $l1
              i32.const 542160
              i32.add
              i32.load8_u
              br_if $B14
              local.get $l1
              local.set $l8
              br $B12
            end
            i32.const 115261
            local.set $l8
            local.get $l1
            i32.const 1
            i32.add
            local.tee $l1
            i32.const 115261
            i32.ne
            br_if $L13
          end
        end
        block $B15
          local.get $l8
          i32.const 115261
          i32.ne
          local.get $l8
          local.get $l2
          i32.ne
          local.tee $l9
          i32.and
          local.get $l8
          local.get $l2
          i32.sub
          local.tee $l10
          i32.const 1024
          i32.lt_s
          i32.and
          local.tee $l1
          i32.const 1
          i32.eq
          br_if $B15
          i32.const 1
          local.set $l2
          br $B0
        end
        block $B16
          local.get $l8
          local.get $l1
          i32.add
          local.tee $l7
          i32.const 115260
          i32.le_s
          br_if $B16
          i32.const 1
          local.set $l2
          br $B0
        end
        local.get $l4
        local.get $l3
        i32.const 0
        i32.ne
        local.get $l6
        i32.const 16236
        i32.lt_u
        i32.and
        i32.add
        local.set $l4
        i32.const 115261
        local.get $l7
        i32.sub
        local.set $l3
        i32.const 0
        local.set $l1
        block $B17
          loop $L18
            local.get $l7
            local.get $l1
            i32.add
            local.tee $l2
            i32.const 542160
            i32.add
            i32.load8_u
            i32.eqz
            br_if $B17
            i32.const 1
            local.set $l2
            local.get $l3
            local.get $l1
            i32.const 1
            i32.add
            local.tee $l1
            i32.ne
            br_if $L18
            br $B0
          end
        end
        block $B19
          local.get $l1
          br_if $B19
          i32.const 1
          local.set $l2
          br $B0
        end
        block $B20
          local.get $l1
          i32.const 1023
          i32.le_s
          br_if $B20
          i32.const 1
          local.set $l2
          br $B0
        end
        local.get $l2
        i32.const 1
        i32.add
        local.set $l3
        local.get $l5
        i32.const 1
        i32.add
        local.tee $l5
        i32.const 713
        i32.ne
        br_if $L1
      end
      i32.const 115260
      local.get $l8
      local.get $l10
      i32.const 1024
      i32.lt_s
      local.tee $l2
      local.get $l9
      local.get $l8
      i32.const 115261
      i32.ne
      local.tee $l7
      local.get $l9
      local.get $l7
      i32.lt_u
      select
      local.tee $l7
      local.get $l2
      local.get $l7
      i32.lt_u
      select
      i32.add
      i32.sub
      local.set $l6
      i32.const -5
      local.set $l2
      block $B21
        block $B22
          loop $L23
            local.get $l2
            i32.const 325941
            i32.add
            i32.load16_u align=1
            local.set $l7
            local.get $l2
            i32.const 325943
            i32.add
            i32.load16_u align=1
            local.tee $l3
            i32.const 16235
            i32.gt_u
            br_if $B22
            local.get $l7
            i32.const 2991
            i32.lt_u
            local.get $l7
            local.get $l3
            i32.eq
            i32.or
            i32.eqz
            br_if $B22
            local.get $l3
            i32.const 2
            i32.shl
            i32.load offset=341440
            local.tee $l8
            i32.eqz
            br_if $B22
            local.get $l8
            i32.const 542168
            i32.add
            i32.load8_u
            local.get $l2
            i32.const 325945
            i32.add
            i32.load8_u
            i32.ne
            br_if $B22
            local.get $l2
            i32.const 5
            i32.add
            local.tee $l2
            i32.const 3484
            i32.gt_u
            br_if $B21
            br $L23
          end
        end
        local.get $l0
        local.get $l3
        i32.store offset=4
        local.get $l0
        local.get $l7
        i32.store
        i32.const 272370
        local.get $l0
        call $f52
        i32.const 1
        local.set $l2
        br $B0
      end
      block $B24
        local.get $l6
        local.get $l1
        i32.eq
        br_if $B24
        i32.const 1
        local.set $l2
        br $B0
      end
      i32.const 1
      local.set $l2
      local.get $l4
      i32.const 684
      i32.ne
      br_if $B0
      i32.const 0
      i32.const 6324
      call $rm.rm_guest_alloc
      local.tee $l1
      i32.store offset=1002140
      block $B25
        local.get $l1
        br_if $B25
        i32.const 3
        local.set $l2
        br $B0
      end
      i32.const 0
      local.get $l1
      i32.const 6240
      i32.add
      i32.store offset=1002312
      i32.const 0
      local.get $l1
      i32.const 36
      i32.add
      i32.store offset=1002316
      i32.const 2
      local.set $l2
      i32.const 269042
      i32.const 11
      call $rm.rm_asset_size
      i32.const 8664
      i32.ne
      br_if $B0
      i32.const 269042
      i32.const 11
      i32.const 1002336
      i32.const 8664
      call $rm.rm_asset_read
      i32.const 8664
      i32.ne
      br_if $B0
      i32.const 1002336
      i32.const 8664
      call $f238
      i32.const 229119322
      i32.ne
      br_if $B0
      block $B26
        block $B27
          i32.const 268409
          i32.const 12
          call $rm.rm_mod_loaded
          br_if $B27
          i32.const 269412
          i32.const 12
          call $rm.rm_mod_loaded
          br_if $B27
          i32.const 268149
          i32.const 15
          call $rm.rm_mod_loaded
          br_if $B27
          i32.const 267110
          i32.const 16
          call $rm.rm_mod_loaded
          br_if $B27
          i32.const 269175
          i32.const 25
          call $rm.rm_asset_list_count
          i32.eqz
          br_if $B26
        end
        i32.const 2
        i32.const 269682
        i32.const 64
        call $rm.rm_log
        i32.const 5
        local.set $l2
        br $B0
      end
      block $B28
        call $f241
        br_if $B28
        i32.const 2
        i32.const 270121
        i32.const 53
        call $rm.rm_log
        i32.const 6
        local.set $l2
        br $B0
      end
      block $B29
        block $B30
          i32.const 268835
          i32.const 11
          call $rm.rm_asset_size
          i32.const 262096
          i32.ne
          br_if $B30
          i32.const 268835
          i32.const 11
          i32.const 1011008
          i32.const 262096
          call $rm.rm_asset_read
          i32.const 262096
          i32.ne
          br_if $B30
          i32.const 1011008
          i32.const 262096
          call $f238
          i32.const 1571918383
          i32.eq
          br_if $B29
        end
        i32.const 2
        i32.const 268803
        i32.const 43
        call $rm.rm_log
        i32.const 5
        local.set $l2
        br $B0
      end
      block $B31
        i32.const 1011008
        i32.const 262096
        call $rm.rm_register_content
        i32.eqz
        br_if $B31
        i32.const 2
        i32.const 271253
        i32.const 77
        call $rm.rm_log
        i32.const 5
        local.set $l2
        br $B0
      end
      i32.const 0
      i32.const 1
      i32.store8 offset=1002322
      i32.const 0
      i32.const 4
      call $rm.rm_guest_alloc
      i32.store offset=341352
      i32.const 0
      i32.const 256
      call $rm.rm_guest_alloc
      i32.store offset=341388
      i32.const 0
      i32.const 256
      call $rm.rm_guest_alloc
      local.tee $l1
      i32.store offset=341372
      block $B32
        i32.const 0
        i32.load offset=341352
        br_if $B32
        i32.const 3
        local.set $l2
        br $B0
      end
      block $B33
        i32.const 0
        i32.load offset=341388
        br_if $B33
        i32.const 3
        local.set $l2
        br $B0
      end
      i32.const 3
      local.set $l2
      local.get $l1
      i32.eqz
      br_if $B0
      i32.const 0
      i32.const 4
      i32.const 0
      i32.load offset=341356
      i32.const 1652060
      i32.add
      i32.const 3
      i32.const 1
      i32.const 267118
      i32.const 8
      i32.const 0
      call $rm.rm_hook_add_addr
      i32.const 0
      i32.gt_s
      select
      local.set $l2
    end
    local.get $l0
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $l2)

  (func $f241 (type $t8) (result i32)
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
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    i32.const 0
    local.set $l1
    block $B0
      i32.const 268847
      i32.const 17
      i32.const 1011008
      i32.const 370982
      call $rm.rm_asset_read
      i32.const 370981
      i32.ne
      br_if $B0
      i32.const 1011008
      i32.const 370981
      call $f238
      i32.const 1475597405
      i32.ne
      br_if $B0
      local.get $l0
      i32.const 0
      i32.store offset=56
      local.get $l0
      i64.const 0
      i64.store offset=48
      i32.const 0
      local.set $l2
      i32.const 0
      local.set $l3
      i32.const 0
      local.set $l4
      loop $L1
        block $B2
          local.get $l4
          i32.const 3
          i32.shl
          local.tee $l1
          i32.load16_u offset=329444
          local.tee $l5
          i32.const -8193
          i32.add
          i32.const 65535
          i32.and
          i32.const 57344
          i32.ge_u
          br_if $B2
          i32.const 0
          local.set $l1
          br $B0
        end
        block $B3
          local.get $l1
          i32.load offset=329440
          local.tee $l6
          local.get $l5
          i32.add
          local.tee $l7
          i32.const 370980
          i32.le_u
          br_if $B3
          i32.const 0
          local.set $l1
          br $B0
        end
        block $B4
          local.get $l6
          i32.load8_u offset=1011008
          i32.const 123
          i32.eq
          br_if $B4
          i32.const 0
          local.set $l1
          br $B0
        end
        block $B5
          local.get $l7
          i32.const 1011007
          i32.add
          i32.load8_u
          i32.const 125
          i32.eq
          br_if $B5
          i32.const 0
          local.set $l1
          br $B0
        end
        local.get $l1
        i32.load16_u offset=329446
        local.set $l8
        local.get $l6
        i32.const 1011008
        i32.add
        local.set $l9
        i32.const 0
        local.set $l1
        local.get $l7
        i32.const 1011008
        i32.add
        i32.const 0
        i32.store8
        i32.const 3491964
        i32.const 0
        i32.const 8284
        memory.fill
        i32.const 0
        local.get $l8
        i32.store offset=3491960
        i32.const 0
        i64.const 4294975592
        i64.store offset=3491952 align=4
        i32.const 0
        i32.const 1
        i32.const 2
        local.get $l4
        i32.const 1123
        i32.lt_u
        select
        local.get $l4
        i32.const 684
        i32.lt_u
        local.tee $l10
        select
        i32.const 2
        i32.shl
        local.tee $l11
        i32.load offset=329428
        local.set $l7
        loop $L6
          local.get $l7
          local.get $l1
          i32.add
          local.set $l6
          local.get $l1
          i32.const 1
          i32.add
          local.tee $l12
          local.set $l1
          local.get $l6
          i32.load8_u
          br_if $L6
        end
        block $B7
          local.get $l12
          i32.eqz
          br_if $B7
          i32.const 3491988
          local.get $l7
          local.get $l12
          memory.copy
        end
        block $B8
          block $B9
            i32.const 3491952
            call $rm.rm_catalog_v1
            br_if $B9
            i32.const 0
            local.set $l1
            i32.const 0
            i32.const 3
            i32.store offset=3491956
            block $B10
              local.get $l5
              i32.eqz
              br_if $B10
              i32.const 3492052
              local.get $l9
              local.get $l5
              memory.copy
            end
            i32.const 3491952
            call $rm.rm_catalog_v1
            br_if $B0
            local.get $l0
            i32.const 48
            i32.add
            local.get $l11
            i32.add
            local.tee $l1
            local.get $l1
            i32.load
            i32.const 1
            i32.add
            i32.store
            local.get $l2
            local.get $l10
            local.get $l8
            i32.const -3331
            i32.add
            i32.const 65535
            i32.and
            i32.const 170
            i32.lt_u
            i32.and
            i32.add
            local.set $l2
            br $B8
          end
          i32.const 0
          i32.const 4
          i32.store offset=3491956
          block $B11
            block $B12
              i32.const 3491952
              call $rm.rm_catalog_v1
              br_if $B12
              i32.const 3492020
              local.set $l1
              br $B11
            end
            i32.const 0
            local.set $l1
            i32.const 0
            i32.const 5
            i32.store offset=3491956
            i32.const 3491952
            call $rm.rm_catalog_v1
            br_if $B0
            i32.const 270617
            local.set $l1
          end
          local.get $l0
          local.get $l1
          i32.store offset=40
          local.get $l0
          local.get $l8
          i32.store offset=36
          local.get $l0
          local.get $l7
          i32.store offset=32
          i32.const 274178
          local.get $l0
          i32.const 32
          i32.add
          call $f52
          local.get $l3
          i32.const 1
          i32.add
          local.set $l3
        end
        local.get $l4
        i32.const 1
        i32.add
        local.tee $l4
        i32.const 1455
        i32.ne
        br_if $L1
      end
      local.get $l0
      i32.const 16
      i32.add
      local.get $l3
      i32.store
      local.get $l0
      local.get $l0
      i32.load offset=48
      i32.store
      local.get $l0
      local.get $l2
      i32.store offset=4
      local.get $l0
      local.get $l0
      i64.load offset=52 align=4
      i64.store offset=8
      i32.const 272858
      local.get $l0
      call $f52
      i32.const 1
      local.set $l1
    end
    local.get $l0
    i32.const 64
    i32.add
    global.set $stack_pointer
    local.get $l1)

  (func $f242 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=341356
            i32.const 25527352
            i32.add
            local.get $l2
            i32.const 48
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B3
            local.get $l2
            local.get $p0
            i32.store offset=40
            local.get $l2
            local.get $l2
            i32.load offset=48
            local.tee $l3
            i32.store offset=36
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
            block $B4
              block $B5
                local.get $l2
                i32.load offset=44
                local.get $p1
                i32.sub
                local.tee $l4
                i32.const 1
                i32.lt_s
                br_if $B5
                local.get $l2
                local.get $l4
                i32.store offset=32
                local.get $l2
                local.get $p0
                i32.store offset=28
                local.get $l2
                local.get $l3
                i32.store offset=24
                i32.const 0
                i32.load offset=341356
                i32.const 1676724
                i32.add
                local.get $l2
                i32.const 24
                i32.add
                i32.const 3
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
                i32.eq
                br_if $B4
                i32.const 2
                i32.const 272085
                i32.const 43
                call $rm.rm_log
                unreachable
              end
              local.get $l4
              i32.const -1
              i32.gt_s
              br_if $B4
              local.get $l2
              i32.const 0
              i32.store offset=20
              local.get $l2
              local.get $p0
              i32.store offset=12
              local.get $l2
              local.get $l3
              i32.store offset=8
              local.get $l2
              i32.const 0
              local.get $l4
              i32.sub
              i32.store offset=16
              i32.const 0
              i32.load offset=341356
              i32.const 1675484
              i32.add
              local.get $l2
              i32.const 8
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
            end
            local.get $l2
            local.get $p0
            i32.store offset=4
            local.get $l2
            local.get $l3
            i32.store
            i32.const 0
            i32.load offset=341356
            i32.const 1675336
            i32.add
            local.get $l2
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
            local.set $p0
            local.get $l2
            i32.const 64
            i32.add
            global.set $stack_pointer
            local.get $p0
            local.get $p1
            i32.eq
            return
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

  (func $f243 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i64)
    (local $l10 i32)
    (local $l11 i64)
    (local $l12 i32)
    (local $l13 i32)
    local.get $p0
    i32.load16_u align=1
    local.set $l1
    i32.const 0
    local.set $l2
    i32.const 3
    local.set $l3
    i32.const -10560
    local.set $l4
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              loop $L5
                local.get $l4
                i32.const 308752
                i32.add
                i32.load
                local.get $l1
                i32.eq
                br_if $B4
                local.get $l4
                i32.const 308992
                i32.add
                i32.load
                local.get $l1
                i32.eq
                br_if $B3
                local.get $l4
                i32.const 309232
                i32.add
                i32.load
                local.get $l1
                i32.eq
                br_if $B2
                local.get $l4
                i32.const 309472
                i32.add
                i32.load
                local.get $l1
                i32.eq
                br_if $B1
                local.get $l3
                i32.const 4
                i32.add
                local.set $l3
                local.get $l2
                i32.const 4
                i32.add
                local.set $l2
                local.get $l4
                i32.const 960
                i32.add
                local.tee $l4
                br_if $L5
              end
              i32.const 0
              return
            end
            local.get $l2
            i32.const 240
            i32.mul
            i32.const 298192
            i32.add
            local.set $l4
            local.get $l3
            i32.const -3
            i32.add
            local.set $l3
            br $B0
          end
          local.get $l2
          i32.const 1
          i32.or
          i32.const 240
          i32.mul
          i32.const 298192
          i32.add
          local.set $l4
          local.get $l3
          i32.const -2
          i32.add
          local.set $l3
          br $B0
        end
        local.get $l2
        i32.const 2
        i32.or
        i32.const 240
        i32.mul
        i32.const 298192
        i32.add
        local.set $l4
        local.get $l3
        i32.const -1
        i32.add
        local.set $l3
        br $B0
      end
      local.get $l4
      i32.const 309472
      i32.add
      local.set $l4
    end
    i32.const 0
    local.set $l1
    block $B6
      i32.const 0
      i32.load offset=3423224
      local.tee $l2
      i32.const 95
      i32.gt_s
      br_if $B6
      local.get $l4
      i32.load offset=20
      local.get $p0
      i32.load8_u offset=4
      local.tee $l5
      i32.gt_s
      br_if $B6
      local.get $l4
      i32.load offset=24
      local.get $l5
      i32.lt_s
      br_if $B6
      local.get $p0
      i32.load8_u offset=3
      local.set $l6
      local.get $p0
      i32.load offset=5 align=1
      local.set $l7
      block $B7
        block $B8
          local.get $l4
          i32.load offset=48
          local.tee $l8
          local.get $p0
          i32.load8_u offset=2
          i32.ne
          br_if $B8
          local.get $l4
          i32.load offset=56
          local.get $l6
          i32.gt_s
          br_if $B8
          local.get $l4
          i32.load offset=60
          local.get $l6
          i32.lt_s
          br_if $B8
          local.get $l4
          i32.const 48
          i32.add
          local.set $p0
          br $B7
        end
        block $B9
          i64.const 1
          local.get $l3
          i64.extend_i32_u
          local.tee $l9
          i64.shl
          i64.const 17317308137480
          i64.and
          i64.const 0
          i64.ne
          local.tee $l10
          br_if $B9
          local.get $l4
          i32.load offset=72
          local.tee $l8
          local.get $p0
          i32.load8_u offset=2
          i32.ne
          br_if $B9
          local.get $l4
          i32.load offset=80
          local.get $l6
          i32.gt_s
          br_if $B9
          local.get $l4
          i32.load offset=84
          local.get $l6
          i32.lt_s
          br_if $B9
          local.get $l4
          i32.const 72
          i32.add
          local.set $p0
          br $B7
        end
        block $B10
          local.get $l10
          br_if $B10
          local.get $l4
          i32.load offset=96
          local.tee $l8
          local.get $p0
          i32.load8_u offset=2
          i32.ne
          br_if $B10
          local.get $l4
          i32.load offset=104
          local.get $l6
          i32.gt_s
          br_if $B10
          local.get $l4
          i32.load offset=108
          local.get $l6
          i32.lt_s
          br_if $B10
          local.get $l4
          i32.const 96
          i32.add
          local.set $p0
          br $B7
        end
        block $B11
          i64.const 1
          local.get $l9
          i64.shl
          local.tee $l11
          i64.const 17451883779083
          i64.and
          i64.const 0
          i64.ne
          br_if $B11
          local.get $l4
          i32.load offset=120
          local.tee $l8
          local.get $p0
          i32.load8_u offset=2
          i32.ne
          br_if $B11
          local.get $l4
          i32.load offset=128
          local.get $l6
          i32.gt_s
          br_if $B11
          local.get $l4
          i32.load offset=132
          local.get $l6
          i32.lt_s
          br_if $B11
          local.get $l4
          i32.const 120
          i32.add
          local.set $p0
          br $B7
        end
        block $B12
          local.get $l11
          i64.const 17454031262735
          i64.and
          i64.const 0
          i64.ne
          br_if $B12
          local.get $l4
          i32.load offset=144
          local.tee $l8
          local.get $p0
          i32.load8_u offset=2
          i32.ne
          br_if $B12
          local.get $l4
          i32.load offset=152
          local.get $l6
          i32.gt_s
          br_if $B12
          local.get $l4
          i32.load offset=156
          local.get $l6
          i32.lt_s
          br_if $B12
          local.get $l4
          i32.const 144
          i32.add
          local.set $p0
          br $B7
        end
        block $B13
          i64.const 1
          local.get $l9
          i64.shl
          local.tee $l9
          i64.const 17454031262735
          i64.and
          i64.const 0
          i64.ne
          br_if $B13
          local.get $l4
          i32.load offset=168
          local.tee $l8
          local.get $p0
          i32.load8_u offset=2
          i32.ne
          br_if $B13
          local.get $l4
          i32.load offset=176
          local.get $l6
          i32.gt_s
          br_if $B13
          local.get $l4
          i32.load offset=180
          local.get $l6
          i32.lt_s
          br_if $B13
          local.get $l4
          i32.const 168
          i32.add
          local.set $p0
          br $B7
        end
        block $B14
          local.get $l9
          i64.const 17592042739519
          i64.and
          i64.const 0
          i64.ne
          br_if $B14
          local.get $l4
          i32.load offset=192
          local.tee $l8
          local.get $p0
          i32.load8_u offset=2
          i32.ne
          br_if $B14
          local.get $l4
          i32.load offset=200
          local.get $l6
          i32.gt_s
          br_if $B14
          local.get $l4
          i32.load offset=204
          local.get $l6
          i32.lt_s
          br_if $B14
          local.get $l4
          i32.const 192
          i32.add
          local.set $p0
          br $B7
        end
        local.get $l3
        i32.const -8
        i32.add
        i32.const -2
        i32.lt_u
        br_if $B6
        local.get $l4
        i32.load offset=216
        local.tee $l8
        local.get $p0
        i32.load8_u offset=2
        i32.ne
        br_if $B6
        local.get $l4
        i32.load offset=224
        local.get $l6
        i32.gt_s
        br_if $B6
        local.get $l4
        i32.load offset=228
        local.get $l6
        i32.lt_s
        br_if $B6
        local.get $l4
        i32.const 216
        i32.add
        local.set $p0
      end
      block $B15
        local.get $l7
        i32.eqz
        br_if $B15
        local.get $l7
        i32.const 16
        i32.shr_u
        i32.const -1
        i32.add
        local.tee $l10
        i32.const 17
        i32.gt_u
        br_if $B6
        block $B16
          local.get $l10
          i32.const -5
          i32.add
          br_table $B6 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B6 $B16
        end
        block $B17
          local.get $l7
          i32.const 1114112
          i32.lt_u
          br_if $B17
          local.get $l7
          i32.const 65280
          i32.and
          i32.eqz
          br_if $B6
        end
        block $B18
          local.get $l3
          i32.const 10
          i32.lt_u
          br_if $B18
          local.get $l4
          i32.load offset=4
          local.get $l10
          i32.eq
          br_if $B18
          local.get $l10
          i32.const 11
          i32.ne
          br_if $B6
          local.get $l8
          i32.const 94
          i32.ne
          br_if $B6
        end
        local.get $l2
        i32.const 1
        i32.lt_s
        br_if $B15
        i32.const 0
        local.set $l12
        i32.const 3423232
        local.set $l10
        local.get $l3
        i32.const 38
        i32.lt_u
        local.set $l13
        local.get $l2
        local.set $l3
        loop $L19
          block $B20
            local.get $l7
            local.get $l10
            i32.const 4
            i32.add
            i32.load
            i32.ne
            br_if $B20
            i32.const 0
            local.set $l1
            local.get $l12
            i32.const 1
            i32.gt_s
            br_if $B6
            local.get $l12
            i32.const 1
            i32.add
            local.set $l12
            local.get $l13
            br_if $B20
            local.get $l10
            i32.load
            i32.load
            local.get $l8
            i32.eq
            br_if $B6
          end
          local.get $l10
          i32.const 20
          i32.add
          local.set $l10
          local.get $l3
          i32.const -1
          i32.add
          local.tee $l3
          br_if $L19
        end
      end
      i32.const 1
      local.set $l1
      i32.const 0
      local.get $l2
      i32.const 1
      i32.add
      i32.store offset=3423224
      local.get $l2
      i32.const 20
      i32.mul
      local.tee $l3
      i32.const 3423244
      i32.add
      local.get $l5
      i32.store
      local.get $l3
      i32.const 3423240
      i32.add
      local.get $l6
      i32.store
      local.get $l3
      i32.const 3423236
      i32.add
      local.get $l7
      i32.store
      local.get $l3
      i32.const 3423232
      i32.add
      local.get $p0
      i32.store
      local.get $l3
      i32.const 3423228
      i32.add
      local.get $l4
      i32.store
    end
    local.get $l1)

  (func $f244 (type $t12) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (param $p4 i32) (param $p5 i32) (result i32)
    block $B0
      block $B1
        local.get $p2
        i32.const 32
        i32.const 10000
        i32.const 2300
        local.get $p5
        select
        local.get $p1
        select
        i32.ge_u
        br_if $B1
        local.get $p4
        i32.eqz
        br_if $B1
        local.get $p0
        local.get $p2
        i32.const 2
        i32.shl
        i32.add
        local.tee $p2
        i32.load
        br_if $B1
        local.get $p4
        i32.const 99
        i32.const 9999
        i32.const 99
        local.get $p5
        select
        local.get $p1
        select
        i32.le_u
        br_if $B0
      end
      i32.const 0
      i32.const 268569
      i32.store offset=3273952
      i32.const 0
      return
    end
    block $B2
      block $B3
        block $B4
          local.get $p5
          i32.eqz
          br_if $B4
          local.get $p3
          i32.const 16235
          i32.gt_u
          br_if $B3
          local.get $p3
          i32.const 2
          i32.shl
          i32.load offset=341440
          i32.eqz
          br_if $B3
          br $B2
        end
        local.get $p3
        i32.const 50177
        i32.gt_u
        br_if $B3
        local.get $p3
        i32.const 2
        i32.shl
        i32.load offset=341440
        br_if $B2
      end
      i32.const 0
      i32.const 269201
      i32.store offset=3273952
      i32.const 0
      return
    end
    local.get $p2
    local.get $p4
    i32.const 16
    i32.shl
    local.get $p3
    i32.or
    i32.store
    i32.const 1)
