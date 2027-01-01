;; 等级制-允许免素材 · 技能果实、技能合并和准入检查
  (func $fruit_motion (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 48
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
    local.get $p0
    i32.const 2
    call $rm.rm_call_arg
    local.set $l4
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
                        local.get $p0
                        i32.const 5
                        call $rm.rm_call_arg
                        local.tee $l5
                        i32.const 16000
                        i32.eq
                        br_if $B9
                        local.get $l5
                        i32.const -16101
                        i32.add
                        i32.const 31
                        i32.lt_u
                        br_if $B9
                        local.get $p0
                        call $rm.rm_call_next
                        i32.eqz
                        br_if $B8
                        i32.const 2
                        i32.const 272227
                        i32.const 31
                        call $rm.rm_log
                        unreachable
                      end
                      local.get $l1
                      i32.const 255
                      i32.store16 offset=32
                      local.get $l3
                      local.get $l1
                      i32.const 32
                      i32.add
                      i32.const 2
                      call $rm.rm_guest_write_bytes
                      br_if $B7
                      local.get $l1
                      i32.const 255
                      i32.store16 offset=32
                      local.get $l4
                      local.get $l1
                      i32.const 32
                      i32.add
                      i32.const 2
                      call $rm.rm_guest_write_bytes
                      br_if $B6
                      i32.const 0
                      i32.load offset=341352
                      local.set $l6
                      local.get $l1
                      i32.const 0
                      i32.store offset=32
                      local.get $l6
                      local.get $l1
                      i32.const 32
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_write_bytes
                      br_if $B5
                      block $B10
                        block $B11
                          local.get $l2
                          local.get $l5
                          call $f71
                          i32.eqz
                          br_if $B11
                          local.get $l1
                          local.get $l2
                          i32.store offset=16
                          local.get $l1
                          i32.const 0
                          i32.load offset=341352
                          i32.store offset=24
                          local.get $l1
                          i32.const 23
                          i32.const 303
                          local.get $l5
                          i32.const 16000
                          i32.eq
                          select
                          i32.store offset=20
                          i32.const 0
                          i32.load offset=341356
                          i32.const 3117624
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
                          br_if $B4
                          local.get $l1
                          i32.load offset=28
                          br_if $B10
                        end
                        local.get $p0
                        i32.const 0
                        call $rm.rm_call_skip
                        i32.eqz
                        br_if $B8
                        i32.const 2
                        i32.const 272051
                        i32.const 33
                        call $rm.rm_log
                        unreachable
                      end
                      local.get $l1
                      i32.const 1
                      i32.store16 offset=32
                      local.get $l3
                      local.get $l1
                      i32.const 32
                      i32.add
                      i32.const 2
                      call $rm.rm_guest_write_bytes
                      br_if $B3
                      local.get $l1
                      i32.const 0
                      i32.store offset=12
                      local.get $l1
                      i64.const 70368744177664
                      i64.store offset=4 align=4
                      local.get $l1
                      local.get $l2
                      i32.store
                      i32.const 0
                      i32.load offset=341356
                      i32.const 2633560
                      i32.add
                      local.get $l1
                      i32.const 4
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
                      i32.const 109
                      i32.const 85
                      local.get $l1
                      i32.load offset=28
                      select
                      i32.store16 offset=32
                      local.get $l4
                      local.get $l1
                      i32.const 32
                      i32.add
                      i32.const 2
                      call $rm.rm_guest_write_bytes
                      br_if $B1
                      local.get $p0
                      i32.const 1
                      call $rm.rm_call_skip
                      br_if $B0
                    end
                    local.get $l1
                    i32.const 48
                    i32.add
                    global.set $stack_pointer
                    return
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
      unreachable
    end
    i32.const 2
    i32.const 272051
    i32.const 33
    call $rm.rm_log
    unreachable)

  (func $f71 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    i32.const 0
    local.set $l3
    block $B0
      block $B1
        local.get $p0
        call $f75
        i32.eqz
        br_if $B1
        local.get $p1
        call $f69
        i32.eqz
        br_if $B1
        local.get $l2
        local.get $p1
        i32.store offset=8
        local.get $l2
        local.get $p0
        i32.store offset=4
        i32.const 0
        i32.load offset=341356
        i32.const 2654524
        i32.add
        local.get $l2
        i32.const 4
        i32.add
        i32.const 2
        i32.const 0
        i32.const 0
        i32.const 0
        i32.const 0
        local.get $l2
        i32.const 12
        i32.add
        local.get $l2
        i32.const 28
        i32.add
        local.get $l2
        i32.const 16
        i32.add
        call $rm.rm_guest_call_fp
        i32.const 1
        i32.ne
        br_if $B0
        local.get $l2
        i32.load offset=12
        i32.const 0
        i32.gt_s
        local.set $l3
      end
      local.get $l2
      i32.const 32
      i32.add
      global.set $stack_pointer
      local.get $l3
      return
    end
    i32.const 2
    i32.const 272085
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $f72 (type $t15) (param $p0 i32)
    block $B0
      local.get $p0
      call $rm.rm_call_next
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272227
      i32.const 31
      call $rm.rm_log
      unreachable
    end)

  (func $f73 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    local.get $l2
    local.get $p1
    i32.store16 offset=14
    block $B0
      local.get $p0
      local.get $l2
      i32.const 14
      i32.add
      i32.const 2
      call $rm.rm_guest_write_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272177
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    local.get $l2
    i32.const 16
    i32.add
    global.set $stack_pointer)

  (func $f74 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    local.get $l2
    local.get $p1
    i32.store offset=12
    block $B0
      local.get $p0
      local.get $l2
      i32.const 12
      i32.add
      i32.const 4
      call $rm.rm_guest_write_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272177
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    local.get $l2
    i32.const 16
    i32.add
    global.set $stack_pointer)

  (func $f75 (type $t3) (param $p0 i32) (result i32)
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
          i32.eqz
          br_if $B2
          local.get $p0
          i32.const 0
          i32.load offset=341104
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 5060
          i32.add
          local.get $l1
          i32.const 8
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          i32.const 0
          local.set $l2
          local.get $l1
          i32.load offset=8
          local.tee $l3
          i32.const 0
          i32.load offset=341108
          i32.ne
          br_if $B2
          local.get $l3
          i32.const 4
          i32.add
          call $f78
          i32.eqz
          br_if $B2
          local.get $p0
          i32.const 5068
          i32.add
          local.get $l1
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l1
          i32.load offset=12
          local.set $l2
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        local.get $l2
        i32.const 1
        i32.and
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
    unreachable)

  (func $f76 (type $t17) (param $p0 i32) (param $p1 i32)
    block $B0
      local.get $p0
      local.get $p1
      call $rm.rm_call_skip
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272051
      i32.const 33
      call $rm.rm_log
      unreachable
    end)

  (func $fruit_used (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 f32)
    global.get $stack_pointer
    i32.const 112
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
                          local.get $p0
                          i32.const 0
                          call $rm.rm_call_arg
                          local.tee $l2
                          i32.const 9504
                          i32.add
                          local.get $l1
                          i32.const 72
                          i32.add
                          i32.const 2
                          call $rm.rm_guest_read_bytes
                          br_if $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  local.get $l1
                                  i32.load16_u offset=72
                                  local.tee $l3
                                  i32.const 16000
                                  i32.eq
                                  br_if $B14
                                  local.get $l3
                                  i32.const -16101
                                  i32.add
                                  i32.const 65535
                                  i32.and
                                  i32.const 30
                                  i32.gt_u
                                  br_if $B13
                                end
                                local.get $l2
                                local.get $l3
                                call $f71
                                br_if $B12
                              end
                              local.get $p0
                              call $rm.rm_call_next
                              i32.eqz
                              br_if $B11
                              i32.const 2
                              i32.const 272227
                              i32.const 31
                              call $rm.rm_log
                              unreachable
                            end
                            local.get $l1
                            local.get $l3
                            i32.store offset=100
                            local.get $l1
                            local.get $l2
                            i32.store offset=96
                            i32.const 0
                            i32.load offset=341356
                            i32.const 2654524
                            i32.add
                            local.get $l1
                            i32.const 96
                            i32.add
                            i32.const 2
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            local.get $l1
                            i32.const 104
                            i32.add
                            local.get $l1
                            i32.const 108
                            i32.add
                            local.get $l1
                            i32.const 72
                            i32.add
                            call $rm.rm_guest_call_fp
                            i32.const 1
                            i32.ne
                            br_if $B9
                            local.get $l1
                            i32.load offset=104
                            local.set $l4
                            local.get $p0
                            call $rm.rm_call_next
                            br_if $B8
                            local.get $l2
                            call $f75
                            i32.eqz
                            br_if $B11
                            local.get $l1
                            local.get $l3
                            i32.store offset=92
                            local.get $l1
                            local.get $l2
                            i32.store offset=88
                            i32.const 0
                            i32.load offset=341356
                            i32.const 2654524
                            i32.add
                            local.get $l1
                            i32.const 88
                            i32.add
                            i32.const 2
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            i32.const 0
                            local.get $l1
                            i32.const 104
                            i32.add
                            local.get $l1
                            i32.const 108
                            i32.add
                            local.get $l1
                            i32.const 72
                            i32.add
                            call $rm.rm_guest_call_fp
                            i32.const 1
                            i32.ne
                            br_if $B7
                            local.get $l1
                            local.get $l3
                            i32.store offset=16
                            local.get $l1
                            local.get $l4
                            i32.store offset=20
                            local.get $l1
                            local.get $l1
                            i32.load offset=104
                            i32.store offset=24
                            i32.const 273574
                            local.get $l1
                            i32.const 16
                            i32.add
                            call $f52
                            local.get $l1
                            i32.const 72
                            i32.add
                            call $f42
                            local.get $l2
                            local.get $l1
                            i32.load offset=72
                            i32.ne
                            br_if $B11
                            block $B15
                              local.get $l3
                              i32.const 16000
                              i32.ne
                              br_if $B15
                              local.get $l2
                              local.get $l1
                              i32.const 72
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B6
                              local.get $l1
                              i32.load offset=72
                              i32.const 940
                              i32.add
                              local.get $l1
                              i32.const 72
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B5
                              local.get $l1
                              i32.const 217
                              i32.store offset=68
                              local.get $l1
                              local.get $l2
                              i32.store offset=64
                              local.get $l1
                              i32.load offset=72
                              local.set $p0
                              i32.const 0
                              i32.load offset=341356
                              local.tee $l3
                              i32.const 2647236
                              i32.add
                              local.get $l1
                              i32.const 64
                              i32.add
                              i32.const 2
                              i32.const 0
                              i32.const 0
                              i32.const 0
                              i32.const 0
                              local.get $l1
                              i32.const 104
                              i32.add
                              local.get $l1
                              i32.const 108
                              i32.add
                              local.get $l1
                              i32.const 72
                              i32.add
                              call $rm.rm_guest_call_fp
                              i32.const 1
                              i32.ne
                              br_if $B4
                              f32.const 0x1.a5ep+15 (;=54000;)
                              local.set $l5
                              block $B16
                                local.get $l1
                                i32.load offset=104
                                i32.const 1
                                i32.eq
                                br_if $B16
                                local.get $l1
                                i32.const 319
                                i32.store offset=60
                                local.get $l1
                                local.get $l2
                                i32.store offset=56
                                i32.const 0
                                i32.load offset=341356
                                i32.const 2647236
                                i32.add
                                local.get $l1
                                i32.const 56
                                i32.add
                                i32.const 2
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                local.get $l1
                                i32.const 104
                                i32.add
                                local.get $l1
                                i32.const 108
                                i32.add
                                local.get $l1
                                i32.const 72
                                i32.add
                                call $rm.rm_guest_call_fp
                                i32.const 1
                                i32.ne
                                br_if $B3
                                local.get $l1
                                i32.load offset=104
                                i32.const 1
                                i32.eq
                                br_if $B16
                                local.get $l1
                                i32.const 218
                                i32.store offset=52
                                local.get $l1
                                local.get $l2
                                i32.store offset=48
                                i32.const 23760
                                i32.const 36000
                                i32.const 2647236
                                local.get $l1
                                i32.const 48
                                i32.add
                                i32.const 2
                                call $f57
                                i32.const 1
                                i32.eq
                                select
                                f32.convert_i32_u
                                local.set $l5
                              end
                              local.get $l1
                              local.get $l5
                              f32.store offset=72
                              local.get $l2
                              i32.const 10364
                              i32.add
                              local.get $l1
                              i32.const 72
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_write_bytes
                              br_if $B2
                              local.get $l1
                              i64.const 133143986177
                              i64.store offset=40 align=4
                              local.get $l1
                              local.get $l2
                              i32.store offset=36
                              block $B17
                                local.get $p0
                                local.get $l3
                                i32.sub
                                local.tee $p0
                                i32.const 0
                                i32.load offset=341356
                                i32.add
                                local.get $l1
                                i32.const 36
                                i32.add
                                i32.const 3
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                local.get $l1
                                i32.const 104
                                i32.add
                                local.get $l1
                                i32.const 108
                                i32.add
                                local.get $l1
                                i32.const 72
                                i32.add
                                call $rm.rm_guest_call_fp
                                i32.const 1
                                i32.ne
                                br_if $B17
                                local.get $l1
                                local.get $l5
                                f32.store offset=72
                                local.get $l2
                                i32.const 10368
                                i32.add
                                local.get $l1
                                i32.const 72
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_write_bytes
                                br_if $B2
                                local.get $l1
                                i64.const 137438953473
                                i64.store offset=40 align=4
                                local.get $l1
                                local.get $l2
                                i32.store offset=36
                                local.get $p0
                                i32.const 0
                                i32.load offset=341356
                                i32.add
                                local.get $l1
                                i32.const 36
                                i32.add
                                i32.const 3
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                local.get $l1
                                i32.const 104
                                i32.add
                                local.get $l1
                                i32.const 108
                                i32.add
                                local.get $l1
                                i32.const 72
                                i32.add
                                call $rm.rm_guest_call_fp
                                i32.const 1
                                i32.eq
                                br_if $B11
                              end
                              i32.const 2
                              i32.const 272085
                              i32.const 43
                              call $rm.rm_log
                              unreachable
                            end
                            i32.const 0
                            i32.load offset=341356
                            i32.const 25734544
                            i32.add
                            local.get $l1
                            i32.const 72
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B1
                            local.get $l1
                            i32.load offset=72
                            local.tee $p0
                            i32.eqz
                            br_if $B11
                            local.get $p0
                            i32.const 80
                            i32.add
                            local.get $l1
                            i32.const 72
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B0
                            local.get $l1
                            i32.load8_u offset=72
                            i32.const 2
                            i32.ne
                            br_if $B11
                            i32.const 0
                            local.get $l3
                            i32.store offset=341124
                            local.get $p0
                            i32.const 1
                            call $f63
                            local.get $l1
                            local.get $l3
                            i32.store
                            i32.const 273403
                            local.get $l1
                            call $f52
                          end
                          local.get $l1
                          i32.const 112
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
                      i32.const 272085
                      i32.const 43
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272227
                    i32.const 31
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
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f78 (type $t3) (param $p0 i32) (result i32)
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
          i32.const 0
          i32.load offset=341116
          i32.eqz
          br_if $B2
          i32.const 0
          local.set $l2
          local.get $p0
          i32.const 0
          i32.load offset=341108
          i32.const 4
          i32.add
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 392
          i32.add
          local.get $l1
          i32.const 8
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          i32.const 0
          local.set $l2
          local.get $l1
          i32.load offset=8
          i32.const 0
          i32.load offset=341112
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 328
          i32.add
          local.get $l1
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l1
          i32.load offset=12
          i32.const 15
          i32.ne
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

  (func $admit (type $t15) (param $p0 i32)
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
    i32.const 96
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 3
    call $rm.rm_call_arg
    local.set $l2
    local.get $p0
    i32.const 2
    call $rm.rm_call_arg
    local.set $l3
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $l4
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      local.get $l2
                      i32.const -593
                      i32.add
                      local.tee $l5
                      i32.const 50
                      i32.gt_u
                      br_if $B8
                      local.get $l5
                      local.get $l5
                      i32.const 255
                      i32.and
                      i32.const 3
                      i32.div_u
                      i32.add
                      i32.const 2
                      i32.shr_u
                      local.set $l5
                      br $B7
                    end
                    local.get $l2
                    i32.const -644
                    i32.add
                    local.tee $l5
                    i32.const 16
                    i32.gt_u
                    br_if $B6
                  end
                  local.get $p0
                  local.get $l5
                  i32.const 12
                  i32.mul
                  i32.load16_u offset=274384
                  local.get $l3
                  call $f80
                  i32.eq
                  call $rm.rm_call_set_result
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 272011
                  i32.const 39
                  call $rm.rm_log
                  unreachable
                end
                i32.const 0
                local.set $l6
                block $B9
                  block $B10
                    block $B11
                      block $B12
                        block $B13
                          block $B14
                            local.get $l2
                            i32.const 185
                            i32.gt_s
                            br_if $B14
                            i32.const 345
                            local.set $l7
                            i32.const 345
                            local.set $l8
                            local.get $l2
                            i32.const -20
                            i32.add
                            br_table $B11 $B11 $B10 $B10 $B10 $B10 $B10 $B10 $B10 $B13 $B13 $B13 $B12
                          end
                          block $B15
                            block $B16
                              block $B17
                                local.get $l2
                                i32.const -337
                                i32.add
                                br_table $B16 $B16 $B10 $B10 $B10 $B10 $B10 $B10 $B10 $B10 $B10 $B10 $B15 $B17
                              end
                              local.get $l2
                              i32.const -186
                              i32.add
                              i32.const 2
                              i32.ge_u
                              br_if $B10
                            end
                            i32.const 340
                            local.set $l7
                            i32.const 340
                            local.set $l8
                            br $B11
                          end
                          i32.const 354
                          local.set $l7
                          i32.const 354
                          local.set $l8
                          br $B11
                        end
                        i32.const 382
                        local.get $l2
                        i32.sub
                        local.set $l8
                        i32.const 353
                        local.set $l7
                        br $B11
                      end
                      local.get $l2
                      i32.const -112
                      i32.add
                      i32.const 3
                      i32.ge_u
                      br_if $B10
                      i32.const 310
                      local.set $l7
                      i32.const 355
                      local.set $l6
                      i32.const 310
                      local.set $l8
                    end
                    local.get $l4
                    i32.eqz
                    br_if $B10
                    local.get $l4
                    local.get $l1
                    i32.const 77
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l3
                    i32.const 396
                    i32.add
                    local.get $l1
                    i32.const 92
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l1
                    i32.load offset=92
                    i32.const 4
                    i32.add
                    local.set $l5
                    i32.const 0
                    local.set $l4
                    loop $L18
                      local.get $l5
                      local.get $l1
                      i32.const 92
                      i32.add
                      i32.const 2
                      call $rm.rm_guest_read_bytes
                      br_if $B2
                      block $B19
                        local.get $l1
                        i32.load16_u offset=92
                        local.tee $l9
                        i32.eqz
                        br_if $B19
                        block $B20
                          local.get $l1
                          local.get $l4
                          i32.add
                          i32.load8_u
                          i32.const 1
                          i32.ne
                          br_if $B20
                          block $B21
                            local.get $l6
                            local.get $l9
                            i32.eq
                            br_if $B21
                            local.get $l8
                            local.get $l9
                            i32.gt_u
                            br_if $B20
                            local.get $l7
                            local.get $l9
                            i32.lt_u
                            br_if $B20
                          end
                          local.get $p0
                          i32.const 0
                          call $rm.rm_call_set_result
                          i32.eqz
                          br_if $B5
                          i32.const 2
                          i32.const 272011
                          i32.const 39
                          call $rm.rm_log
                          unreachable
                        end
                        local.get $l5
                        i32.const 12
                        i32.add
                        local.set $l5
                        local.get $l4
                        i32.const 1
                        i32.add
                        local.tee $l4
                        i32.const 77
                        i32.ne
                        br_if $L18
                      end
                    end
                    local.get $l2
                    i32.const -335
                    i32.add
                    i32.const 21
                    i32.lt_u
                    br_if $B9
                    br $B5
                  end
                  local.get $l2
                  i32.const -335
                  i32.add
                  i32.const 20
                  i32.gt_u
                  br_if $B5
                end
                i32.const 1
                local.set $l5
                local.get $l3
                i32.const 1236
                i32.add
                local.get $l1
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B1
                block $B22
                  block $B23
                    local.get $l1
                    i32.load8_u
                    local.tee $l4
                    i32.const 10
                    i32.gt_u
                    br_if $B23
                    i32.const 1
                    local.get $l4
                    i32.shl
                    i32.const 1104
                    i32.and
                    br_if $B22
                  end
                  i32.const 0
                  local.set $l5
                  local.get $l2
                  i32.const -351
                  i32.add
                  i32.const -3
                  i32.gt_u
                  br_if $B22
                  local.get $l2
                  i32.const 353
                  i32.gt_u
                  br_if $B22
                  local.get $l4
                  i32.const 18
                  i32.gt_u
                  br_if $B22
                  local.get $l4
                  i32.const 5
                  i32.eq
                  br_if $B22
                  local.get $l4
                  i32.const 15
                  i32.ne
                  local.set $l5
                end
                local.get $p0
                local.get $l5
                call $rm.rm_call_set_result
                br_if $B0
              end
              local.get $l1
              i32.const 96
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
    i32.const 272011
    i32.const 39
    call $rm.rm_log
    unreachable)

  (func $f80 (type $t3) (param $p0 i32) (result i32)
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
            block $B4
              block $B5
                local.get $p0
                i32.eqz
                br_if $B5
                local.get $p0
                i32.const 0
                i32.load offset=3108164
                i32.eq
                br_if $B5
                local.get $p0
                i32.const 0
                i32.load offset=341108
                i32.ne
                br_if $B4
              end
              local.get $p0
              call $f59
              local.set $l2
              br $B3
            end
            local.get $p0
            i32.const 24
            i32.add
            call $f82
            local.tee $l2
            i32.const -16
            i32.add
            i32.const 3
            i32.lt_u
            br_if $B3
            block $B6
              local.get $l2
              i32.const -1
              i32.ne
              br_if $B6
              i32.const 0
              i32.load offset=3108164
              i32.eqz
              br_if $B6
              i32.const 0
              i32.load offset=341356
              i32.const 25713496
              i32.add
              local.get $l1
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B2
              block $B7
                local.get $p0
                local.get $l1
                i32.load
                i32.const 124
                i32.add
                i32.ne
                br_if $B7
                local.get $p0
                call $f59
                local.set $l2
                br $B3
              end
              local.get $l1
              call $f42
              local.get $p0
              i32.const 28
              i32.add
              local.tee $l2
              local.get $l1
              i32.const 14
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l1
              i32.load16_u offset=14
              i32.const 31
              i32.and
              i32.const -7
              i32.add
              i32.const 14
              i32.gt_u
              br_if $B6
              local.get $l1
              i32.load offset=4
              local.tee $l3
              i32.const 0
              i32.load offset=3108164
              i32.ne
              br_if $B6
              local.get $p0
              i32.const 1292
              i32.add
              call $f65
              local.get $l1
              i32.load
              i32.ne
              br_if $B6
              local.get $p0
              i32.const 8
              i32.add
              call $f67
              local.get $l3
              i32.const 8
              i32.add
              call $f67
              i32.ne
              br_if $B6
              local.get $l2
              call $f65
              local.get $l3
              i32.const 28
              i32.add
              call $f65
              i32.ne
              br_if $B6
              local.get $p0
              i32.const 1236
              i32.add
              call $f66
              local.get $l3
              i32.const 1236
              i32.add
              call $f66
              i32.ne
              br_if $B6
              local.get $l3
              call $f43
              i32.const 0
              i32.load offset=3108168
              i32.ne
              br_if $B6
              i32.const 0
              i32.load offset=3108172
              local.set $l2
              br $B3
            end
            local.get $p0
            i32.const 1236
            i32.add
            local.get $l1
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l1
            i32.load8_u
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

  (func $f81 (type $t17) (param $p0 i32) (param $p1 i32)
    block $B0
      local.get $p0
      local.get $p1
      call $rm.rm_call_set_result
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272011
      i32.const 39
      call $rm.rm_log
      unreachable
    end)

  (func $f82 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const -1
    local.set $l2
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=3231704
            local.tee $l3
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load offset=3231708
            local.tee $l4
            i32.eqz
            br_if $B3
            i32.const 0
            local.set $l2
            local.get $l3
            local.get $l4
            i32.const 0
            i32.load offset=3231712
            local.tee $l5
            i32.const 32
            i32.add
            local.tee $l6
            local.get $p0
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            call $rm.rm_guest_exec
            i32.const 1
            i32.ne
            br_if $B3
            local.get $l6
            local.get $l1
            i32.const 11
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load8_u offset=11
            br_if $B3
            local.get $l5
            i32.const 34
            i32.add
            local.get $l1
            i32.const 12
            i32.add
            i32.const 2
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            i32.load16_u offset=12
            local.set $l2
            local.get $l5
            i32.const 36
            i32.add
            local.get $l1
            i32.const 14
            i32.add
            i32.const 2
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l2
            i32.const 65534
            i32.and
            i32.const 216
            i32.ne
            br_if $B3
            i32.const 0
            i32.load8_u offset=3231716
            i32.const 1
            i32.and
            i32.eqz
            br_if $B3
            local.get $l2
            i32.const -200
            i32.add
            local.get $l2
            local.get $l2
            i32.const 52000
            i32.or
            local.get $l1
            i32.load16_u offset=14
            i32.eq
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

  (func $f83 (type $t2) (param $p0 i32) (param $p1 i32) (param $p2 i32)
    block $B0
      local.get $p0
      local.get $p1
      local.get $p2
      call $rm.rm_guest_read_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end)

  (func $merge (type $t15) (param $p0 i32)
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
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      local.tee $l2
      br_if $B0
      local.get $p0
      i32.const 2
      call $rm.rm_call_arg
      i32.const 4
      i32.add
      local.set $l2
    end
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
                                                        block $B27
                                                          block $B28
                                                            block $B29
                                                              block $B30
                                                                block $B31
                                                                  block $B32
                                                                    block $B33
                                                                      block $B34
                                                                        block $B35
                                                                          block $B36
                                                                            block $B37
                                                                              block $B38
                                                                                local.get $l2
                                                                                i32.const 5
                                                                                i32.lt_u
                                                                                br_if $B38
                                                                                local.get $l2
                                                                                i32.const 392
                                                                                i32.add
                                                                                local.get $l1
                                                                                i32.const 12
                                                                                i32.add
                                                                                i32.const 4
                                                                                call $rm.rm_guest_read_bytes
                                                                                br_if $B37
                                                                                local.get $l1
                                                                                i32.load offset=12
                                                                                local.tee $p0
                                                                                i32.eqz
                                                                                br_if $B38
                                                                                local.get $l2
                                                                                call $f85
                                                                                local.set $l3
                                                                                local.get $p0
                                                                                i32.const 1029
                                                                                i32.add
                                                                                local.tee $l4
                                                                                local.get $l1
                                                                                i32.const 12
                                                                                i32.add
                                                                                i32.const 1
                                                                                call $rm.rm_guest_read_bytes
                                                                                br_if $B36
                                                                                block $B39
                                                                                  block $B40
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 4
                                                                                    i32.and
                                                                                    br_if $B40
                                                                                    local.get $l3
                                                                                    i32.const -30
                                                                                    i32.add
                                                                                    local.tee $l5
                                                                                    i32.const 9
                                                                                    i32.gt_u
                                                                                    br_if $B39
                                                                                    i32.const 1
                                                                                    local.get $l5
                                                                                    i32.shl
                                                                                    i32.const 515
                                                                                    i32.and
                                                                                    i32.eqz
                                                                                    br_if $B39
                                                                                  end
                                                                                  local.get $l4
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B35
                                                                                  local.get $l1
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 32
                                                                                  i32.or
                                                                                  i32.store8 offset=12
                                                                                  local.get $l4
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_write_bytes
                                                                                  br_if $B34
                                                                                  local.get $p0
                                                                                  i32.const 1009
                                                                                  i32.add
                                                                                  local.tee $l5
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B33
                                                                                  local.get $l1
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 128
                                                                                  i32.or
                                                                                  i32.store8 offset=12
                                                                                  local.get $l5
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_write_bytes
                                                                                  br_if $B32
                                                                                  local.get $p0
                                                                                  i32.const 1010
                                                                                  i32.add
                                                                                  local.tee $l5
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B31
                                                                                  local.get $l1
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 254
                                                                                  i32.and
                                                                                  i32.store8 offset=12
                                                                                  local.get $l5
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_write_bytes
                                                                                  br_if $B30
                                                                                end
                                                                                block $B41
                                                                                  local.get $l3
                                                                                  i32.const 39
                                                                                  i32.ne
                                                                                  br_if $B41
                                                                                  local.get $l4
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B29
                                                                                  local.get $l1
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 64
                                                                                  i32.or
                                                                                  i32.store8 offset=12
                                                                                  local.get $l4
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_write_bytes
                                                                                  br_if $B28
                                                                                end
                                                                                local.get $l4
                                                                                local.get $l1
                                                                                i32.const 12
                                                                                i32.add
                                                                                i32.const 1
                                                                                call $rm.rm_guest_read_bytes
                                                                                br_if $B27
                                                                                block $B42
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 64
                                                                                  i32.and
                                                                                  i32.eqz
                                                                                  br_if $B42
                                                                                  local.get $p0
                                                                                  i32.const 1009
                                                                                  i32.add
                                                                                  local.tee $p0
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B26
                                                                                  local.get $l1
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 8
                                                                                  i32.or
                                                                                  i32.store8 offset=12
                                                                                  local.get $p0
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_write_bytes
                                                                                  br_if $B25
                                                                                end
                                                                                local.get $l2
                                                                                call $f78
                                                                                i32.eqz
                                                                                br_if $B38
                                                                                block $B43
                                                                                  i32.const 0
                                                                                  i32.load8_u offset=341360
                                                                                  i32.const 1
                                                                                  i32.ne
                                                                                  br_if $B43
                                                                                  i32.const 0
                                                                                  i32.load offset=341116
                                                                                  i32.eqz
                                                                                  br_if $B43
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 1031
                                                                                  i32.add
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B24
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 64
                                                                                  i32.and
                                                                                  i32.eqz
                                                                                  br_if $B43
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 1005
                                                                                  i32.add
                                                                                  local.tee $l2
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B23
                                                                                  local.get $l1
                                                                                  local.get $l1
                                                                                  i32.load8_u offset=12
                                                                                  i32.const 8
                                                                                  i32.or
                                                                                  i32.store8 offset=12
                                                                                  local.get $l2
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_write_bytes
                                                                                  br_if $B22
                                                                                end
                                                                                block $B44
                                                                                  local.get $l3
                                                                                  i32.const -2147483645
                                                                                  i32.and
                                                                                  i32.const 3
                                                                                  i32.ne
                                                                                  br_if $B44
                                                                                  local.get $l3
                                                                                  i32.const 2
                                                                                  i32.shr_u
                                                                                  local.tee $l2
                                                                                  i32.const 12
                                                                                  i32.mul
                                                                                  i32.const 274384
                                                                                  i32.add
                                                                                  local.set $p0
                                                                                  block $B45
                                                                                    local.get $l2
                                                                                    i32.const -11
                                                                                    i32.add
                                                                                    i32.const 3
                                                                                    i32.lt_u
                                                                                    br_if $B45
                                                                                    block $B46
                                                                                      i32.const 0
                                                                                      i32.load offset=341116
                                                                                      i32.eqz
                                                                                      br_if $B46
                                                                                      i32.const 0
                                                                                      i32.load offset=341112
                                                                                      i32.const 998
                                                                                      i32.add
                                                                                      local.get $l1
                                                                                      i32.const 12
                                                                                      i32.add
                                                                                      i32.const 1
                                                                                      call $rm.rm_guest_read_bytes
                                                                                      br_if $B21
                                                                                      local.get $l1
                                                                                      i32.load8_u offset=12
                                                                                      i32.const 8
                                                                                      i32.and
                                                                                      br_if $B45
                                                                                    end
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    local.get $p0
                                                                                    i32.load16_u offset=8
                                                                                    i32.const 1
                                                                                    call $f86
                                                                                  end
                                                                                  local.get $l2
                                                                                  i32.const 9
                                                                                  i32.eq
                                                                                  br_if $B44
                                                                                  i32.const 1
                                                                                  local.get $l2
                                                                                  i32.shl
                                                                                  i32.const 63999
                                                                                  i32.and
                                                                                  br_if $B44
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  local.get $p0
                                                                                  i32.load16_u offset=10
                                                                                  i32.const 1
                                                                                  call $f86
                                                                                end
                                                                                i32.const 0
                                                                                local.set $l4
                                                                                block $B47
                                                                                  i32.const 0
                                                                                  i32.load offset=341116
                                                                                  i32.eqz
                                                                                  br_if $B47
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 1030
                                                                                  i32.add
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B20
                                                                                  block $B48
                                                                                    block $B49
                                                                                      local.get $l1
                                                                                      i32.load8_u offset=12
                                                                                      i32.const 16
                                                                                      i32.and
                                                                                      i32.eqz
                                                                                      br_if $B49
                                                                                      i32.const 0
                                                                                      i32.load offset=341112
                                                                                      i32.const 1030
                                                                                      i32.add
                                                                                      local.tee $l2
                                                                                      local.get $l1
                                                                                      i32.const 12
                                                                                      i32.add
                                                                                      i32.const 1
                                                                                      call $rm.rm_guest_read_bytes
                                                                                      br_if $B19
                                                                                      local.get $l1
                                                                                      local.get $l1
                                                                                      i32.load8_u offset=12
                                                                                      i32.const 4
                                                                                      i32.or
                                                                                      i32.store8 offset=12
                                                                                      local.get $l2
                                                                                      local.get $l1
                                                                                      i32.const 12
                                                                                      i32.add
                                                                                      i32.const 1
                                                                                      call $rm.rm_guest_write_bytes
                                                                                      br_if $B18
                                                                                      i32.const 0
                                                                                      i32.load offset=341112
                                                                                      i32.const 1011
                                                                                      i32.add
                                                                                      local.tee $l2
                                                                                      local.get $l1
                                                                                      i32.const 12
                                                                                      i32.add
                                                                                      i32.const 1
                                                                                      call $rm.rm_guest_read_bytes
                                                                                      br_if $B17
                                                                                      local.get $l1
                                                                                      local.get $l1
                                                                                      i32.load8_u offset=12
                                                                                      i32.const 4
                                                                                      i32.or
                                                                                      i32.store8 offset=12
                                                                                      local.get $l2
                                                                                      local.get $l1
                                                                                      i32.const 12
                                                                                      i32.add
                                                                                      i32.const 1
                                                                                      call $rm.rm_guest_write_bytes
                                                                                      i32.eqz
                                                                                      br_if $B48
                                                                                      i32.const 2
                                                                                      i32.const 272177
                                                                                      i32.const 49
                                                                                      call $rm.rm_log
                                                                                      unreachable
                                                                                    end
                                                                                    i32.const 0
                                                                                    local.set $l4
                                                                                    i32.const 0
                                                                                    i32.load offset=341116
                                                                                    i32.eqz
                                                                                    br_if $B47
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    i32.const 1030
                                                                                    i32.add
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_read_bytes
                                                                                    br_if $B16
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 8
                                                                                    i32.and
                                                                                    i32.eqz
                                                                                    br_if $B48
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    i32.const 1030
                                                                                    i32.add
                                                                                    local.tee $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_read_bytes
                                                                                    br_if $B15
                                                                                    local.get $l1
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 2
                                                                                    i32.or
                                                                                    i32.store8 offset=12
                                                                                    local.get $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_write_bytes
                                                                                    br_if $B14
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    i32.const 1011
                                                                                    i32.add
                                                                                    local.tee $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_read_bytes
                                                                                    br_if $B13
                                                                                    local.get $l1
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 8
                                                                                    i32.or
                                                                                    i32.store8 offset=12
                                                                                    local.get $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_write_bytes
                                                                                    br_if $B12
                                                                                  end
                                                                                  i32.const 0
                                                                                  local.set $l4
                                                                                  i32.const 0
                                                                                  i32.load offset=341116
                                                                                  i32.eqz
                                                                                  br_if $B47
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 1031
                                                                                  i32.add
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B11
                                                                                  block $B50
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 2
                                                                                    i32.and
                                                                                    i32.eqz
                                                                                    br_if $B50
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    i32.const 990
                                                                                    i32.add
                                                                                    local.tee $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_read_bytes
                                                                                    br_if $B10
                                                                                    local.get $l1
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 16
                                                                                    i32.or
                                                                                    i32.store8 offset=12
                                                                                    local.get $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_write_bytes
                                                                                    br_if $B9
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    i32.const 990
                                                                                    i32.add
                                                                                    local.tee $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_read_bytes
                                                                                    br_if $B8
                                                                                    local.get $l1
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 32
                                                                                    i32.or
                                                                                    i32.store8 offset=12
                                                                                    local.get $l2
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_write_bytes
                                                                                    br_if $B7
                                                                                  end
                                                                                  i32.const 0
                                                                                  local.set $l4
                                                                                  i32.const 0
                                                                                  i32.load offset=341116
                                                                                  i32.eqz
                                                                                  br_if $B47
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 1031
                                                                                  i32.add
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 1
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B6
                                                                                  local.get $l1
                                                                                  i32.load8_s offset=12
                                                                                  i32.const 31
                                                                                  i32.shr_s
                                                                                  i32.const 31
                                                                                  i32.and
                                                                                  local.set $l4
                                                                                end
                                                                                i32.const 928
                                                                                local.set $p0
                                                                                loop $L51
                                                                                  local.get $p0
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.add
                                                                                  local.get $l1
                                                                                  i32.const 12
                                                                                  i32.add
                                                                                  i32.const 2
                                                                                  call $rm.rm_guest_read_bytes
                                                                                  br_if $B5
                                                                                  block $B52
                                                                                    local.get $l1
                                                                                    i32.load16_u offset=12
                                                                                    local.tee $l2
                                                                                    i32.eqz
                                                                                    br_if $B52
                                                                                    block $B53
                                                                                      local.get $l2
                                                                                      i32.const 355
                                                                                      i32.ne
                                                                                      br_if $B53
                                                                                      i32.const 0
                                                                                      i32.load offset=341112
                                                                                      i32.const 1026
                                                                                      i32.add
                                                                                      local.tee $l3
                                                                                      local.get $l1
                                                                                      i32.const 12
                                                                                      i32.add
                                                                                      i32.const 1
                                                                                      call $rm.rm_guest_read_bytes
                                                                                      br_if $B4
                                                                                      local.get $l1
                                                                                      local.get $l1
                                                                                      i32.load8_u offset=12
                                                                                      i32.const 64
                                                                                      i32.or
                                                                                      i32.store8 offset=12
                                                                                      local.get $l3
                                                                                      local.get $l1
                                                                                      i32.const 12
                                                                                      i32.add
                                                                                      i32.const 1
                                                                                      call $rm.rm_guest_write_bytes
                                                                                      br_if $B3
                                                                                    end
                                                                                    i32.const 382
                                                                                    local.get $l2
                                                                                    i32.sub
                                                                                    i32.const 65535
                                                                                    i32.and
                                                                                    local.get $l4
                                                                                    local.get $l2
                                                                                    i32.const 65534
                                                                                    i32.and
                                                                                    i32.const 352
                                                                                    i32.eq
                                                                                    select
                                                                                    local.set $l4
                                                                                    local.get $p0
                                                                                    i32.const 2
                                                                                    i32.add
                                                                                    local.tee $p0
                                                                                    i32.const 988
                                                                                    i32.ne
                                                                                    br_if $L51
                                                                                  end
                                                                                end
                                                                                block $B54
                                                                                  local.get $l4
                                                                                  i32.eqz
                                                                                  br_if $B54
                                                                                  block $B55
                                                                                    block $B56
                                                                                      i32.const 0
                                                                                      i32.load offset=341116
                                                                                      br_if $B56
                                                                                      local.get $l4
                                                                                      local.set $l2
                                                                                      br $B55
                                                                                    end
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    i32.const 991
                                                                                    i32.add
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_read_bytes
                                                                                    br_if $B2
                                                                                    i32.const 29
                                                                                    local.set $l2
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 32
                                                                                    i32.and
                                                                                    br_if $B55
                                                                                    block $B57
                                                                                      i32.const 0
                                                                                      i32.load offset=341116
                                                                                      br_if $B57
                                                                                      local.get $l4
                                                                                      local.set $l2
                                                                                      br $B55
                                                                                    end
                                                                                    i32.const 0
                                                                                    i32.load offset=341112
                                                                                    i32.const 991
                                                                                    i32.add
                                                                                    local.get $l1
                                                                                    i32.const 12
                                                                                    i32.add
                                                                                    i32.const 1
                                                                                    call $rm.rm_guest_read_bytes
                                                                                    br_if $B1
                                                                                    local.get $l4
                                                                                    i32.const 30
                                                                                    local.get $l4
                                                                                    i32.const 30
                                                                                    i32.lt_s
                                                                                    select
                                                                                    local.get $l4
                                                                                    local.get $l1
                                                                                    i32.load8_u offset=12
                                                                                    i32.const 64
                                                                                    i32.and
                                                                                    select
                                                                                    local.set $l2
                                                                                  end
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 29
                                                                                  local.get $l2
                                                                                  i32.const 29
                                                                                  i32.eq
                                                                                  call $f86
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 30
                                                                                  local.get $l2
                                                                                  i32.const 30
                                                                                  i32.eq
                                                                                  call $f86
                                                                                  i32.const 0
                                                                                  i32.load offset=341112
                                                                                  i32.const 31
                                                                                  local.get $l2
                                                                                  i32.const 31
                                                                                  i32.eq
                                                                                  call $f86
                                                                                end
                                                                                i32.const 0
                                                                                i32.load offset=341120
                                                                                call $f87
                                                                                i32.const 0
                                                                                i32.load offset=341124
                                                                                call $f87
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

  (func $f85 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const -1
    local.set $l2
    block $B0
      block $B1
        block $B2
          local.get $p0
          i32.eqz
          br_if $B2
          local.get $p0
          i32.const 392
          i32.add
          local.get $l1
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load
          local.tee $l3
          i32.eqz
          br_if $B2
          local.get $l3
          i32.const 928
          i32.add
          local.get $l1
          i32.const 60
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $p0
          i32.const -4
          i32.add
          local.set $l4
          i32.const 0
          local.set $p0
          loop $L3
            i32.const -1
            local.set $l2
            local.get $l1
            local.get $p0
            i32.add
            i32.load16_u
            local.tee $l3
            i32.eqz
            br_if $B2
            block $B4
              block $B5
                block $B6
                  local.get $l3
                  i32.const -593
                  i32.add
                  local.tee $l2
                  i32.const 50
                  i32.gt_u
                  br_if $B6
                  local.get $l2
                  local.get $l2
                  i32.const 255
                  i32.and
                  i32.const 3
                  i32.div_u
                  i32.add
                  local.set $l2
                  br $B5
                end
                local.get $l3
                i32.const -644
                i32.add
                local.tee $l2
                i32.const 16
                i32.gt_u
                br_if $B4
                local.get $l2
                i32.const 2
                i32.shl
                i32.const 3
                i32.or
                local.set $l2
              end
              local.get $l2
              i32.const 2
              i32.shr_u
              i32.const 12
              i32.mul
              i32.load16_u offset=274384
              local.get $l4
              call $f80
              i32.eq
              br_if $B2
            end
            i32.const -1
            local.set $l2
            local.get $p0
            i32.const 2
            i32.add
            local.tee $p0
            i32.const 60
            i32.ne
            br_if $L3
          end
        end
        local.get $l1
        i32.const 64
        i32.add
        global.set $stack_pointer
        local.get $l2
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
    unreachable)

  (func $f86 (type $t2) (param $p0 i32) (param $p1 i32) (param $p2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            local.get $p1
            i32.const 352
            i32.ge_u
            br_if $B3
            i32.const 1
            local.get $p1
            i32.const 7
            i32.and
            i32.shl
            local.set $l4
            local.get $p0
            local.get $p1
            i32.const 3
            i32.shr_u
            i32.add
            i32.const 988
            i32.add
            local.set $p1
            block $B4
              block $B5
                local.get $p2
                i32.eqz
                br_if $B5
                local.get $p1
                local.get $l3
                i32.const 13
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l4
                local.get $l3
                i32.load8_u offset=13
                i32.or
                local.set $p2
                br $B4
              end
              local.get $p1
              local.get $l3
              i32.const 14
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l3
              i32.load8_u offset=14
              local.get $l4
              i32.const -1
              i32.xor
              i32.and
              local.set $p2
            end
            local.get $l3
            local.get $p2
            i32.store8 offset=15
            local.get $p1
            local.get $l3
            i32.const 15
            i32.add
            i32.const 1
            call $rm.rm_guest_write_bytes
            br_if $B0
            local.get $l3
            i32.const 16
            i32.add
            global.set $stack_pointer
            return
          end
          i32.const 2
          i32.const 271800
          i32.const 26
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
    unreachable)

  (func $f87 (type $t15) (param $p0 i32)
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
            block $B4
              block $B5
                block $B6
                  local.get $p0
                  i32.eqz
                  br_if $B6
                  local.get $p0
                  i32.const 18
                  i32.mul
                  local.tee $l2
                  i32.const -14968
                  i32.add
                  i32.load16_u
                  local.tee $p0
                  i32.eqz
                  br_if $B6
                  local.get $l2
                  i32.const -14966
                  i32.add
                  local.set $l2
                  loop $L7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  block $B15
                                    local.get $p0
                                    i32.const 65535
                                    i32.and
                                    local.tee $p0
                                    i32.const -156
                                    i32.add
                                    br_table $B11 $B9 $B9 $B9 $B9 $B9 $B9 $B11 $B9 $B9 $B9 $B9 $B11 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B11 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B11 $B9 $B9 $B13 $B9 $B9 $B11 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B12 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B11 $B9 $B14 $B9 $B9 $B9 $B9 $B11 $B15
                                  end
                                  block $B16
                                    block $B17
                                      local.get $p0
                                      i32.const -7
                                      i32.add
                                      br_table $B11 $B9 $B9 $B11 $B9 $B11 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B11 $B9 $B9 $B11 $B9 $B9 $B11 $B9 $B9 $B11 $B9 $B9 $B11 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B9 $B16 $B17
                                    end
                                    local.get $p0
                                    i32.const -338
                                    i32.add
                                    br_table $B10 $B9 $B9 $B9 $B9 $B9 $B10 $B9
                                  end
                                  i32.const 0
                                  i32.load offset=341116
                                  i32.eqz
                                  br_if $B9
                                  i32.const 0
                                  i32.load offset=341112
                                  i32.const 998
                                  i32.add
                                  local.get $l1
                                  i32.const 9
                                  i32.add
                                  i32.const 1
                                  call $rm.rm_guest_read_bytes
                                  br_if $B5
                                  local.get $l1
                                  i32.load8_u offset=9
                                  i32.const 8
                                  i32.and
                                  i32.eqz
                                  br_if $B9
                                  br $B8
                                end
                                i32.const 0
                                i32.load offset=341116
                                i32.eqz
                                br_if $B9
                                i32.const 0
                                i32.load offset=341112
                                i32.const 1019
                                i32.add
                                local.get $l1
                                i32.const 10
                                i32.add
                                i32.const 1
                                call $rm.rm_guest_read_bytes
                                br_if $B4
                                local.get $l1
                                i32.load8_u offset=10
                                i32.const 8
                                i32.and
                                br_if $B8
                                i32.const 0
                                i32.load offset=341116
                                i32.eqz
                                br_if $B9
                                i32.const 0
                                i32.load offset=341112
                                i32.const 1019
                                i32.add
                                local.get $l1
                                i32.const 11
                                i32.add
                                i32.const 1
                                call $rm.rm_guest_read_bytes
                                br_if $B3
                                local.get $l1
                                i32.load8_u offset=11
                                i32.const 16
                                i32.and
                                i32.eqz
                                br_if $B9
                                br $B8
                              end
                              i32.const 0
                              i32.load offset=341116
                              i32.eqz
                              br_if $B9
                              i32.const 0
                              i32.load offset=341112
                              i32.const 1015
                              i32.add
                              local.get $l1
                              i32.const 12
                              i32.add
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B2
                              local.get $l1
                              i32.load8_u offset=12
                              i32.const 32
                              i32.and
                              i32.eqz
                              br_if $B9
                              br $B8
                            end
                            i32.const 0
                            i32.load offset=341116
                            i32.eqz
                            br_if $B9
                            i32.const 0
                            i32.load offset=341112
                            i32.const 1017
                            i32.add
                            local.get $l1
                            i32.const 13
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B1
                            local.get $l1
                            i32.load8_u offset=13
                            i32.const 8
                            i32.and
                            i32.eqz
                            br_if $B9
                            br $B8
                          end
                          i32.const 0
                          i32.load offset=341112
                          local.get $p0
                          i32.const 1
                          i32.add
                          i32.const 0
                          call $f86
                          local.get $p0
                          i32.const 251
                          i32.ne
                          br_if $B9
                          i32.const 0
                          i32.load offset=341112
                          i32.const 1019
                          i32.add
                          local.tee $l3
                          local.get $l1
                          i32.const 14
                          i32.add
                          i32.const 1
                          call $rm.rm_guest_read_bytes
                          br_if $B0
                          local.get $l1
                          local.get $l1
                          i32.load8_u offset=14
                          i32.const 223
                          i32.and
                          i32.store8 offset=15
                          local.get $l3
                          local.get $l1
                          i32.const 15
                          i32.add
                          i32.const 1
                          call $rm.rm_guest_write_bytes
                          i32.eqz
                          br_if $B9
                          i32.const 2
                          i32.const 272177
                          i32.const 49
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 0
                        i32.load offset=341112
                        local.get $p0
                        i32.const -1
                        i32.add
                        i32.const 0
                        call $f86
                      end
                      i32.const 0
                      i32.load offset=341112
                      local.get $p0
                      i32.const 1
                      call $f86
                    end
                    local.get $l2
                    i32.load16_u
                    local.set $p0
                    local.get $l2
                    i32.const 2
                    i32.add
                    local.set $l2
                    local.get $p0
                    br_if $L7
                  end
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

  (func $f88 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      local.get $p0
      local.get $p1
      i32.const 3
      i32.shr_u
      i32.add
      i32.const 988
      i32.add
      local.get $l2
      i32.const 15
      i32.add
      i32.const 1
      call $rm.rm_guest_read_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    local.get $l2
    i32.load8_u offset=15
    local.set $p0
    local.get $l2
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $p0
    local.get $p1
    i32.const 7
    i32.and
    i32.shr_u
    i32.const 1
    i32.and)

  (func $f89 (type $t3) (param $p0 i32) (result i32)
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
          i32.const 0
          i32.load offset=341116
          i32.eqz
          br_if $B2
          block $B3
            block $B4
              local.get $p0
              i32.const 352
              i32.lt_u
              br_if $B4
              i32.const 928
              local.set $l2
              br $B3
            end
            local.get $p0
            i32.const 3
            i32.shr_u
            i32.const 0
            i32.load offset=341112
            i32.add
            i32.const 988
            i32.add
            local.get $l1
            i32.const 13
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            i32.load8_u offset=13
            local.get $p0
            i32.const 7
            i32.and
            i32.shr_u
            i32.const 1
            i32.and
            local.set $l2
            br $B2
          end
          block $B5
            loop $L6
              local.get $l2
              i32.const 0
              i32.load offset=341112
              i32.add
              local.get $l1
              i32.const 14
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B0
              block $B7
                local.get $l1
                i32.load16_u offset=14
                local.tee $l3
                i32.eqz
                br_if $B7
                local.get $p0
                local.get $l3
                i32.eq
                br_if $B7
                local.get $l2
                i32.const 2
                i32.add
                local.tee $l2
                i32.const 988
                i32.eq
                br_if $B5
                br $L6
              end
            end
            i32.const 1
            local.set $l2
            local.get $p0
            local.get $l3
            i32.ne
            local.get $l3
            i32.eqz
            i32.and
            i32.const 1
            i32.ne
            br_if $B2
          end
          i32.const 0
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
